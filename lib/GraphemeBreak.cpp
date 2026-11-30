#include "naoutf/GraphemeBreak.h"
#include "GenericReader.h"
#include "naoutf/Definition.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <type_traits>

using namespace naoutf;
enum class GraphemeProperty : uint8_t {
  Other,
  CR,
  LF,
  Control,
  Extend,
  ZWJ,
  RI,
  Prepend,
  SpacingMark,
  HangulL,
  HangulT,
  HangulV,
  HangulLV,
  HangulLVT,
};
static constexpr uint8_t kGraphemePropMask = 0x0F;

enum class InCB : uint8_t {
  None,
  Linker,
  Extend,
  Consonant,
};
static constexpr uint8_t kInCBPropMask = 0x30;
static constexpr uint8_t kExtendedPictographicMask = 0x80;

template <typename T>
static constexpr auto toUnderlying(T D) -> std::underlying_type_t<T> {
  using RetType = std::underlying_type_t<T>;
  return static_cast<RetType>(D);
}
static constexpr uint32_t operator<<(uint32_t LHS, GraphemeProperty RHS) {
  return LHS << static_cast<uint32_t>(toUnderlying(RHS));
}

#include "GraphemeBreak.generated.h"

using GB = GraphemeProperty;

/// Rules we need to follow:
/// GB1:          sot        ÷            Any
/// GB2:          Any ÷            eot
/// GB3:          CR         ×            LF
/// GB4: (Control | CR | LF) ÷
/// GB5:                     ÷ (Control | CR | LF)
/// GB6:          L          × (L | V | LV | LVT)
/// GB7:      (LV | V)       × (V | T)
/// GB8:     (LVT | T)       × T
/// GB9:                     × (Extend | ZWJ)
/// GB9a:                    × SpacingMark
/// GB9b:     Prepend        ×
/// GB9c: \p{InCB=Linker} \p{InCB=Extend}* × \p{InCB=Consonant}
/// GB11: \p{Extended_Pictographic} Extend* ZWJ × \p{Extended_Pictographic}
/// GB12: sot (RI RI)* RI × RI
/// GB13: [^RI] (RI RI)* RI × RI
/// GB999: Any ÷ Any

static constexpr uint16_t GB9_GB9a =
    1 << GB::Extend | 1 << GB::ZWJ | 1 << GB::SpacingMark;

static constexpr uint16_t DontBreakSimplified[] = {
    // Other
    GB9_GB9a,
    // CR
    1 << GB::LF,
    // LF
    0x00,
    // Control
    0x00,
    // Extend
    GB9_GB9a,
    // ZWJ
    GB9_GB9a,
    // RI
    GB9_GB9a,
    // Prepend
    std::numeric_limits<std::remove_reference_t<
        std::remove_const_t<decltype(DontBreakSimplified[0])>>>::max() &
        ~(1 << GB::CR | 1 << GB::LF | 1 << GB::Control),
    // SpacingMark
    GB9_GB9a,
    // HangulL
    1 << GB::HangulL | 1 << GB::HangulV | 1 << GB::HangulLV |
        1 << GB::HangulLVT | GB9_GB9a,
    // HangulT
    1 << GB::HangulT | GB9_GB9a,
    // HangulV
    1 << GB::HangulV | 1 << GB::HangulT | GB9_GB9a,
    // HangulLV
    1 << GB::HangulV | 1 << GB::HangulT | GB9_GB9a,
    // HangulLVT
    1 << GB::HangulT | GB9_GB9a,
};

