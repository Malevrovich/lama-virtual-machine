#include "code/storage/literal_pool.hpp"

#include <utility>

#include "diagnostics/error.hpp"

namespace lama::code {

LiteralPool::LiteralPool(std::uint32_t capacity) : capacity_(capacity) { literals_.reserve(capacity); }

LiteralId LiteralPool::Append(std::string value) {
  if (Size() == capacity_) throw diagnostics::Error("literal pool exhausted");
  if (value.find('\0') != std::string::npos) throw diagnostics::Error("string literal contains NUL");

  const LiteralId id{Size()};
  literals_.push_back(std::move(value));
  return id;
}

const std::string& LiteralPool::Get(LiteralId id) const {
  if (id.value >= Size()) throw diagnostics::Error("unknown LiteralId {}", id.value);
  return GetUnsafe(id);
}

}  // namespace lama::code
