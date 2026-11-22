#include "instruction_decoder.hpp"

#include <array>
#include <bit>
#include <format>
#include <stdexcept>
#include <unordered_map>
#include <utility>

#include "opcode.hpp"

namespace lama::bytecode {
namespace {

constexpr std::size_t OpcodeDistance(Opcode first, Opcode last) {
  return static_cast<std::size_t>(last) - static_cast<std::size_t>(first);
}

using BinaryKind = op::Binary::Kind;
constexpr std::array kBinaryKinds{BinaryKind::kAdd, BinaryKind::kSub, BinaryKind::kMul, BinaryKind::kDiv,
                                  BinaryKind::kMod, BinaryKind::kLt,  BinaryKind::kLe,  BinaryKind::kGt,
                                  BinaryKind::kGe,  BinaryKind::kEq,  BinaryKind::kNe,  BinaryKind::kAnd,
                                  BinaryKind::kOr};
static_assert(kBinaryKinds.size() == OpcodeDistance(Opcode::kAdd, Opcode::kOr) + 1);

constexpr std::array kVariableKinds{VariableKind::kGlobal, VariableKind::kLocal, VariableKind::kArgument,
                                    VariableKind::kCapture};
static_assert(kVariableKinds.size() == OpcodeDistance(Opcode::kLdGlo, Opcode::kLdClo) + 1);
static_assert(kVariableKinds.size() == OpcodeDistance(Opcode::kStGlo, Opcode::kStClo) + 1);

using PatternKind = op::pattern::Pattern::Kind;
constexpr std::array kPatternKinds{PatternKind::kStrCmp, PatternKind::kString, PatternKind::kArray,
                                   PatternKind::kSexp,   PatternKind::kBoxed,  PatternKind::kUnboxed,
                                   PatternKind::kClosure};
static_assert(kPatternKinds.size() == OpcodeDistance(Opcode::kPattStrCmp, Opcode::kPattClosure) + 1);

class InstructionDecoder {
 public:
  explicit InstructionDecoder(std::span<const std::byte> code) : code_(code) {}

  InstructionSequence Decode() {
    while (position_ < code_.size()) {
      start_ = position_;
      const auto opcode = static_cast<Opcode>(ReadByte());
      auto operation = ReadOperation(opcode);
      indices_.emplace(start_, InstructionIndex{entries_.size()});
      entries_.push_back({start_, Instruction(std::move(operation))});
      if (opcode == Opcode::kEof) {
        if (position_ != code_.size()) Fail("bytes after EOF");
        ResolveTargets();
        return InstructionSequence(std::move(entries_));
      }
    }
    throw std::runtime_error("missing EOF instruction");
  }

 private:
  [[noreturn]] void Fail(std::string_view reason) const {
    throw std::runtime_error(std::format("code at 0x{:08x}: {}", start_, reason));
  }

  std::uint8_t ReadByte() {
    if (position_ == code_.size()) Fail("truncated operand");
    return std::to_integer<std::uint8_t>(code_[position_++]);
  }

  std::int32_t ReadInt() {
    std::uint32_t bits = 0;
    for (unsigned shift = 0; shift < 32; shift += 8) {
      bits |= static_cast<std::uint32_t>(ReadByte()) << shift;
    }
    return std::bit_cast<std::int32_t>(bits);
  }

  std::uint32_t ReadCount(std::string_view field) {
    const auto value = ReadInt();
    if (value < 0) Fail(std::format("negative {}: {}", field, value));
    return static_cast<std::uint32_t>(value);
  }

  static ExternalSymbol External(std::int32_t value) { return {StringRef{static_cast<std::uint32_t>(-(value + 1))}}; }

  VariableRef ReadVariable(VariableKind kind) {
    const auto value = ReadInt();
    if (kind == VariableKind::kGlobal && value < 0) return External(value);
    if (value < 0) Fail(std::format("negative slot index {}", value));
    const auto slot = static_cast<std::uint32_t>(value);
    switch (kind) {
      case VariableKind::kGlobal:
        return GlobalSlot{slot};
      case VariableKind::kLocal:
        return LocalSlot{slot};
      case VariableKind::kArgument:
        return ArgumentSlot{slot};
      case VariableKind::kCapture:
        return CaptureSlot{slot};
      default:
        Fail(std::format("unknown capture kind {}", static_cast<std::uint8_t>(kind)));
    }
  }

  struct Target {
    std::size_t source_index;
    std::uint32_t byte_offset;
  };

  InstructionIndex LocalTarget(std::uint32_t offset) {
    targets_.push_back({entries_.size(), offset});
    return {};  // Filled once all instruction boundaries are known.
  }

  FunctionRef ReadFunction() {
    const auto value = ReadInt();
    if (value < 0) return External(value);
    return LocalTarget(static_cast<std::uint32_t>(value));
  }

