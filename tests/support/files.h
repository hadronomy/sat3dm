#ifndef SAT3DM_TESTS_SUPPORT_FILES_H_
#define SAT3DM_TESTS_SUPPORT_FILES_H_

#include <filesystem>
#include <string>
#include <string_view>

namespace test_support {

/** @return The repository root from SAT3DM_SOURCE_ROOT. */
std::filesystem::path SourceRoot();

/**
 * @param path The file to read.
 * @return The full contents of the file.
 * @throws std::runtime_error If the helper cannot open the file for reading.
 */
std::string ReadFile(const std::filesystem::path& path);

/**
 * @param path The file to write.
 * @param text The new contents of the file.
 * @throws std::runtime_error If the helper cannot write the file.
 */
void WriteFile(const std::filesystem::path& path, std::string_view text);

/** Removes a temporary directory and its contents when its owner goes away. */
class TemporaryDirectory {
 public:
  TemporaryDirectory();
  ~TemporaryDirectory();

  TemporaryDirectory(const TemporaryDirectory&) = delete;
  TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

  const std::filesystem::path& Path() const { return path_; }

 private:
  std::filesystem::path path_;
};

}  // namespace test_support

#endif  // SAT3DM_TESTS_SUPPORT_FILES_H_
