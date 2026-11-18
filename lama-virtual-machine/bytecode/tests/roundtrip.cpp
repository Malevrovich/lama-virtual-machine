#include <gtest/gtest.h>
#include <unistd.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "bytecode/bytecode_parser.hpp"

namespace {

void ExpectRoundTrip(const std::filesystem::path& input_path) {
  SCOPED_TRACE(input_path.string());

  lama::BytecodeFile file;
  ASSERT_NO_THROW(file = lama::LoadBytecodeFile(input_path));

  auto output_name = std::filesystem::absolute("roundtrip.XXXXXX").string();
  const int fd = mkstemp(output_name.data());
  ASSERT_NE(fd, -1) << output_name;
  SCOPED_TRACE(output_name);
  ASSERT_EQ(close(fd), 0);
  ASSERT_NO_THROW(lama::SaveBytecodeFile(output_name, file));

  {
    std::ifstream original(input_path, std::ios::binary);
    std::ifstream saved(output_name, std::ios::binary);
    ASSERT_TRUE(original);
    ASSERT_TRUE(saved);
    using Iterator = std::istreambuf_iterator<char>;
    ASSERT_TRUE(std::equal(Iterator(original), Iterator(), Iterator(saved),
                           Iterator()));
  }
  std::filesystem::remove(output_name);
}

TEST(BytecodeRoundTrip, PreservesFileBytesForAllExamples) {
  const char* directory = std::getenv("LAMA_TEST_BYTECODE_DIR");
  ASSERT_NE(directory, nullptr) << "Run the bytecode tests via CTest.";

  std::vector<std::filesystem::path> inputs;
  for (const auto& entry :
       std::filesystem::recursive_directory_iterator(directory)) {
    if (entry.is_regular_file() && entry.path().extension() == ".bc") {
      inputs.push_back(entry.path());
    }
  }
  ASSERT_FALSE(inputs.empty()) << directory;
  std::ranges::sort(inputs);
  for (const auto& path : inputs) {
    ExpectRoundTrip(path);
  }
}

}  // namespace
