// Copyright (c) Facebook, Inc. and its affiliates.
//
// This source code is licensed under the MIT license found in the
// LICENSE file in the root directory of this source tree.

#include "BufferedImageSink.h"

#include <spectrum/core/SpectrumEnforce.h>

namespace facebook {
namespace spectrum {
namespace io {

namespace error {
const folly::StringPiece BufferedSinkAlreadyCommitted{
    "buffered_sink_already_committed"};
const folly::StringPiece BufferedSinkAlreadyRolledBack{
    "buffered_sink_already_rolled_back"};
} // namespace error

BufferedImageSink::BufferedImageSink(IImageSink& target) : _target(target) {}

void BufferedImageSink::setConfiguration(
    const image::Size& imageSize,
    const image::pixel::Specification& pixelSpecification) {
  SPECTRUM_ENFORCE_IF(_committed);
  SPECTRUM_ENFORCE_IF(_rolledBack);
  _target.setConfiguration(imageSize, pixelSpecification);
}

void BufferedImageSink::_write(const char* const source, const std::size_t length) {
  SPECTRUM_ENFORCE_IF(_committed);
  SPECTRUM_ENFORCE_IF(_rolledBack);
  SPECTRUM_ENFORCE_IF_NOT(source != nullptr);
  _buffer.insert(_buffer.end(), source, source + length);
}

void BufferedImageSink::commit() {
  SPECTRUM_ENFORCE_IF(_committed);
  SPECTRUM_ENFORCE_IF(_rolledBack);
  if (!_buffer.empty()) {
    _target.write(_buffer.data(), _buffer.size());
  }
  _committed = true;
}

void BufferedImageSink::rollback() {
  SPECTRUM_ENFORCE_IF(_committed);
  SPECTRUM_ENFORCE_IF(_rolledBack);
  _buffer.clear();
  _rolledBack = true;
}

bool BufferedImageSink::isCommitted() const {
  return _committed;
}

bool BufferedImageSink::isRolledBack() const {
  return _rolledBack;
}

const std::vector<char>& BufferedImageSink::buffer() const {
  return _buffer;
}

} // namespace io
} // namespace spectrum
} // namespace facebook
