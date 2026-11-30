#include "naoutf/GraphemeBreak.h"
#include "naoutf/Defination.h" // IWYU pragma: keep
#include "gtest/gtest.h"
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string_view> // IWYU pragma: keep
#include <vector>

using namespace naoutf;

namespace {
struct EachTest {
  std::vector<UTF32> CPs;
  std::vector<uint8_t> ExpectedLens;
  std::string_view TestcaseAsText;
  std::string_view Comment;
};

inline void PrintTo(EachTest const &T, std::ostream *OS) {
  *OS << "[CPs: " << ::testing::PrintToString(T.CPs)
      << " Expected: " << ::testing::PrintToString(T.ExpectedLens)
      << " Case: " << T.TestcaseAsText << "]";
}
} // namespace

#include "GraphemeBreakTests.generated.h"

class GraphemeBreakUTF32Test : public testing::TestWithParam<EachTest> {};

TEST_P(GraphemeBreakUTF32Test, Unicode) {
  const EachTest &Case = GetParam();
  SCOPED_TRACE(testing::Message() << "Comment: " << Case.Comment);

  std::vector<uint8_t> FnLens;
  for (size_t Off = 0; Off < Case.CPs.size();) {
    auto Break =
        nextGraphemeBreakUTF32(Case.CPs.data() + Off, Case.CPs.size() - Off);
    ASSERT_EQ(Break.State, 0);
    ASSERT_GT(Break.Len, 0U);

    FnLens.push_back(static_cast<uint8_t>(Break.Len));
    Off += Break.Len;
  }
  EXPECT_EQ(FnLens, Case.ExpectedLens);
}

INSTANTIATE_TEST_SUITE_P(UnicodeConformance, GraphemeBreakUTF32Test,
                         testing::ValuesIn(kTests),
                         [](const testing::TestParamInfo<EachTest> &Info) {
                           return "Case" + std::to_string(Info.index);
                         });
