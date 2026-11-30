#include "naoutf/CharWidth.h"
#include "naoutf/Definition.h"

using namespace naoutf;

#include "CharWidth.generated.h"

static inline bool validationCP(UTF32 CP) {
  return CP <= kMaxCodepoint && (CP < 0xD800 || CP > 0xDFFF);
}

int naoutf::charwidth_east(UTF32 CP) {
  if (NAOUTF_UNLIKELY(!validationCP(CP)))
    return Invalid;

  auto Val = kMinorCharWidth[kMajorCharWidth[CP >> 8] + (CP & 0xFF)];
  if (Val & kAMask)
    return 2;
  return Val & kWMask;
}

int naoutf::charwidth_west(UTF32 CP) {
  if (NAOUTF_UNLIKELY(!validationCP(CP)))
    return Invalid;

  return kMinorCharWidth[kMajorCharWidth[CP >> 8] + (CP & 0xFF)] & kWMask;
}

int naoutf::isAmbiguous(UTF32 CP) {
  if (NAOUTF_UNLIKELY(!validationCP(CP)))
    return Invalid;

  return (kMinorCharWidth[kMajorCharWidth[CP >> 8] + (CP & 0xFF)] & kAMask) !=
         0;
}
