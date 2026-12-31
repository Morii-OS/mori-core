// The face Mori draws the interface in, and what happens on a machine that does not have it.

#include <gtest/gtest.h>

#include <set>
#include <string>

#include "uifont.h"

using namespace cutefish::appearance;

TEST(UiFont, SFProIsTakenTheMomentTheMachineHasIt)
{
    // The design is drawn to SF Pro, so a machine that already has it - licensed and installed
    // by its own user, since Mori may not distribute it - should not have to be told twice.
    EXPECT_EQ("SF Pro", preferredUiFont({"SF Pro", "Inter", "Noto Sans"}));
    EXPECT_EQ("SF Pro", preferredUiFont({"Inter", "SF Pro", "DejaVu Sans"}));
}

TEST(UiFont, ATextFamilyWithoutTheHeadWeightIsStillTheWholeFamily)
{
    // SF Pro is often installed as its optical families rather than the variable one. Either is
    // a real face with the weights the interface asks for, so both are taken; the plain name
    // still wins when both are present.
    EXPECT_EQ("SF Pro Text", preferredUiFont({"SF Pro Text", "Noto Sans"}));
    EXPECT_EQ("SF Pro", preferredUiFont({"SF Pro Text", "SF Pro"}));
}

TEST(UiFont, InterIsTheFaceMoriShipsAndTheAnswerWithoutSFPro)
{
    // This is the ordinary Mori machine: fonts-inter installed, no SF Pro anywhere.
    EXPECT_EQ("Inter", preferredUiFont({"Inter", "Noto Sans", "DejaVu Sans"}));
}

TEST(UiFont, AFaceThatIsNotInstalledIsNeverChosen)
{
    // The point of asking fontconfig rather than writing a name down. A machine with Inter only
    // must not be told to draw in a family it has no faces for.
    EXPECT_EQ("Inter", preferredUiFont({"Inter"}));
    EXPECT_NE("SF Pro", preferredUiFont({"Inter", "Noto Sans"}));
}

TEST(UiFont, ThereIsAlwaysAnAnswer)
{
    // Every caller writes the result somewhere - a settings file, a font description, a
    // fontconfig match - so an empty answer is not available. The tail of the list is the face
    // fontconfig itself falls back to, which is why asking for it changes nothing about the
    // text drawn on a machine that has none of the preferred families.
    EXPECT_EQ("DejaVu Sans", preferredUiFont({}));
    EXPECT_EQ("DejaVu Sans", preferredUiFont({"Comic Sans MS"}));
    EXPECT_EQ("Noto Sans", preferredUiFont({"Noto Sans", "Liberation Sans"}));
}

TEST(UiFont, TheOrderIsTheDesignDecidedOn)
{
    // A test on the list itself, so that reordering it is a decision rather than a slip: SF Pro
    // first because that is the face the interface is drawn to, Inter after it because that is
    // the face Mori is allowed to ship, and a face every Debian system has at the end.
    ASSERT_EQ(5u, kUiFontFamilies.size());
    EXPECT_STREQ("SF Pro", kUiFontFamilies[0]);
    EXPECT_STREQ("SF Pro Text", kUiFontFamilies[1]);
    EXPECT_STREQ("Inter", kUiFontFamilies[2]);
    EXPECT_STREQ("Noto Sans", kUiFontFamilies[3]);
    EXPECT_STREQ("DejaVu Sans", kUiFontFamilies[4]);
}
