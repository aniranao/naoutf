#ifndef NAOUTF_CHARACTERBREAK_H
#define NAOUTF_CHARACTERBREAK_H

#include "naoutf/Defination.h"
#include <cstddef>
#include <cstdint>

namespace naoutf {
enum BreakState { DoNotBreak, Break };

int characterBreak(UTF32 First, UTF32 Last, uint16_t &State);

ptrdiff_t nextCharacterBreak(const UTF32 *Begin, const UTF32 *End);
ptrdiff_t nextCharacterBreak(const UTF8 *Begin, const UTF8 *End);
} // namespace naoutf

#endif
