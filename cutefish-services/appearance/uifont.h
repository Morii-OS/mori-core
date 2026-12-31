// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <array>
#include <set>
#include <string>

namespace cutefish::appearance {

// The families Mori is willing to draw the interface in, most preferred first.
//
// SF Pro leads the list because it is the face the interface was drawn to (see FONTS.md).
// It is named here and shipped nowhere: the Apple Font License allows the fonts to be used
// on Apple's own platforms and forbids redistributing them, so Mori points at the family and
// takes it only from a machine that already has it. Inter follows, the SIL OFL face Mori
// ships in its place, and after it the two faces a Debian system has whatever else is
// missing, so there is always a real family to write down.
//
// One list, read by everything that draws text: the family stored for a new session, the
// fontconfig file written for the user, and the login screen's own configuration. A family
// that is not installed is simply never chosen, so nothing here requires SF Pro or asks a
// person to download it.
inline constexpr std::array<const char *, 5> kUiFontFamilies = {"SF Pro", "SF Pro Text", "Inter",
                                                                "Noto Sans", "DejaVu Sans"};

// The first family in kUiFontFamilies that fontconfig knows.
//
// The answer is never empty. Every caller has to write down *some* family - a settings file,
// a font description, a fontconfig match - and when the machine has none of the list, the
// last name is what fontconfig itself falls back to today, so asking for it changes nothing
// about what is drawn.
std::string preferredUiFont(const std::set<std::string> &knownFamilies);

} // namespace cutefish::appearance
