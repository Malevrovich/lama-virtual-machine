#include "diagnostics/error.hpp"

#include <utility>

namespace lama::diagnostics {
namespace {

struct FrameLocation {
  Location fallback;

  Location operator()(std::monostate) { return std::move(fallback); }
  Location operator()(BodyOffset offset) const { return {.executable = offset}; }
  Location operator()(Location at) const { return at; }
};

}  // namespace

Error Error::At(BodyOffset site) && {
  pending_location_ = site;
  return std::move(*this);
}

Error Error::At(Location location) && {
  pending_location_ = std::move(location);
  return std::move(*this);
}

void Error::RecordSite(PendingLocation site) {
  if (std::holds_alternative<std::monostate>(pending_location_)) pending_location_ = std::move(site);
}

void Error::AddFrame(Stage stage, Location fallback) {
  auto at = std::visit(FrameLocation{std::move(fallback)}, std::move(pending_location_));
  frames_.push_back({stage, std::move(at)});
  pending_location_ = std::monostate{};
}

}  // namespace lama::diagnostics
