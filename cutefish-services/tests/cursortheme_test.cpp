// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include <gtest/gtest.h>

#include "cursortheme.h"

using namespace cutefish::appearance;

// Following the mode is what makes the pointer change with the desktop, so the
// two answers have to be the two tones Mori ships and nothing else.
TEST(CursorTheme, FollowingTheModeNamesTheToneTheModeWants)
{
    EXPECT_EQ(resolvedCursorTheme(true, false, "breeze_cursors"), "Mori");
    EXPECT_EQ(resolvedCursorTheme(true, true, "breeze_cursors"), "Mori-dark");
    // A session already holding the right tone is not sent a different one.
    EXPECT_EQ(resolvedCursorTheme(true, true, "Mori-dark"), "Mori-dark");
}

// Not following means the user named a pointer and the desktop keeps it, in both
// modes, because that is what naming one means.
TEST(CursorTheme, NotFollowingKeepsTheNamedTheme)
{
    EXPECT_EQ(resolvedCursorTheme(false, false, "breeze_cursors"), "breeze_cursors");
    EXPECT_EQ(resolvedCursorTheme(false, true, "breeze_cursors"), "breeze_cursors");
    EXPECT_EQ(resolvedCursorTheme(false, true, "Yaru"), "Yaru");
}

// An unset name is not an empty theme: every cursor loader understands "default",
// and an empty string is a name no loader looks up at all.
TEST(CursorTheme, AnUnsetThemeIsX11sDefault)
{
    EXPECT_EQ(resolvedCursorTheme(false, false, ""), "default");
    EXPECT_EQ(resolvedCursorTheme(false, true, ""), "default");
}

// The tones are the directories mori-icon-theme installs, so a name written here
// has to be a name that exists on disk.
TEST(CursorTheme, TheTonesAreTheInstalledThemeNames)
{
    EXPECT_STREQ(kLightCursorTheme, "Mori");
    EXPECT_STREQ(kDarkCursorTheme, "Mori-dark");
}
