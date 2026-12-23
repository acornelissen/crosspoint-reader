// progress.bin is saved through Storage.replaceFile, which moves the old file
// to progress.bin.bak first. A reset between its two renames must not lose the
// reading position.
#include <gtest/gtest.h>

#include "HalStorage.h"
#include "ProgressFile.h"

namespace {

const uint8_t kOld[4] = {1, 0, 2, 0};
const uint8_t kNew[4] = {3, 0, 7, 0};
const std::string kOldBytes(reinterpret_cast<const char*>(kOld), 4);
const std::string kNewBytes(reinterpret_cast<const char*>(kNew), 4);

std::string load() {
  HalFile f;
  if (!ProgressFile::openForRead("T", "/c/progress.bin", f)) return "";
  char buf[4];
  const int n = f.read(buf, sizeof(buf));
  return std::string(buf, n);
}

void powerBackOn() {
  card.reset = false;
  card.renamesUntilReset = -1;
}

class Progress : public ::testing::Test {
 protected:
  void SetUp() override { card = FakeCard{}; }
};

TEST_F(Progress, ASaveIsLoadedBack) {
  ASSERT_TRUE(ProgressFile::writeAtomic("/c", kOld, 4));
  ASSERT_TRUE(ProgressFile::writeAtomic("/c", kNew, 4));
  EXPECT_EQ(load(), kNewBytes);
  EXPECT_EQ(card.files.size(), 1u);
}

TEST_F(Progress, AResetBetweenTheTwoRenamesStillLoadsTheOldProgress) {
  ASSERT_TRUE(ProgressFile::writeAtomic("/c", kOld, 4));
  card.renamesUntilReset = 1;  // final -> .bak happens, tmp -> final does not
  EXPECT_FALSE(ProgressFile::writeAtomic("/c", kNew, 4));
  powerBackOn();
  ASSERT_EQ(card.files.count("/c/progress.bin"), 0u);
  EXPECT_EQ(load(), kOldBytes);
}

TEST_F(Progress, TheNextSaveAfterThatResetCleansUp) {
  ASSERT_TRUE(ProgressFile::writeAtomic("/c", kOld, 4));
  card.renamesUntilReset = 1;
  ProgressFile::writeAtomic("/c", kNew, 4);
  powerBackOn();
  ASSERT_TRUE(ProgressFile::writeAtomic("/c", kNew, 4));
  EXPECT_EQ(load(), kNewBytes);
  EXPECT_EQ(card.files.size(), 1u);
}

TEST_F(Progress, AFailedCloseKeepsTheGoodProgress) {
  ASSERT_TRUE(ProgressFile::writeAtomic("/c", kOld, 4));
  card.failClose = true;
  EXPECT_FALSE(ProgressFile::writeAtomic("/c", kNew, 4));
  card.failClose = false;
  EXPECT_EQ(load(), kOldBytes);
  EXPECT_EQ(card.files.count("/c/progress.bin.tmp"), 0u);
}

}  // namespace
