#include "diagnostics/format.hpp"

#include <format>
#include <span>
#include <string_view>

namespace lama::diagnostics {
namespace {

std::string_view Category(Stage stage) {
  switch (stage) {
    case Stage::kLoading:
      return "Loading";
    case Stage::kDecoding:
      return "Bytecode";
    case Stage::kTranslation:
      return "Translation";
    case Stage::kLinking:
      return "Linking";
    case Stage::kVerification:
      return "Verification";
    case Stage::kPublication:
      return "Publication";
    case Stage::kOptimization:
      return "Optimization";
    case Stage::kExecution:
      return "Runtime";
    default:
      return "Internal";
  }
}

std::string_view Activity(Stage stage) {
  switch (stage) {
    case Stage::kLoading:
      return "While loading";
    case Stage::kImport:
      return "Imported by";
    case Stage::kDecoding:
      return "While decoding";
    case Stage::kTranslation:
      return "While translating";
    case Stage::kLinking:
      return "While linking";
    case Stage::kVerification:
      return "While verifying";
    case Stage::kPublication:
      return "While publishing";
    case Stage::kOptimization:
      return "While optimizing";
    case Stage::kExecution:
      return "While executing";
    case Stage::kCaller:
      return "Called from";
    case Stage::kInternal:
      return "Internal error";
  }
  return {};
}

std::string FunctionName(const Location& at) {
  if (!at.function) return {};
  const auto& function = *at.function;
  if (!function.name.empty()) return function.name;
  auto name = function.id ? std::format("FunctionId {}", *function.id) : "unnamed function";
  if (function.entry) name = std::format("unnamed function at 0x{:08x}", function.entry->value);
  if (!function.module.empty() && (!at.source || at.source->module != function.module)) {
    name += std::format(" in module '{}'", function.module);
  }
  return name;
}

std::string ExecutionName(std::span<const DiagnosticFrame> frames) {
  const auto& current = frames.front().location.function;
  if (current && !current->name.empty()) return current->name;
  for (const auto& [stage, at] : frames.subspan(1)) {
    if (stage != Stage::kCaller) break;
    if (at.function && !at.function->name.empty()) return at.function->name;
  }
  return FunctionName(frames.front().location);
}

struct Position {
  std::string place;
  std::string offsets;
};

Position Describe(const Location& at, const FormatOptions& options, std::string_view indent) {
  Position result;
  const auto& source = at.source;
  auto path = at.file ? at.file->path : std::filesystem::path{};
  if (path.empty() && source && !source->module.empty())
    path = source->instruction ? source->module + ".bc" : source->module;
  result.place = options.debug || !source ? path.string() : path.filename().string();
  auto sibling = path;
  const bool show_line =
      source && source->line && !path.empty() && options.sources.contains(sibling.replace_extension(".lama"));
  if (show_line)
    result.place = std::format("{}:{}", options.debug ? sibling.string() : sibling.filename().string(), *source->line);
  if (source && source->instruction) {
    if (path.empty()) {
      result.place = std::format("distribution-bytecode offset 0x{:08x}", source->instruction->value);
    } else if (!show_line) {
      result.place += std::format(" 0x{:08x}", source->instruction->value);
    } else if (options.debug) {
      result.offsets += std::format("\n{}At distribution-bytecode offset 0x{:08x}", indent, source->instruction->value);
    }
  }
  if (at.file && at.file->offset) {
    const auto offset = std::format("file offset 0x{:08x}", at.file->offset->value);
    if (show_line)
      result.offsets += std::format("\n{}At {} {}", indent, path.string(), offset);
    else if (source && source->instruction)
      result.offsets += std::format("\n{}At {}", indent, offset);
    else
      result.place += (result.place.empty() ? "" : " ") + offset;
  }
  if (at.executable && (!show_line || options.debug)) {
    const auto offset = std::format("executable bytecode offset 0x{:08x}", at.executable->value);
    if (result.place.empty() && result.offsets.empty())
      result.place = offset;
    else
      result.offsets += std::format("\n{}At {}", indent, offset);
  }
  return result;
}

std::string Primary(std::span<const DiagnosticFrame> frames, const FormatOptions& options) {
  const auto& [stage, at] = frames.front();
  auto [place, offsets] = Describe(at, options, "");
  const bool executing = stage == Stage::kExecution;
  const auto name = executing && !options.debug ? ExecutionName(frames) : FunctionName(at);
  std::string result;
  if (!place.empty()) result = "At " + place;
  if (!name.empty()) {
    if (result.empty())
      result = executing ? "During execution of " : "In ";
    else
      result += executing ? ", during execution of " : ", in ";
    result += name;
  }
  for (const auto& frame : frames.subspan(1)) {
    if (options.debug || frame.stage != Stage::kImport || !frame.location.source) break;
    result += ", imported by " + frame.location.source->module;
  }
  result += offsets;
  if (!result.empty()) result += '\n';
  return result;
}

std::string Context(const DiagnosticFrame& frame, const FormatOptions& options) {
  const auto& [stage, at] = frame;
  const auto [place, offsets] = Describe(at, options, "  ");
  std::string result(Activity(stage));
  if (at.function) result += " " + FunctionName(at);
  if (!place.empty()) result += (at.function ? " at " : " ") + place;
  return result + offsets;
}

}  // namespace

std::string FormatError(const Error& error, const FormatOptions& options) {
  auto frames = error.Frames();
  const auto stage = frames.empty() ? Stage::kInternal : frames.front().stage;
  if (stage == Stage::kInternal && frames.size() > 1 && frames.front().location.Empty() &&
      frames[1].stage == Stage::kExecution)
    frames = frames.subspan(1);

  std::string result;
  if (!frames.empty()) result = Primary(frames, options);
  const auto* reason = stage == Stage::kInternal && !options.debug ? "unexpected failure" : error.what();
  result += std::format("{} error: {}", Category(stage), reason);
  if (options.debug && frames.size() > 1) {
    result += '\n';
    for (const auto& frame : frames.subspan(1)) {
      result += "\n" + Context(frame, options);
    }
  }
  return result;
}

}  // namespace lama::diagnostics
