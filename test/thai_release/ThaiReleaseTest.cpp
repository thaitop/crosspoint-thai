#include <gtest/gtest.h>

#include "network/ThaiRelease.h"

TEST(ThaiRelease, FromTag) {
  EXPECT_EQ(thai_release::fromTag("th-4"), 4);
  EXPECT_EQ(thai_release::fromTag("th-10"), 10);
  EXPECT_EQ(thai_release::fromTag("th-0"), 0);
}

TEST(ThaiRelease, TagMustBeExact) {
  for (const char* tag : {"th-", "th-4-plus", "th-4x", "th-2026.11.28", "2.1.0", "v2.1.0", ""}) {
    EXPECT_EQ(thai_release::fromTag(tag), -1) << tag;
  }
  EXPECT_EQ(thai_release::fromTag(nullptr), -1);
}

TEST(ThaiRelease, FromVersion) {
  EXPECT_EQ(thai_release::fromVersion("2.0.0-th4"), 4);
  EXPECT_EQ(thai_release::fromVersion("2.1.0-th12"), 12);
  EXPECT_EQ(thai_release::fromVersion("2.0.0-th4-rc+abc1234"), 4);
  EXPECT_EQ(thai_release::fromVersion("2.0.0-th4-slim"), 4);
  for (const char* version : {"2.0.0", "2.0.0-x4pro", "2.0.0-th"}) {
    EXPECT_EQ(thai_release::fromVersion(version), -1) << version;
  }
  EXPECT_EQ(thai_release::fromVersion(nullptr), -1);
}

TEST(ThaiRelease, IsNewer) {
  EXPECT_TRUE(thai_release::isNewer("th-5", "2.0.0-th4"));
  EXPECT_FALSE(thai_release::isNewer("th-4", "2.0.0-th4"));
  EXPECT_FALSE(thai_release::isNewer("th-3", "2.0.0-th4"));
  EXPECT_TRUE(thai_release::isNewer("th-4", "2.0.0-th4-rc+abc"));
  EXPECT_FALSE(thai_release::isNewer(nullptr, "2.0.0-th4"));
  EXPECT_FALSE(thai_release::isNewer("th-5", nullptr));
}

TEST(ThaiRelease, UpstreamTagNeverNewer) {
  EXPECT_FALSE(thai_release::isNewer("2.1.0", "2.0.0-th4"));
  EXPECT_FALSE(thai_release::isNewer("v9.9.9", "2.0.0-th4"));
}

TEST(ThaiRelease, DevBuildNeverNewer) { EXPECT_FALSE(thai_release::isNewer("th-5", "2.0.0-dev-thai-2.0.0-abc1234")); }

TEST(ThaiRelease, MultiDigit) { EXPECT_TRUE(thai_release::isNewer("th-10", "2.0.0-th9")); }
