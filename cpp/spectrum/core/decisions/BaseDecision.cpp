// Copyright (c) Facebook, Inc. and its affiliates.
//
// This source code is licensed under the MIT license found in the
// LICENSE file in the root directory of this source tree.

#include "BaseDecision.h"

#include <spectrum/core/decisions/ChromaSamplingModeDecision.h>
#include <spectrum/core/decisions/MetadataDecision.h>
#include <spectrum/core/decisions/PixelSpecificationDecision.h>

namespace facebook {
namespace spectrum {
namespace core {
namespace decisions {
namespace {

image::Specification _calculateOutputImageSpecification(
    const Operation& operation,
    const OrientationDecision& orientation,
    const ResizeDecision& resize) {
  const auto& parameters = operation.parameters;
  const auto& codecs = operation.codecs;
  return {
      .size = orientation.size,
      .format = parameters.outputImageFormat,
      .pixelSpecification = calculateOutputPixelSpecification(
          parameters.inputImageSpecification,
          parameters.outputPixelSpecificationRequirement,
          codecs.compressorProvider.pixelSpecificationNarrower),
      .orientation = orientation.metadataOrientation,
      .chromaSamplingMode = calculateOutputChromaSamplingMode(
          parameters.inputImageSpecification,
          codecs.compressorProvider.supportedChromaSamplingModes,
          operation.configuration),
      .metadata = calculateOutputMetadata(
          parameters.inputImageSpecification,
          parameters.extraMetadata,
          orientation.metadataOrientation,
          codecs.compressorProvider.supportsSettingMetadata,
          parameters.preserveXmpMetadata),
  };
}
} // namespace

BaseDecision BaseDecision::calculate(const Operation& operation) {
  const auto& parameters = operation.parameters;
  const auto& codecs = operation.codecs;

  // Transform crop requirement from visual to byte coordinates based on
  // the input image orientation so that pixel consumers (resize/crop) and
  // metadata consumers read the same orientation identity.
  auto cropRequirement = parameters.transformations.cropRequirement;
  if (cropRequirement.hasValue() &&
      parameters.inputImageSpecification.orientation !=
          image::Orientation::Up) {
    const auto inputOrientation =
        parameters.inputImageSpecification.orientation;
    const auto visualSize = parameters.inputImageSpecification.size.oriented(
        inputOrientation);

    // Determine rotation from visual to byte coordinates. The rotation
    // maps the visual "Up" orientation to the input orientation.
    int visualToByteDegrees = 0;
    switch (inputOrientation) {
      case image::Orientation::Right:
        visualToByteDegrees = 90;
        break;
      case image::Orientation::Bottom:
        visualToByteDegrees = 180;
        break;
      case image::Orientation::Left:
        visualToByteDegrees = 270;
        break;
      default:
        // Mirrored orientations are not supported for crop transform;
        // keep the crop as-is (visual = byte for these purposes).
        break;
    }

    if (visualToByteDegrees != 0) {
      requirements::Rotate rotateForCrop{.degrees = visualToByteDegrees};
      cropRequirement = cropRequirement->rotated(rotateForCrop, visualSize);
    }
  }

  const auto resize = calculateResizeDecision(
      parameters.inputImageSpecification.size,
      parameters.transformations.resizeRequirement,
      codecs.decompressorProvider.supportedSamplingRatios,
      cropRequirement);
  const auto orientation = OrientationDecision::calculate(
      parameters.transformations.rotateRequirement,
      parameters.inputImageSpecification.orientation,
      resize.sizeAfterScaling(),
      operation.configuration,
      codecs.compressorProvider.supportsSettingMetadata);

  return BaseDecision{
      .resize = resize,
      .orientation = orientation,
      .outputImageSpecification =
          _calculateOutputImageSpecification(operation, orientation, resize),
  };
}

} // namespace decisions
} // namespace core
} // namespace spectrum
} // namespace facebook
