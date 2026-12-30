// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <string>

namespace cutefish::appearance {

// The two tones of Mori's own pointer shapes, installed by mori-icon-theme as
// /usr/share/icons/<name>. They are one drawing in two colours, so a session
// that follows the mode swaps the pointer along with everything else, and one
// that does not keeps whatever name it was given.
inline constexpr const char *kLightCursorTheme = "Mori";
inline constexpr const char *kDarkCursorTheme = "Mori-dark";

// The pointer theme a session holds. Following the mode answers with the tone the
// mode wants - which is why the theme ships two of them; not following answers
// with the name the user chose, and an empty or unset name is X11's own
// "default", which every loader understands. A session that never named a pointer
// starts out following, so it gets Mori's shapes, and a session that did keeps
// them, so an upgrade does not move a working configuration.
std::string resolvedCursorTheme(bool follows, bool darkMode, const std::string &named);

} // namespace cutefish::appearance
