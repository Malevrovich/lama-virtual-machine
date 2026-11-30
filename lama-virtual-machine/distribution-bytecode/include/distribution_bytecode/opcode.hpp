#pragma once

#include <cstdint>

namespace lama::distribution_bytecode {

enum class Opcode : std::uint8_t {
  kAdd = 0x01,
  kSub = 0x02,
  kMul = 0x03,
  kDiv = 0x04,
  kMod = 0x05,
  kLt = 0x06,
  kLe = 0x07,
  kGt = 0x08,
  kGe = 0x09,
  kEq = 0x0a,
  kNe = 0x0b,
  kAnd = 0x0c,
  kOr = 0x0d,
  kConst = 0x10,
  kString = 0x11,
  kSexp = 0x12,
  kSta = 0x14,
  kJmp = 0x15,
  kEnd = 0x16,
  kDrop = 0x18,
  kDup = 0x19,
  kSwap = 0x1a,
  kElem = 0x1b,
  kLdGlo = 0x20,
  kLdLoc = 0x21,
  kLdArg = 0x22,
  kLdClo = 0x23,
  kStGlo = 0x40,
  kStLoc = 0x41,
  kStArg = 0x42,
  kStClo = 0x43,
  kCjmpZ = 0x50,
  kCjmpNz = 0x51,
  kBegin = 0x52,
  kBeginClosure = 0x53,
  kClosure = 0x54,
  kCallC = 0x55,
  kCall = 0x56,
  kTag = 0x57,
  kArray = 0x58,
  kFail = 0x59,
  kFailKeep = 0x5a,
  kLine = 0x5b,
  kPattStrCmp = 0x60,
  kPattString = 0x61,
  kPattArray = 0x62,
  kPattSexp = 0x63,
  kPattBoxed = 0x64,
  kPattUnboxed = 0x65,
  kPattClosure = 0x66,
  kBarray = 0x74,
  kEof = 0xff,
};

enum class VariableKind : std::uint8_t { kGlobal = 0, kLocal = 1, kArgument = 2, kCapture = 3 };

}  // namespace lama::distribution_bytecode
