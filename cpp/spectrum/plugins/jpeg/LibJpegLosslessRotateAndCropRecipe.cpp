// Copyright (c) Facebook, Inc. and its affiliates.
//
// This source code is licensed under the MIT license found in the
// LICENSE file in the root directory of this source tree.

#include "LibJpegLosslessRotateAndCropRecipe.h"

#include <spectrum/plugins/jpeg/LibJpegDctTransformer.h>

#include <folly/Optional.h>

namespace facebook {
namespace spectrum {
namespace plugins {
namespace jpeg {

image::Specification LibJpegLosslessRotateAndCropRecipe::perform(
    const core::Operation& operation) const {
  LibJpegDctTransformer dctTransformer{operation.io.source, operation.io.sink};

  dctTransformer.setRotateRequirement(
      operation.parameters.transformations.rotateRequirement);
  dctTransformer.setCropRequirement(
      operation.parameters.transformations.cropRequirement);

  dctTransformer.setCancelToken(operation.cancelToken);

  // Must read header before checking MCU alignment
  dctTransformer.ensureHeaderIsRead();

  // Determine whether the crop is block-aligned. When it is, we use the
  // fast path (direct DCT rearrangement, writing straight to sink). When
  // the partial block does not fully cover the target frame, we use the
  // buffered path which ensures atomicity: output pixels, file tail (EOI),
  // and completion receipt appear simultaneously or not at all.
  if (dctTransformer.isCropMcuAligned()) {
    dctTransformer.applyAndFinish();
  } else {
    dctTransformer.applyAndFinishBuffered();
  }

  return image::Specification{
      .size = dctTransformer.getOutputSize(),
      .format = image::formats::Jpeg,
      .pixelSpecification =
          operation.parameters.inputImageSpecification.pixelSpecification,
      .chromaSamplingMode =
          operation.parameters.inputImageSpecification.chromaSamplingMode,
  };
}

} // namespace jpeg
} // namespace plugins
} // namespace spectrum
} // namespace facebook
