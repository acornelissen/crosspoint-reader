#include <gtest/gtest.h>

#include "activities/reader/PageTurn.h"

TEST(PageTurn, StaysWhileLaidOutPagesRemain) {
  EXPECT_TRUE(page_turn::forwardStaysInSection(3, 5, false));
  EXPECT_FALSE(page_turn::forwardStaysInSection(4, 5, false));
}

// A partial cache's page count is a watermark: past it the render builds on, so turning to the next
// chapter there would skip the rest of this one.
TEST(PageTurn, PartialCacheOrRunningBuildMeansMorePagesFollow) {
  EXPECT_TRUE(page_turn::forwardStaysInSection(4, 5, true));
  EXPECT_TRUE(page_turn::forwardStaysInSection(0, 0, true));
}

// A backward turn asks for the previous chapter's last page as UINT16_MAX.
TEST(PageTurn, AJumpPastTheEndLandsOnTheLastPage) {
  EXPECT_EQ(page_turn::clampToSection(65535, 40), 39);
  EXPECT_EQ(page_turn::clampToSection(12, 40), 12);
  EXPECT_EQ(page_turn::clampToSection(-3, 40), 0);
}

// Left at 65535, the next backward turn would step within the empty chapter instead of leaving it.
TEST(PageTurn, AnEmptyChapterIsAtItsStart) {
  EXPECT_EQ(page_turn::clampToSection(65535, 0), 0);
  EXPECT_EQ(page_turn::clampToSection(65534, 0), 0);
}
