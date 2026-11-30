#ifndef NAOUTF_GENERICREADER_H
#define NAOUTF_GENERICREADER_H

#include "naoutf/Definition.h"
#include "naoutf/Endian.h"
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace naoutf::internal {
template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
[[nodiscard]] constexpr T byteswap_internal(T V) noexcept {
  if constexpr (sizeof(T) == 1) {
    return V;
  } else if constexpr (sizeof(T) == 2) {
    uint16_t UV = V;
#if NAOUTF_HAS_BUILTIN(__builtin_bswap16)
    return __builtin_bswap16(UV);
#elif defined(_MSC_VER) && !defined(_DEBUG)
    return _byteswap_ushort(UV);
#else
    uint16_t Hi = UV << 8;
    uint16_t Lo = UV >> 8;
    return Hi | Lo;
#endif
  } else if constexpr (sizeof(T) == 4) {
    uint32_t UV = V;
#if NAOUTF_HAS_BUILTIN(__builtin_bswap32)
    return __builtin_bswap32(UV);
#elif defined(_MSC_VER) && !defined(_DEBUG)
    return _byteswap_ulong(UV);
#else
    uint32_t Byte0 = UV & 0x000000FF;
    uint32_t Byte1 = UV & 0x0000FF00;
    uint32_t Byte2 = UV & 0x00FF0000;
    uint32_t Byte3 = UV & 0xFF000000;
    return (Byte0 << 24) | (Byte1 << 8) | (Byte2 >> 8) | (Byte3 >> 24);
#endif
  } else {
    static_assert(!sizeof(T *), "Don't know how to handle the given type.");
  }
}

template <typename value_type>
[[nodiscard]] inline value_type byte_swap(value_type Value, endianness Endian) {
  if (Endian != endianness::native)
    return byteswap_internal(Value);
  return Value;
}

struct Decode {
  UTF32 CP;
  uint8_t Len;
  int8_t Status;

  [[nodiscard]] bool ok() const { return Status == 0; }

  explicit operator bool() const { return ok(); }
};

NAOUTF_ALWAYS_INLINE Decode makeErr(NaoUtfStatus E, uint8_t Len) {
  return {
      kReplaceCharacter,
      Len,
      static_cast<int8_t>(E),
  };
}

NAOUTF_ALWAYS_INLINE Decode makeOk(UTF32 CP, uint8_t Len) {
  return {CP, Len, 0};
}

template <class Trait, class = void>
constexpr bool is_utf_reader_trait_v = false;

template <class Trait>
constexpr bool is_utf_reader_trait_v<
    Trait, std::void_t<typename Trait::CPType,
                       decltype(Trait::decode(
                           std::declval<typename Trait::CPType const *>(),
                           std::declval<size_t>()))>> =
    std::is_same_v<decltype(Trait::decode(
                       std::declval<typename Trait::CPType const *>(),
                       std::declval<size_t>())),
                   Decode>;

template <class Trait> class Reader {
public:
  static_assert(is_utf_reader_trait_v<Trait>,
                "Trait isn't a valid UTF-8 reader trait!");

  using CPType = typename Trait::CPType;

  Reader(CPType const *Begin, CPType const *End)
      : Str(Begin), Size(End - Begin) {}
  Reader(CPType const *Str, size_t Size) : Str(Str), Size(Size) {}

  [[nodiscard]] bool empty() const { return Size - Pos == 0; }

  [[nodiscard]] size_t offset() const { return Pos; }

  [[nodiscard]] Decode peek() const {
    return Trait::decode(Str + Pos, Size - Pos);
  }

  void advance(Decode D) { Pos += D.Len; }

  Decode next() {
    auto D = peek();
    advance(D);
    return D;
  }

private:
  CPType const *Str = nullptr;
  size_t Pos = 0;
  size_t Size = 0;
};

struct UTF8Trait {
  using CPType = UTF8;

  static Decode decode(CPType const *Str, size_t N) {
    if (N == 0)
      return makeErr(EndOfString, 0);

    CPType B = Str[0];
    if (B <= 0x7F) {
      return makeOk(B, 1);
    }

    UTF32 CP = 0;
    size_t Needed = 0;
    UTF32 Lower = 0x80;
    UTF32 Upper = 0xBF;

    if (B >= 0xC2 && B <= 0xDF) {
      Needed = 1;
      CP = B & 0x1F;
    } else if (B >= 0xE0 && B <= 0xEF) {
      if (B == 0xE0)
        Lower = 0xA0;
      else if (B == 0xED)
        Upper = 0x9F;
      Needed = 2;
      CP = B & 0x0F;
    } else if (B >= 0xF0 && B <= 0xF4) {
      if (B == 0xF0)
        Lower = 0x90;
      else if (B == 0xF4)
        Upper = 0x8F;
      Needed = 3;
      CP = B & 0x7;
    } else {
      return makeErr(Invalid, 1);
    }

    for (size_t i = 1; i <= Needed; ++i) {
      if (i >= N) {
        return makeErr(Truncated, 1);
      }

      CPType Curr = Str[i];
      if (Curr < Lower || Curr > Upper) {
        return makeErr(Invalid, i);
      }
      Lower = 0x80;
      Upper = 0xBF;
      CP = (CP << 6) | (Curr & 0x3F);
    }

    return makeOk(CP, Needed + 1);
  }
};

Reader(const UTF8 *, const UTF8 *) -> Reader<UTF8Trait>;
Reader(const UTF8 *, size_t) -> Reader<UTF8Trait>;

template <endianness Endian> struct UTF32Trait {
  using CPType = UTF32;

  static Decode decode(CPType const *Str, size_t N) {
    if (N == 0)
      return makeErr(EndOfString, 0);

    CPType B = byte_swap(*Str, Endian);
    if (NAOUTF_UNLIKELY(B > kMaxCodepoint || (B >= 0xD800 && *Str <= 0xDFFF)))
      return makeErr(Invalid, 1);

    return makeOk(B, 1);
  }
};

Reader(const UTF32 *, const UTF32 *) -> Reader<UTF32Trait<endianness::native>>;

template <endianness Endian> struct UTF16Trait {
  using CPType = UTF16;

  static Decode decode(CPType const *Str, size_t N) {
    if (N == 0)
      return makeErr(EndOfString, 0);

    CPType B0 = byte_swap(*Str, Endian);
    if (B0 < 0xD800 || *Str > 0xDFFF)
      return makeOk(static_cast<UTF32>(*Str), 1);

    if (B0 >= 0xDC00)
      return makeErr(Invalid, 1);

    if (N < 2)
      return makeErr(Truncated, 1);

    CPType B1 = byte_swap(Str[1], Endian);
    if (B1 < 0xDC00 || B1 > 0xDFFF)
      return makeErr(Invalid, 2);

    return makeOk(0x10000 + (((static_cast<UTF32>(*Str) - 0xD800) << 10) |
                             (Str[1] - 0xDC00)),
                  2);
  }
};

Reader(const UTF16 *, const UTF16 *) -> Reader<UTF16Trait<endianness::native>>;
} // namespace naoutf::internal

#endif
