/*!************************************************************
 * \file
 * \brief     This file contains the definition of the Path class
 * \details   A vector path, recorded portably and converted by each
 *            ICanvas implementation into its platform's path type.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#ifndef SEEKERD_PATH_HPP
#define SEEKERD_PATH_HPP

#include <array>
#include <cstddef>
#include <vector>

#include "CanvasTypes.hpp"

namespace loniric::seekerd {

enum class PathElementType { MoveTo, LineTo, CurveTo, Close, Oval, RoundedRect };

// MoveTo and LineTo use points[0]; CurveTo uses points[0] and points[1] as
// control points and points[2] as end point. Oval and RoundedRect are whole
// subpaths described by `rect` (and `radius`), kept as such so that each
// platform draws them with its own primitive.
struct PathElement
{
    PathElementType type = PathElementType::MoveTo;
    std::array<Point, 3> points{};
    Rect rect;
    double radius = 0;
};

/**
 \class Path
 \brief   Vector path made of lines, cubic curves, ovals and rounded rects
 \details Value type: copying a path and extending the copy leaves the
          original unchanged.
*/
class Path
{
    public:
        void moveTo(Point point);
        void lineTo(Point point);
        void curveTo(Point control1, Point control2, Point end);
        void close();
        void addOval(const Rect & rect);
        void addRoundedRect(const Rect & rect, double radius);

        // Copy mapped by p → offset + p × scale.
        Path transformed(double scale, Point offset) const;

        // Tight bounds of the drawn shape, control points excluded (like
        // NSBezierPath.bounds); empty rect for an empty path.
        Rect getBounds() const;

        const std::vector<PathElement> & getElements() const;

    private:
        std::vector<PathElement> m_elements;
};

// Closed Catmull-Rom spline through every point.
Path smoothPath(const Point * points, std::size_t count);

// Open Catmull-Rom spline (end points repeated).
Path smoothOpenPath(const Point * points, std::size_t count);

template <std::size_t N>
Path smoothPath(const Point (&points)[N])
{
    return smoothPath(points, N);
}

template <std::size_t N>
Path smoothOpenPath(const Point (&points)[N])
{
    return smoothOpenPath(points, N);
}

// Regular hexagon with a vertex at 30°.
Path hexagon(Point center, double radius);

} // namespace loniric::seekerd

#endif //SEEKERD_PATH_HPP
