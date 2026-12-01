/*!************************************************************
 * \file
 * \brief     This file contains the helpers of the drawing value types
 * \copyright Copyright (c) 2026 Loïc Touraine\n
 *            SPDX-License-Identifier: MIT
 ***************************************************************/

#include "CanvasTypes.hpp"

#include <cstddef>

namespace org::seekerd {

Gradient evenGradient(const std::vector<Color> & colors)
{
    Gradient gradient;
    if (colors.empty()) {
        return gradient;
    }
    const std::size_t last = colors.size() - 1;
    for (std::size_t i = 0; i < colors.size(); ++i) {
        const double location =
            last == 0 ? 0 : static_cast<double>(i) / static_cast<double>(last);
        gradient.push_back({colors[i], location});
    }
    return gradient;
}

} // namespace org::seekerd
