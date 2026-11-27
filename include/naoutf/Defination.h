#ifndef NAOUTF_DEFINATION_H
#define NAOUTF_DEFINATION_H

#include <cstdint>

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
#  define NAOUTF_LIKELY(EXPR) __builtin_expect((bool)(EXPR), true)
#  define NAOUTF_UNLIKELY(EXPR) __builtin_expect((bool)(EXPR), false)
#else
#  define UTF_LIKELY(EXPR) (EXPR)
#  define UTF_UNLIKELY(EXPR) (EXPR)
#endif

namespace naoutf {
using UTF32 = uint32_t;
using UTF8 = uint8_t;

constexpr UTF32 kMaxCodepoint = 0x10FFFF;

enum NaoUtfStatus {
  Invalid = -1,
};
} // namespace naoutf

#endif
