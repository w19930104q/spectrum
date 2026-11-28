// Copyright (c) Facebook, Inc. and its affiliates.
//
// This source code is licensed under the MIT license found in the
// LICENSE file in the root directory of this source tree.

#pragma once

#include <spectrum/core/Constants.h>
#include <spectrum/io/IImageSink.h>

#include <array>
#include <memory>

#include <mozjpeg/jerror.h>
#include <mozjpeg/jinclude.h>
#include <mozjpeg/jpeglib.h>

namespace facebook {
namespace spectrum {
namespace plugins {
namespace jpeg {

class LibJpegSinkManager {
 public:
  explicit LibJpegSinkManager(io::IImageSink& imageSink);
  jpeg_destination_mgr* getLibJpegDestinationManagerPointer();

  io::IImageSink& getWrappedSink();
  jpeg_destination_mgr* createBufferedDestinationManager(
      io::IImageSink& bufferedSink);

 private:
  struct jpeg_destination_mgr libJpegDestinationManager = {};
  io::IImageSink& sink;
  std::array<JOCTET, core::DefaultBufferSize> buffer = {};

  struct BufferedDestState {
    struct jpeg_destination_mgr mgr = {};
    io::IImageSink* sink = nullptr;
    std::array<JOCTET, core::DefaultBufferSize> buffer = {};
  };
  std::unique_ptr<BufferedDestState> bufferedState;

  static void imageSinkInitDestination(j_compress_ptr dinfo);
  static int imageSinkEmptyBuffer(j_compress_ptr dinfo);
  static void imageSinkTermDestination(j_compress_ptr dinfo);
  static void writeBufferToSink(
      LibJpegSinkManager* sinkManager,
      io::IImageSink& imageSink,
      const std::size_t bytesToWrite);
};

} // namespace jpeg
} // namespace plugins
} // namespace spectrum
} // namespace facebook
