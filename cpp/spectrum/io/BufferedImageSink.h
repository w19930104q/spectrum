// Copyright (c) Facebook, Inc. and its affiliates.
//
// This source code is licensed under the MIT license found in the
// LICENSE file in the root directory of this source tree.

#pragma once

#include <spectrum/io/IImageSink.h>

#include <cstddef>
#include <vector>

namespace facebook {
namespace spectrum {
namespace io {

namespace error {
extern const folly::StringPiece BufferedSinkAlreadyCommitted;
extern const folly::StringPiece BufferedSinkAlreadyRolledBack;
} // namespace error

class BufferedImageSink : public IImageSink {
 public:
  explicit BufferedImageSink(IImageSink& target);

  BufferedImageSink(const BufferedImageSink&) = delete;
  BufferedImageSink& operator=(const BufferedImageSink&) = delete;
  BufferedImageSink(BufferedImageSink&&) = default;
  BufferedImageSink& operator=(BufferedImageSink&&) = default;
  ~BufferedImageSink() override = default;

  void setConfiguration(
      const image::Size& imageSize,
      const image::pixel::Specification& pixelSpecification) override;

  void commit();
  void rollback();

  bool isCommitted() const;
  bool isRolledBack() const;

  const std::vector<char>& buffer() const;

 protected:
  void _write(const char* const source, const std::size_t length) override;

 private:
  IImageSink& _target;
  std::vector<char> _buffer;
  bool _committed = false;
  bool _rolledBack = false;
};

} // namespace io
} // namespace spectrum
} // namespace facebook