template <class Trait>
static inline BreakRet nextGraphemeBreak(internal::Reader<Trait> Reader,
                                         bool IgnoreInvalidCP = false) {
  if (Reader.empty())
    return {0, EndOfString};

  auto CP0 = Reader.next();
  if (NAOUTF_UNLIKELY(!CP0.ok() && !IgnoreInvalidCP))
    return {CP0.Len, CP0.Status};

  auto PropertiesCP0 =
      kGraphemePropertiesMinor[kGraphemePropertiesMajor[CP0.CP >> 8] +
                               (CP0.CP & 0xFF)];

  auto PropCP0 = static_cast<GB>(PropertiesCP0 & kGraphemePropMask);
  auto InCBCP0 = static_cast<InCB>((PropertiesCP0 & kInCBPropMask) >> 4);
  bool InCBLinkerSeen = InCBCP0 == InCB::Linker;

  enum {
    GB11None,
    GB11ExtPic,
    GB11ExtPicZWJ,
  } GB11State =
      (PropertiesCP0 & kExtendedPictographicMask) ? GB11ExtPic : GB11None;

  size_t RICount = (PropCP0 == GB::RI) ? 1 : 0;

  while (true) {
    auto BreakHere = Reader.offset();
    auto CP1 = Reader.peek();
    if (NAOUTF_UNLIKELY(!CP1.ok())) {
      if (CP1.Status == EndOfString) // GB2 (don't return EndOfString)
        return {static_cast<uint32_t>(BreakHere), 0};
      if (!IgnoreInvalidCP)
        return {static_cast<uint32_t>(BreakHere), CP1.Status};
    }

    auto PropertiesCP1 =
        kGraphemePropertiesMinor[kGraphemePropertiesMajor[CP1.CP >> 8] +
                                 (CP1.CP & 0xFF)];
    auto PropCP1 = static_cast<GB>(PropertiesCP1 & kGraphemePropMask);
    auto InCBCP1 = static_cast<InCB>((PropertiesCP1 & kInCBPropMask) >> 4);

    bool DontBreak =
        // GB3..GB9b
        ((DontBreakSimplified[toUnderlying(PropCP0)] & (1 << PropCP1)) ||
         // GB9c
         (InCBLinkerSeen && InCBCP1 == InCB::Consonant) ||
         // GB11
         (GB11State == GB11ExtPicZWJ &&
          (PropertiesCP1 & kExtendedPictographicMask)) ||
         // GB12/GB13
         (PropCP0 == GB::RI && PropCP1 == GB::RI && RICount % 2 == 1));

    if (!DontBreak)
      return {static_cast<uint32_t>(BreakHere), 0};

    Reader.advance(CP1);

    switch (InCBCP1) {
    case InCB::Linker:
      InCBLinkerSeen = true;
      break;
    case InCB::Extend:
      break;
    default:
      InCBLinkerSeen = false;
      break;
    }

    if (PropertiesCP1 & kExtendedPictographicMask ||
        (GB11State == GB11ExtPic && PropCP1 == GB::Extend))
      GB11State = GB11ExtPic;
    else if (GB11State == GB11ExtPic && PropCP1 == GB::ZWJ)
      GB11State = GB11ExtPicZWJ;
    else
      GB11State = GB11None;

    RICount = (PropCP1 == GB::RI) ? RICount + 1 : 0;

    PropCP0 = PropCP1;
  }

  std::abort();
}

BreakRet naoutf::nextGraphemeBreakUTF8(const UTF8 *Str, size_t N) {
  return nextGraphemeBreak(internal::Reader{Str, N});
}

BreakRet naoutf::nextGraphemeBreakUTF32LE(const UTF32 *Str, size_t N) {
  return nextGraphemeBreak(
      internal::Reader<internal::UTF32Trait<endianness::little>>{Str, N});
}
BreakRet naoutf::nextGraphemeBreakUTF16LE(const UTF16 *Str, size_t N) {
  return nextGraphemeBreak(
      internal::Reader<internal::UTF16Trait<endianness::little>>{Str, N});
}

BreakRet naoutf::nextGraphemeBreakUTF32BE(const UTF32 *Str, size_t N) {
  return nextGraphemeBreak(
      internal::Reader<internal::UTF32Trait<endianness::big>>{Str, N});
}
BreakRet naoutf::nextGraphemeBreakUTF16BE(const UTF16 *Str, size_t N) {
  return nextGraphemeBreak(
      internal::Reader<internal::UTF16Trait<endianness::big>>{Str, N});
}
