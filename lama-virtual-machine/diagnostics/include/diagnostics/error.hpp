#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace lama::diagnostics {

enum class Stage {
  kLoading,
  kImport,
  kDecoding,
  kTranslation,
  kLinking,
  kVerification,
  kPublication,
  kOptimization,
  kExecution,
  kCaller,
  kInternal
};

/// @brief Absolute byte position in the input file.
struct FileOffset {
  std::uint64_t value;
};

/// @brief Byte position relative to the start of the module's code section.
struct DistributionOffset {
  std::size_t value;
  bool operator==(const DistributionOffset&) const = default;
};

/// @brief Opcode start relative to one version of an executable function body.
struct BodyOffset {
  std::size_t value;
  bool operator==(const BodyOffset&) const = default;
};

struct FileLocation {
  std::filesystem::path path;
  std::optional<FileOffset> offset;
};

/// @brief Origin of an instruction, which may differ from its current function's module.
struct SourcePosition {
  std::string module;
  std::optional<DistributionOffset> instruction;
  std::optional<std::uint32_t> line;
  bool operator==(const SourcePosition&) const = default;
};

struct FunctionInfo {
  std::optional<std::uint32_t> id;
  std::string name;
  std::string module;
  std::optional<DistributionOffset> entry;
};

/// @brief Owned coordinates of one operation. Missing coordinates stay unknown.
struct Location {
  std::optional<FileLocation> file;
  std::optional<SourcePosition> source;
  std::optional<BodyOffset> executable;
  std::optional<FunctionInfo> function;

  /// @brief Adds the actual file path without losing a saved field offset.
  void AttachFile(const std::filesystem::path& path);
  bool Empty() const noexcept { return !file && !source && !executable && !function; }
};

/// @brief One instruction in the distribution bytecode, optionally located in its input file.
struct DistributionSite {
  DistributionOffset offset;
  std::optional<FileOffset> file_offset;

  Location ToLocation(std::string_view module = {}) const;
};

/// @brief A raw position still needs its owning context. A saved Location already identifies its site.
using PendingLocation = std::variant<std::monostate, FileOffset, DistributionSite, BodyOffset, Location>;

struct DiagnosticFrame {
  Stage stage;
  Location location;
};

/// @brief what() contains only the reason. The innermost completed frame determines the category.
class Error final : public std::runtime_error {
 public:
  template <typename... Args>
  explicit Error(std::format_string<Args...> format, Args&&... args);

  /// @brief Selects a saved position for a deferred check.
  Error At(FileOffset site) &&;
  Error At(BodyOffset site) &&;
  Error At(Location location) &&;

  /// @brief Records the innermost position unless the check already selected one.
  void RecordSite(PendingLocation site);
  const PendingLocation& Pending() const noexcept { return pending_location_; }

  /// @brief Resolves a matching site or passes nullopt for the current operation. Other sites are preserved.
  template <typename Site, typename Resolver>
  void Refine(Resolver&& resolve);

  /// @brief Closes the frame using the fallback only when no position was recorded.
  void AddFrame(Stage stage, Location fallback = {});
  /// @brief Resolves a position and closes the frame, leaving the next operation without a pending site.
  template <typename Site, typename Resolver>
  void AddFrame(Stage stage, Resolver&& resolve);

  /// @brief Associates a loaded module with its actual input file before the runner drops its module list.
  void AttachModulePath(std::string_view module, const std::filesystem::path& path);
  /// @brief Completed operations, innermost first.
  std::span<const DiagnosticFrame> Frames() const noexcept { return frames_; }

 private:
  PendingLocation pending_location_;
  std::vector<DiagnosticFrame> frames_;
};

template <typename... Args>
Error::Error(std::format_string<Args...> format, Args&&... args)
    : std::runtime_error(std::format(format, std::forward<Args>(args)...)) {}

template <typename Site, typename Resolver>
void Error::Refine(Resolver&& resolve) {
  auto* site = std::get_if<Site>(&pending_location_);
  if (!site && !std::holds_alternative<std::monostate>(pending_location_)) return;

  Location at = resolve(site ? std::optional<Site>{std::move(*site)} : std::nullopt);
  pending_location_ = std::move(at);
}

template <typename Site, typename Resolver>
void Error::AddFrame(Stage stage, Resolver&& resolve) {
  Refine<Site>(std::forward<Resolver>(resolve));
  AddFrame(stage);
}

}  // namespace lama::diagnostics
