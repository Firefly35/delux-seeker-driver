/*!************************************************************
 * \file
 * \brief     This file contains the helpers of the drawing value types
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#include "CanvasTypes.hpp"

#include <cstddef>

namespace loniric::seekerd {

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

} // namespace loniric::seekerd
