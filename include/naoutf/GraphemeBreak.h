#ifndef NAOUTF_GRAPHEMEBREAK_H
#define NAOUTF_GRAPHEMEBREAK_H

#include "naoutf/Defination.h"
#include "naoutf/Endian.h"
#include <cstdint>

namespace naoutf {
struct BreakRet {
  uint32_t Len;
  int State;
};

BreakRet nextGraphemeBreakUTF8(const UTF8 *Str, size_t N);

BreakRet nextGraphemeBreakUTF32LE(const UTF32 *Str, size_t N);
BreakRet nextGraphemeBreakUTF16LE(const UTF16 *Str, size_t N);

BreakRet nextGraphemeBreakUTF32BE(const UTF32 *Str, size_t N);
BreakRet nextGraphemeBreakUTF16BE(const UTF16 *Str, size_t N);

template <endianness endian = endianness::native>
BreakRet nextGraphemeBreakUTF32(const UTF32 *Str, size_t N) {
  if constexpr (endian == endianness::little)
    return nextGraphemeBreakUTF32LE(Str, N);
  else
    return nextGraphemeBreakUTF32BE(Str, N);
}
template <endianness endian = endianness::native>
BreakRet nextGraphemeBreakUTF16(const UTF16 *Str, size_t N) {
  if constexpr (endian == endianness::little)
    return nextGraphemeBreakUTF16LE(Str, N);
  else
    return nextGraphemeBreakUTF16BE(Str, N);
}

} // namespace naoutf

#endif
