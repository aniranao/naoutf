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

    UTF32 B0 = Str[0];
    if (B0 <= 0x7F) {
      return makeOk(B0, 1);
    }

    // 2 bytes
    if (B0 >= 0xC2 && B0 <= 0xDF) {
      if (NAOUTF_UNLIKELY(N < 2))
        return makeErr(Truncated, 0);

      UTF32 B1 = Str[1];

      if (B1 < 0x80 || B1 > 0xBF)
        return makeErr(Invalid, 1);

      UTF32 CP = ((B0 & 0x1FU) << 6) | (B1 & 0x3FU);

      return makeOk(CP, 2);
    }

    // 3 bytes
    if (B0 >= 0xE0 && B0 <= 0xEF) {
      if (NAOUTF_UNLIKELY(N < 3))
        return makeErr(Truncated, 0);

      UTF32 B1 = Str[1];
      if (B1 < (B0 == 0xE0 ? 0xA0 : 0x80) || B1 > (B0 == 0xED ? 0x9F : 0xBF))
        return makeErr(Invalid, 1);

      UTF32 B2 = Str[2];
      if (B2 < 0x80 || B2 > 0xBF)
        return makeErr(Invalid, 2);

      UTF32 CP = ((B0 & 0x0FU) << 12) | ((B1 & 0x3FU) << 6) | (B2 & 0x3FU);
      return makeOk(CP, 3);
    }

    // 4 bytes
    if (B0 >= 0xF0 && B0 <= 0xF4) {
      if (NAOUTF_UNLIKELY(N < 4))
        return makeErr(Truncated, 0);

      UTF32 B1 = Str[1];
      if (B1 < (B0 == 0xF0 ? 0x90 : 0x80) || B1 > (B0 == 0xF4 ? 0x8F : 0xBF))
        return makeErr(Invalid, 1);

      UTF32 B2 = Str[2];
      if (B2 < 0x80 || B2 > 0xBF)
        return makeErr(Invalid, 2);

      UTF32 B3 = Str[3];
      if (B3 < 0x80 || B3 > 0xBF)
        return makeErr(Invalid, 3);

      UTF32 CP = ((B0 & 0x07U) << 18) | ((B1 & 0x3FU) << 12) |
                 ((B2 & 0x3FU) << 6) | (B3 & 0x3FU);

      return makeOk(CP, 4);
    }

    return makeErr(Invalid, 1);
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
      return makeErr(Truncated, 0);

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
