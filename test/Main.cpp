#include "fmt/base.h"
#include "fmt/ranges.h"
#include "naoutf/Definition.h"
#include "naoutf/GraphemeBreak.h"
#include <iostream>
#include <string>

using namespace naoutf;

static inline std::string getStringAsHex(UTF8 const *Str, size_t N) {
  return fmt::format("{:02X}", fmt::join(Str, Str + N, " "));
}

int main() {
  std::string s;
  std::getline(std::cin, s);
  fmt::println(stderr, "Debug: {} -> {}", s.size(), s);

  size_t Ret = 0;
  size_t Count = 0;
  for (size_t Off = 0; Off < s.size(); Off += Ret) {
    auto Break = naoutf::nextGraphemeBreakUTF8(
        reinterpret_cast<naoutf::UTF8 const *>(s.data()) + Off, s.size() - Off);
    if (Break.State < 0) {
      size_t Rem = s.size() - Off;
      size_t ErrIdx = Break.Len > 0 ? Break.Len - 1 : 0;
      size_t ErrLen = Break.Len > 0 ? Break.Len : 1;
      if (ErrIdx >= Rem) {
        ErrIdx = Rem > 0 ? Rem - 1 : 0;
        ErrLen = 1;
      }
      if (ErrIdx + ErrLen > Rem) {
        ErrLen = Rem - ErrIdx;
      }

      fmt::println(stderr, "\x1b[31;1mError:\x1b[0m {}\n",
                   naoutf::NaoUtfStatus2String(
                       static_cast<naoutf::NaoUtfStatus>(Break.State)));

      auto Str = getStringAsHex(
          reinterpret_cast<naoutf::UTF8 const *>(s.data()) + Off, Rem);
      fmt::println("String input: {}", Str);
      fmt::println(stderr, "              {:~<{}}{:^<{}}{:~>{}}", "",
                   ErrIdx * 3, "", ErrLen * 3 - 1, "",
                   (Rem - ErrIdx - ErrLen) * 3);
      return 1;
    }

    Ret = Break.Len;
    Count++;
    fmt::println(stderr, "Debug #{}: {}", Count, Ret);
    fmt::println("Grapheme #{}: {}", Count,
                 std::string_view{s.data() + Off, Ret});
  }

  return 0;
}
