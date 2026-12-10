// ps5-homebrew-ui - App version parsing tests.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/version.hpp"

#include <gtest/gtest.h>

#ifndef HUI_SOURCE_DIR
#define HUI_SOURCE_DIR "."
#endif

TEST(Version, ReadsContentVersion)
{
    EXPECT_EQ(hui::content_version(R"({"titleId": "PPSA99006", "contentVersion": "01.002.030"})"),
              "01.002.030");
    EXPECT_EQ(hui::content_version(R"({"contentVersion":"12.345.678","x":1})"), "12.345.678");
}

TEST(Version, RejectsMissingOrMalformed)
{
    EXPECT_EQ(hui::content_version("{}"), "");
    EXPECT_EQ(hui::content_version(R"({"contentVersion": "1.0.0"})"), "");
    EXPECT_EQ(hui::content_version(R"({"contentVersion": "01.00a.000"})"), "");
    EXPECT_EQ(hui::content_version(R"({"contentVersion": )"), "");
}

TEST(Version, DisplaysOnlyTheFirstFieldWithoutPadding)
{
    EXPECT_EQ(hui::release_version("01.000.020"), "1.000.020");
    EXPECT_EQ(hui::release_version("1.000.020"), "1.000.020");
    EXPECT_EQ(hui::release_version("12.001.020"), "12.001.020");
    EXPECT_EQ(hui::release_version("00.001.020"), "0.001.020");
    EXPECT_EQ(hui::release_version(""), "");
}

TEST(Version, TheRepositoryParamJsonHasOne)
{
    const std::string version =
        hui::read_content_version(std::string(HUI_SOURCE_DIR) + "/sce_sys/param.json");
    // N.NNN.NNN, the release tag as written (no leading zero).
    EXPECT_EQ(version.size(), 9u) << version;
    EXPECT_NE(version.front(), '0') << version;
    EXPECT_EQ(hui::read_content_version("/nonexistent/param.json"), "");
}
