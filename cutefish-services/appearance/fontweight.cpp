// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include "fontweight.h"

#include <algorithm>
#include <iterator>

namespace cutefish::appearance {

int fitFontWeight(int weight)
{
    const auto next = std::lower_bound(kFontWeights.begin(), kFontWeights.end(), weight);
    if (next == kFontWeights.begin())
        return *next;
    if (next == kFontWeights.end())
        return kFontWeights.back();
    // Between two: the closer one, and the lighter one exactly halfway, so a weight
    // written for a family with more of them settles the same way every time.
    const int below = *std::prev(next);
    return (weight - below) > (*next - weight) ? *next : below;
}

const char* pangoFontWeight(int weight)
{
    switch (fitFontWeight(weight)) {
    case 500:
        return "Medium";
    case 600:
        return "Semi Bold";
    case 700:
        return "Bold";
    default:
        return "";
    }
}

} // namespace cutefish::appearance
