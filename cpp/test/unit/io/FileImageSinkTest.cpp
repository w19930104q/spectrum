// Copyright (c) Facebook, Inc. and its affiliates.
//
// This source code is licensed under the MIT license found in the
// LICENSE file in the root directory of this source tree.

#include <spectrum/io/FileImageSink.h>

#include <array>
#include <cstddef>
#include <cstdio>
#include <fstream>
#include <string>
#include <unistd.h>

#include <gtest/gtest.h>

namespace facebook {
namespace spectrum {
namespace io {
namespace test {

static std::string _makeTmpPath(const std::string& path) {
  return path + ".spectrum_tmp_" + std::to_string(getpid());
}

TEST(FileImageSink, whenOpeningDevNull_thenNothingThrows) {
  FileImageSink sink("/dev/null");
  sink.commit();
}

TEST(FileImageSink, whenSettingConfiguration_thenNothingHappens) {
  FileImageSink sink("/dev/null");
  sink.setConfiguration(
      image::Size{480, 360}, image::pixel::specifications::RGBA);
  sink.commit();
}

TEST(FileImageSink, whenOpeningFileInNonExistingDirectory_thenThrows) {
  ASSERT_THROW(
      FileImageSink sink("/this/path/does/not/exist/spectrum"),
      SpectrumException);
}

TEST(FileImageSink, whenWritingToDevNull_thenWriteCountIncreases) {
  FileImageSink sink("/dev/null");

  ASSERT_EQ(0, sink.totalBytesWritten());
  sink.write("abcde", 5);
  ASSERT_EQ(5, sink.totalBytesWritten());
  sink.commit();
}

TEST(FileImageSink, whenCommit_thenWritesToFinalPath) {
  const auto tmpDir = testing::TempDir();
  const auto targetPath = tmpDir + "spectrum_test_target.dat";
  const auto tmpPath = _makeTmpPath(targetPath);

  // Clean up any leftovers
  std::remove(targetPath.c_str());
  std::remove(tmpPath.c_str());

  {
    FileImageSink sink(targetPath);
    sink.write("hello", 5);
    ASSERT_EQ(5, sink.totalBytesWritten());
    sink.commit();

    // After commit, target file should exist with correct content
    std::ifstream ifs(targetPath, std::fstream::binary);
    ASSERT_TRUE(ifs.good());
    std::string content(5, '\0');
    ifs.read(&content[0], 5);
    ASSERT_EQ("hello", content);
  }

  // Temp file should be cleaned up after commit
  std::ifstream tmpCheck(tmpPath);
  ASSERT_FALSE(tmpCheck.good());

  std::remove(targetPath.c_str());
}

TEST(FileImageSink, whenNotCommitted_thenTargetFileUnchanged) {
  const auto tmpDir = testing::TempDir();
  const auto targetPath = tmpDir + "spectrum_test_existing.dat";
  const auto tmpPath = _makeTmpPath(targetPath);

  // Create an existing file
  {
    std::ofstream ofs(targetPath, std::fstream::binary);
    ofs.write("oldcontent", 11);
  }

  {
    FileImageSink sink(targetPath);
    sink.write("new", 3);
    // Simulate failure: destroy without commit
  }

  // Existing file should be unchanged
  std::ifstream ifs(targetPath, std::fstream::binary);
  ASSERT_TRUE(ifs.good());
  std::string content(11, '\0');
  ifs.read(&content[0], 11);
  ASSERT_EQ("oldcontent", content);

  // Temp file should be cleaned up
  std::ifstream tmpCheck(tmpPath);
  ASSERT_FALSE(tmpCheck.good());

  std::remove(targetPath.c_str());
}

TEST(FileImageSink, whenCommitCalledTwice_thenNoOpSecondTime) {
  const auto tmpDir = testing::TempDir();
  const auto targetPath = tmpDir + "spectrum_test_double_commit.dat";

  std::remove(targetPath.c_str());

  {
    FileImageSink sink(targetPath);
    sink.write("data", 4);
    sink.commit();
    // Second commit should be safe no-op
    sink.commit();
  }

  std::ifstream ifs(targetPath, std::fstream::binary);
  ASSERT_TRUE(ifs.good());
  std::string content(4, '\0');
  ifs.read(&content[0], 4);
  ASSERT_EQ("data", content);

  std::remove(targetPath.c_str());
}

} // namespace test
} // namespace io
} // namespace spectrum
} // namespace facebook
