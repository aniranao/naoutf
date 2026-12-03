#ifndef NAOUTF_DEFINITION_H
#define NAOUTF_DEFINITION_H

#include <cstdint>
#include <string_view>

#ifdef __has_attribute
#  define NAOUTF_HAS_ATTRIBUTE(x) __has_attribute(x)
#else
#  define NAOUTF_HAS_ATTRIBUTE(x) 0
#endif

#ifdef __has_builtin
#  define NAOUTF_HAS_BUILTIN(x) __has_builtin(x)
#else
#  define NAOUTF_HAS_BUILTIN(x) 0
#endif

#if NAOUTF_HAS_BUILTIN(__builtin_expect) || defined(__GNUC__)
#  define NAOUTF_LIKELY(EXPR) __builtin_expect(static_cast<bool>(EXPR), true)
#  define NAOUTF_UNLIKELY(EXPR) __builtin_expect(static_cast<bool>(EXPR), false)
#else
#  define NAOUTF_LIKELY(EXPR) (EXPR)
#  define NAOUTF_UNLIKELY(EXPR) (EXPR)
#endif

#if defined(_MSC_VER)
#  define NAOUTF_ALWAYS_INLINE __forceinline
#elif NAOUTF_HAS_ATTRIBUTE(always_inline)
#  define NAOUTF_ALWAYS_INLINE __attribute__((always_inline)) inline
#else
#  define NAOUTF_ALWAYS_INLINE inline
#endif

#define NAOUTF_NATIVE_UNICODE_VERSION_MAJOR 18
#define NAOUTF_NATIVE_UNICODE_VERSION_MINOR 0
#define NAOUTF_NATIVE_UNICODE_VERSION_PATCH 0

namespace naoutf {
using UTF32 = uint32_t;
using UTF8 = uint8_t;
using UTF16 = uint16_t;

constexpr UTF32 kMaxCodepoint = 0x10FFFF;
constexpr UTF32 kReplaceCharacter = 0xFFFD;

enum NaoUtfStatus { Invalid = -1, Truncated = -2, EndOfString = -3 };

inline std::string_view NaoUtfStatus2String(NaoUtfStatus Stat) {
  switch (Stat) {
  case Invalid:
    return "Invalid codepoint";
  case Truncated:
    return "String was truncated";
  case EndOfString:
    return "End of string";
  }
}
} // namespace naoutf

#endif
