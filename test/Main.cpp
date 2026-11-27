#include "naoutf/CharWidth.h"
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <cstring>

int main(int argc, char *argv[]) {
  if (argc != 2)
    return 1;
  uint32_t CP;
  auto [ptr, err] = std::from_chars(argv[1], argv[1] + strlen(argv[1]), CP, 16);
  if (err != std::errc{})
    return 1;

  std::printf("W: %d | %d\nis A: %d\n", naoutf::charwidth(CP),
              naoutf::charwidth(CP, true), naoutf::isAmbiguous(CP));

  return 0;
}
