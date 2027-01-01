// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include <algorithm>
#include <gtest/gtest.h>

#include "../appearance/fontweight.h"

using cutefish::appearance::fitFontWeight;
using cutefish::appearance::pangoFontWeight;

// The setting is a number because the numbers are what both SF Pro and Inter - the
// face Mori ships, see FONTS.md - answer to. Four of them, in order, and the desktop
// starts on Semibold: the weight Mori's interface is drawn at, and the one that keeps
// a small label legible on a light panel. Regular stays offered.
TEST(FontWeight, OffersTheFourUiWeights)
{
    ASSERT_EQ(4u, cutefish::appearance::kFontWeights.size());
    EXPECT_EQ(400, cutefish::appearance::kFontWeights[0]);
    EXPECT_EQ(500, cutefish::appearance::kFontWeights[1]);
    EXPECT_EQ(600, cutefish::appearance::kFontWeights[2]);
    EXPECT_EQ(700, cutefish::appearance::kFontWeights[3]);
    EXPECT_EQ(600, cutefish::appearance::kDefaultFontWeight);
    // The default is one of the weights the session can apply, so a first boot
    // needs nothing fitted.
    EXPECT_NE(std::find(cutefish::appearance::kFontWeights.begin(), cutefish::appearance::kFontWeights.end(),
                        cutefish::appearance::kDefaultFontWeight),
              cutefish::appearance::kFontWeights.end());
}

TEST(FontWeight, TheFourWeightsPassThrough)
{
    for (const int weight : cutefish::appearance::kFontWeights)
        EXPECT_EQ(weight, fitFontWeight(weight)) << weight;
}

// A number from another program is fitted rather than refused: 550 is a real opinion
// about the text, and the session has to answer it with a weight it can apply.
TEST(FontWeight, AnythingElseIsTheNearestOne)
{
    EXPECT_EQ(400, fitFontWeight(0));
    EXPECT_EQ(400, fitFontWeight(-30));
    EXPECT_EQ(400, fitFontWeight(420));
    EXPECT_EQ(500, fitFontWeight(460));
    EXPECT_EQ(500, fitFontWeight(540));
    EXPECT_EQ(600, fitFontWeight(560));
    EXPECT_EQ(700, fitFontWeight(680));
    EXPECT_EQ(700, fitFontWeight(1000));
    // Exactly halfway goes to the lighter one, so the answer does not depend on
    // which way a caller happened to count.
    EXPECT_EQ(400, fitFontWeight(450));
    EXPECT_EQ(500, fitFontWeight(550));
    EXPECT_EQ(600, fitFontWeight(650));
}

// The words are Pango's own, because they are read back out of a GTK font
// description; Regular is the one a description leaves out.
TEST(FontWeight, NamesWhatPangoParses)
{
    EXPECT_STREQ("", pangoFontWeight(400));
    EXPECT_STREQ("Medium", pangoFontWeight(500));
    EXPECT_STREQ("Semi Bold", pangoFontWeight(600));
    EXPECT_STREQ("Bold", pangoFontWeight(700));
    // A number is named by the weight it is fitted to, never by itself.
    EXPECT_STREQ("Medium", pangoFontWeight(480));
    EXPECT_STREQ("Bold", pangoFontWeight(9999));
}
