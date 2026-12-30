// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include "cursortheme.h"

namespace cutefish::appearance {

std::string resolvedCursorTheme(bool follows, bool darkMode, const std::string &named)
{
    if (follows)
        return darkMode ? kDarkCursorTheme : kLightCursorTheme;
    return named.empty() ? "default" : named;
}

} // namespace cutefish::appearance
