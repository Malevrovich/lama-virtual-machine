#include "diagnostics/cli.hpp"

#include <cstdio>
#include <fstream>
#include <new>
#include <set>
#include <system_error>

#include "diagnostics/format.hpp"
#include "diagnostics/program_error.hpp"

namespace lama::diagnostics {
namespace {

FormatOptions Options(const Error& error, bool debug) {
  FormatOptions options{.debug = debug};
  std::set<std::filesystem::path> checked;
  for (const auto& [stage, at] : error.Frames()) {
    if (!at.file || !at.source || !at.source->line) continue;
    auto path = at.file->path;
    path.replace_extension(".lama");
    if (!checked.insert(path).second) continue;
    std::error_code ec;
    if (std::filesystem::is_regular_file(path, ec) && std::ifstream(path)) options.sources.insert(path);
  }
  return options;
}

}  // namespace

std::string FormatCliError(const std::exception* error, const std::filesystem::path& input, bool debug) {
  if (const auto* expected = dynamic_cast<const Error*>(error); expected && !expected->Frames().empty()) {
    return FormatError(*expected, Options(*expected, debug));
  }
  if (const auto* legacy = dynamic_cast<const ProgramError*>(error)) return legacy->what();

  Error internal("{}", error ? error->what() : "unknown exception");
  internal.AddFrame(Stage::kInternal, {.file = FileLocation{input}});
  return FormatError(internal, {.debug = debug});
}

int ReportFailure(const char* input, bool debug) noexcept {
  try {
    try {
      throw;
    } catch (const std::bad_alloc&) {
      throw;
    } catch (const std::exception& error) {
      std::fprintf(stderr, "%s\n", FormatCliError(&error, input, debug).c_str());
    } catch (...) {
      std::fprintf(stderr, "%s\n", FormatCliError(nullptr, input, debug).c_str());
    }
  } catch (const std::bad_alloc&) {
    std::fputs("Internal error: out of memory\n", stderr);
  } catch (...) {
    std::fputs("Internal error: unexpected failure\n", stderr);
  }
  return 1;
}

}  // namespace lama::diagnostics
