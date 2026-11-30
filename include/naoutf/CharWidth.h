#ifndef NAOUTF_CHARWIDTH_H
#define NAOUTF_CHARWIDTH_H

#include "naoutf/Definition.h"

namespace naoutf {
int charwidth_west(UTF32 CP);
int charwidth_east(UTF32 CP);

inline int
charwidth(UTF32 CP,
          bool TreatAmbiguousAsTwoWidth = false) // meaningful params, I guess
{
  if (TreatAmbiguousAsTwoWidth)
    return charwidth_east(CP);
  return charwidth_west(CP);
}
int isAmbiguous(UTF32 CP);
} // namespace naoutf

#endif
