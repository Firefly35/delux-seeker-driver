/*!************************************************************
 * \file
 * \brief     Value types of the portable drawing API
 * \details   Points, rectangles, colors, gradients and shadows used by
 *            ICanvas and the shared mouse drawing. Coordinates are in
 *            canvas units, y pointing down.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#ifndef SEEKERD_CANVASTYPES_HPP
#define SEEKERD_CANVASTYPES_HPP

#include <vector>

namespace loniric::seekerd {

struct Point
{
    double x = 0;
    double y = 0;
};

struct Rect
{
    double x = 0;
    double y = 0;
    double width = 0;
    double height = 0;
};

// Components between 0 and 1. A gray (equal red, green and blue) is drawn in
// the platform's gray color space, where it has one.
struct Color
{
    double red = 0;
    double green = 0;
    double blue = 0;
    double alpha = 1;
};

struct GradientStop
{
    Color color;
    double location = 0;  // 0 to 1
};

using Gradient = std::vector<GradientStop>;

// Shadow cast by a filled shape, as with AppKit: offset (y pointing down)
// and blur radius are in device points, not scaled with the canvas.
struct Shadow
{
    Color color;
    double blur = 0;
    double offsetX = 0;
    double offsetY = 0;
};

inline Color gray(double white, double alpha = 1)
{
    return {white, white, white, alpha};
}

inline bool isGray(const Color & color)
{
    return color.red == color.green && color.green == color.blue;
}

inline Color withAlpha(const Color & color, double alpha)
{
    return {color.red, color.green, color.blue, alpha};
}

// Rectangle grown (negative insets) or shrunk on each side, like NSInsetRect.
inline Rect insetRect(const Rect & rect, double dx, double dy)
{
    return {rect.x + dx, rect.y + dy, rect.width - 2 * dx, rect.height - 2 * dy};
}

// Colors spread evenly from 0 to 1.
Gradient evenGradient(const std::vector<Color> & colors);

} // namespace loniric::seekerd

#endif //SEEKERD_CANVASTYPES_HPP