  op::Closure ReadClosure() {
    op::Closure closure{ReadFunction(), {}};
    const auto count = ReadCount("capture count");
    if (count > (code_.size() - position_) / 5) Fail("truncated capture list");
    closure.captures.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
      closure.captures.push_back(ReadVariable(static_cast<VariableKind>(ReadByte())));
    }
    return closure;
  }

  Instruction::Operation ReadOperation(Opcode opcode) {
    if (Opcode::kAdd <= opcode && opcode <= Opcode::kOr) {
      return op::Binary{kBinaryKinds[OpcodeDistance(Opcode::kAdd, opcode)]};
    }
    if (Opcode::kLdGlo <= opcode && opcode <= Opcode::kLdClo) {
      return op::Load{ReadVariable(kVariableKinds[OpcodeDistance(Opcode::kLdGlo, opcode)])};
    }
    if (Opcode::kStGlo <= opcode && opcode <= Opcode::kStClo) {
      return op::Store{ReadVariable(kVariableKinds[OpcodeDistance(Opcode::kStGlo, opcode)])};
    }
    if (Opcode::kPattStrCmp <= opcode && opcode <= Opcode::kPattClosure) {
      return op::pattern::Pattern{kPatternKinds[OpcodeDistance(Opcode::kPattStrCmp, opcode)]};
    }

    using Condition = op::Jump::Condition;
    switch (opcode) {
      case Opcode::kConst:
        return op::Const{ReadInt()};
      case Opcode::kString:
        return op::StringLiteral{StringRef{ReadCount("string offset")}};
      case Opcode::kSexp:
        return op::Sexp{StringRef{ReadCount("string offset")}, ReadCount("field count")};
      case Opcode::kSta:
        return op::Sta{};
      case Opcode::kJmp:
        return op::Jump{Condition::kAlways, LocalTarget(ReadCount("jump target"))};
      case Opcode::kEnd:
        return op::End{};
      case Opcode::kDrop:
        return op::Drop{};
      case Opcode::kDup:
        return op::Dup{};
      case Opcode::kSwap:
        return op::Swap{};
      case Opcode::kElem:
        return op::Elem{};
      case Opcode::kCjmpZ:
        return op::Jump{Condition::kZero, LocalTarget(ReadCount("jump target"))};
      case Opcode::kCjmpNz:
        return op::Jump{Condition::kNonzero, LocalTarget(ReadCount("jump target"))};
      case Opcode::kBegin:
        return op::Begin{ReadCount("argument count"), ReadCount("local count")};
      case Opcode::kBeginClosure:
        return op::BeginClosure{ReadCount("argument count"), ReadCount("local count"), ReadCount("capture count")};
      case Opcode::kClosure:
        return ReadClosure();
      case Opcode::kCallC:
        return op::CallClosure{ReadCount("argument count")};
      case Opcode::kCall:
        return op::Call{ReadFunction(), ReadCount("argument count")};
      case Opcode::kTag:
        return op::pattern::Tag{StringRef{ReadCount("string offset")}, ReadCount("field count")};
      case Opcode::kArray:
        return op::pattern::Array{ReadCount("array length")};
      case Opcode::kFail:
      case Opcode::kFailKeep:
        return op::pattern::Fail{ReadInt(), ReadInt(), opcode == Opcode::kFailKeep};
      case Opcode::kLine:
        return op::Line{ReadInt()};
      case Opcode::kBarray:
        return op::Barray{ReadCount("array length")};
      case Opcode::kEof:
        return op::Eof{};
      default:
        Fail(std::format("unknown opcode 0x{:02x}", static_cast<std::uint8_t>(opcode)));
    }
  }

  void ResolveTargets() {
    for (const auto& target : targets_) {
      auto& source = entries_[target.source_index];
      const auto it = indices_.find(target.byte_offset);
      if (it == indices_.end()) {
        throw std::runtime_error(std::format("code at 0x{:08x}: target 0x{:08x} is not an instruction boundary",
                                             source.byte_offset, target.byte_offset));
      }
      if (auto* jump = source.instruction.TryAs<op::Jump>()) {
        jump->target = it->second;
      } else if (auto* call = source.instruction.TryAs<op::Call>()) {
        call->target = it->second;
      } else {
        source.instruction.As<op::Closure>().target = it->second;
      }
    }
  }

  std::span<const std::byte> code_;
  std::size_t position_{};
  std::size_t start_{};
  std::vector<Target> targets_;
  std::unordered_map<std::size_t, InstructionIndex> indices_;
  std::vector<InstructionSequence::Entry> entries_;
};

}  // namespace

InstructionSequence DecodeInstructions(std::span<const std::byte> code) { return InstructionDecoder(code).Decode(); }

}  // namespace lama::bytecode
