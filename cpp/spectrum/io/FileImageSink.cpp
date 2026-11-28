// Copyright (c) Facebook, Inc. and its affiliates.
//
// This source code is licensed under the MIT license found in the
// LICENSE file in the root directory of this source tree.

#include "FileImageSink.h"

#include <spectrum/core/Constants.h>
#include <spectrum/core/SpectrumEnforce.h>
#include <spectrum/io/IImageSink.h>

#include <cstddef>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <unistd.h>

namespace facebook {
namespace spectrum {
namespace io {

namespace {
std::string _makeTmpPath(const std::string& path) {
  return path + ".spectrum_tmp_" + std::to_string(getpid());
}
} // namespace

FileImageSink::FileImageSink(const std::string& path)
    : IEncodedImageSink(),
      _path(path),
      _tmpPath(_makeTmpPath(path)),
      ofs(_tmpPath, std::fstream::binary) {
  if (!ofs) {
    // Temp file couldn't be opened (e.g. /dev/null whose parent /dev/
    // is not writable), fall back to writing directly to target.
    _tmpPath.clear();
    ofs.open(_path, std::fstream::binary);
  }
  SPECTRUM_ERROR_IF_NOT(ofs, error::ImageSinkFailure);
}

FileImageSink::~FileImageSink() {
  ofs.close();
  if (!_committed && !_tmpPath.empty()) {
    std::remove(_tmpPath.c_str());
  }
}

void FileImageSink::_write(const char* const source, const std::size_t length) {
  ofs.write(source, length);
}

void FileImageSink::setConfiguration(
    const image::Size& imageSize,
    const image::pixel::Specification& pixelSpecification) {
  // file don't propagate configurations
}

void FileImageSink::commit() {
  if (_committed) {
    return;
  }
  ofs.close();
  if (!_tmpPath.empty()) {
    if (std::rename(_tmpPath.c_str(), _path.c_str()) != 0) {
      SPECTRUM_ERROR_STRING(error::ImageSinkFailure, "commit_rename_failed");
    }
  }
  _committed = true;
}

} // namespace io
} // namespace spectrum
} // namespace facebook
