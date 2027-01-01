// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <array>

namespace cutefish::appearance {

// The weights the desktop's own text is drawn at, and the one a session starts on.
// Regular, Medium, Semibold and Bold are the four a UI is built from - the set SF
// Pro is drawn in, and the set Inter, the face Mori ships for it, also has (see
// FONTS.md). The setting is a number rather than a name because the numbers are
// what both families answer to, so a choice survives the family changing under it.
inline constexpr std::array<int, 4> kFontWeights = {400, 500, 600, 700};

// A Mori session that was never asked for anything draws Semibold, which is the
// weight Mori's interface is designed at: it is heavy enough to keep a 16-pixel
// label legible against a light panel, which 400 is not, and light enough that a
// Bold heading is still a step up. Regular stays one choice away on Settings'
// Fonts page, and a file that already named a weight is never moved by this -
// ThemeManager only writes it where the key is missing.
inline constexpr int kDefaultFontWeight = 600;

// The nearest weight the desktop draws to whatever a program wrote. Nothing here
// rejects a number: a stored 550 is a real opinion about the text, and the answer
// has to be one of the four the session can actually apply.
int fitFontWeight(int weight);

// Pango's own word for a weight, which is what a GTK font description is parsed
// from. Empty for Regular, which a description leaves out.
const char* pangoFontWeight(int weight);

} // namespace cutefish::appearance
