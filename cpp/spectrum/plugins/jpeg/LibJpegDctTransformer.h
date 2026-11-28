// Copyright (c) Facebook, Inc. and its affiliates.
//
// This source code is licensed under the MIT license found in the
// LICENSE file in the root directory of this source tree.

#pragma once

#include <spectrum/core/Constants.h>
#include <spectrum/io/BufferedImageSink.h>
#include <spectrum/io/IImageSink.h>
#include <spectrum/io/IImageSource.h>
#include <spectrum/plugins/jpeg/LibJpegSinkManager.h>
#include <spectrum/plugins/jpeg/LibJpegSourceManager.h>
#include <spectrum/requirements/Crop.h>
#include <spectrum/requirements/Rotate.h>

#include <array>
#include <atomic>
#include <memory>

#include <mozjpeg/jerror.h>
#include <mozjpeg/jinclude.h>
#include <mozjpeg/jpeglib.h>
#include <mozjpeg/transupp.h>

#include <folly/Optional.h>

namespace facebook {
namespace spectrum {
namespace plugins {
namespace jpeg {

class LibJpegDctTransformer {
 public:
  LibJpegDctTransformer(io::IImageSource& source, io::IImageSink& sink);

  LibJpegDctTransformer(const LibJpegDctTransformer&) = delete;
  LibJpegDctTransformer(LibJpegDctTransformer&&) = default;

  ~LibJpegDctTransformer();

  void setRotateRequirement(
      const folly::Optional<requirements::Rotate>& rotateRequirement);

  void setCropRequirement(
      const folly::Optional<requirements::Crop>& cropRequirement);

  /**
   * Sets an external cancel token. When the pointed-to atomic becomes true,
   * the buffered transform will abort at the next checkpoint, rolling back
   * all buffered output and leaving the real sink and source untouched.
   */
  void setCancelToken(std::atomic<bool>* cancelToken);

  /**
   * Ensures the JPEG header has been read, which is required before
   * isCropMcuAligned() or applyAndFinish().
   */
  void ensureHeaderIsRead();

  /**
   * Returns true if the crop rectangle is MCU-aligned (block-aligned),
   * allowing the direct fast path. Must be called after ensureHeaderIsRead().
   */
  bool isCropMcuAligned() const;

  /**
   * Executes the transformation that have been previously set to this method.
   * It will read from the image source and write to the image sink. After
   * calling this method, no other method of the `LibJpegDctTransformer` shall
   * be called.
   *
   * This is the block-aligned fast path: when the crop is MCU-aligned,
   * writes directly to the sink for maximum throughput.
   */
  void applyAndFinish();

  /**
   * Executes the transformation using a buffered output sink. All output
   * (pixels + file tail EOI + completion) appears atomically: either the
   * full JPEG is committed to the real sink after the entire DCT transform
   * completes, or nothing appears if cancelled or on error.
   */
  void applyAndFinishBuffered();

  /**
   * Cancels an in-progress buffered transform. Discards the half-finished
   * buffer and leaves the real sink and source file untouched.
   */
  void cancel();

  /**
   * Returns the exact size of the resulting JPEG file. Must only be
   * called after `applyAndFinish`.
   */
  image::Size getOutputSize() const;

 private:
  LibJpegSourceManager sourceManager;
  LibJpegSinkManager sinkManager;

  jpeg_decompress_struct libJpegDecompressInfo = {};
  jpeg_transform_info libJpegTransformInfo = {};
  jpeg_compress_struct libJpegCompressInfo = {};
  jpeg_error_mgr libJpegErrorManager = {};

  folly::Optional<requirements::Rotate> rotateRequirement;
  folly::Optional<requirements::Crop> cropRequirement;

  std::unique_ptr<io::BufferedImageSink> bufferedSink;
  bool cancelled = false;
  std::atomic<bool>* cancelToken = nullptr;

  bool isFinished = false;
  void ensureNotFinished();

  void applyRotationToTransformInfo();
  void applyCroppingToTransformInfo();

  void checkCancelled();
};

} // namespace jpeg
} // namespace plugins
} // namespace spectrum
} // namespace facebook
