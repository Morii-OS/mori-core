// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include "uifont.h"

namespace cutefish::appearance {

std::string preferredUiFont(const std::set<std::string> &knownFamilies)
{
    for (const char *family : kUiFontFamilies) {
        if (knownFamilies.count(family) > 0)
            return family;
    }

    return kUiFontFamilies.back();
}

} // namespace cutefish::appearance
