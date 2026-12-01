/*!************************************************************
 * \file
 * \brief     This file contains the implementation of the Path class
 * \details   Path recording, transformation and tight bounds, plus the
 *            spline and hexagon builders of the shared mouse drawing.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#include "Path.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace loniric::seekerd {

namespace {

// Bounds being accumulated: empty until the first point.
struct BoundsAccumulator
{
    bool empty = true;
    double minX = 0;
    double minY = 0;
    double maxX = 0;
    double maxY = 0;

    void add(Point point)
    {
        if (empty) {
            minX = maxX = point.x;
            minY = maxY = point.y;
            empty = false;
            return;
        }
        minX = std::min(minX, point.x);
        maxX = std::max(maxX, point.x);
        minY = std::min(minY, point.y);
        maxY = std::max(maxY, point.y);
    }
};

double cubicAt(double p0, double p1, double p2, double p3, double t)
{
    const double u = 1 - t;
    return u * u * u * p0 + 3 * u * u * t * p1 + 3 * u * t * t * p2 + t * t * t * p3;
}

// Parameters in ]0, 1[ where one coordinate of a cubic Bézier curve reaches
// an extremum: roots of its derivative a·t² + b·t + c.
std::vector<double> cubicExtrema(double p0, double p1, double p2, double p3)
{
    const double a = 3 * (-p0 + 3 * p1 - 3 * p2 + p3);
    const double b = 6 * (p0 - 2 * p1 + p2);
    const double c = 3 * (p1 - p0);
    std::vector<double> roots;
    if (std::abs(a) < 1e-12) {
        if (std::abs(b) > 1e-12) {
            roots.push_back(-c / b);
        }
    } else {
        const double discriminant = b * b - 4 * a * c;
        if (discriminant >= 0) {
            const double root = std::sqrt(discriminant);
            roots.push_back((-b + root) / (2 * a));
            roots.push_back((-b - root) / (2 * a));
        }
    }
    std::erase_if(roots, [](double t) { return t <= 0 || t >= 1; });
    return roots;
}

Point mapPoint(Point point, double scale, Point offset)
{
    return {offset.x + point.x * scale, offset.y + point.y * scale};
}

// Rectangle mapped through its corners, like the panel's photo transforms.
Rect mapRect(const Rect & rect, double scale, Point offset)
{
    const Point topLeft = mapPoint({rect.x, rect.y}, scale, offset);
    const Point bottomRight =
        mapPoint({rect.x + rect.width, rect.y + rect.height}, scale, offset);
    return {topLeft.x, topLeft.y, bottomRight.x - topLeft.x, bottomRight.y - topLeft.y};
}

} // namespace

void Path::moveTo(Point point)
{
    PathElement element;
    element.type = PathElementType::MoveTo;
    element.points[0] = point;
    m_elements.push_back(element);
}

void Path::lineTo(Point point)
{
    PathElement element;
    element.type = PathElementType::LineTo;
    element.points[0] = point;
    m_elements.push_back(element);
}

void Path::curveTo(Point control1, Point control2, Point end)
{
    PathElement element;
    element.type = PathElementType::CurveTo;
    element.points = {control1, control2, end};
    m_elements.push_back(element);
}

void Path::close()
{
    PathElement element;
    element.type = PathElementType::Close;
    m_elements.push_back(element);
}

void Path::addOval(const Rect & rect)
{
    PathElement element;
    element.type = PathElementType::Oval;
    element.rect = rect;
    m_elements.push_back(element);
}

void Path::addRoundedRect(const Rect & rect, double radius)
{
    PathElement element;
    element.type = PathElementType::RoundedRect;
    element.rect = rect;
    element.radius = radius;
    m_elements.push_back(element);
}

Path Path::transformed(double scale, Point offset) const
{
    Path result;
    result.m_elements = m_elements;
    for (PathElement & element : result.m_elements) {
        for (Point & point : element.points) {
            point = mapPoint(point, scale, offset);
        }
        element.rect = mapRect(element.rect, scale, offset);
        element.radius *= scale;
    }
    return result;
}

Rect Path::getBounds() const
{
    BoundsAccumulator bounds;
    Point current;
    Point subpathStart;
    for (const PathElement & element : m_elements) {
        switch (element.type) {
            case PathElementType::MoveTo:
                current = subpathStart = element.points[0];
                bounds.add(current);
                break;
            case PathElementType::LineTo:
                current = element.points[0];
                bounds.add(current);
                break;
            case PathElementType::CurveTo: {
                const auto & [c1, c2, end] = element.points;
                std::vector<double> ts = cubicExtrema(current.x, c1.x, c2.x, end.x);
                const std::vector<double> ty = cubicExtrema(current.y, c1.y, c2.y, end.y);
                ts.insert(ts.end(), ty.begin(), ty.end());
                for (const double t : ts) {
                    bounds.add({cubicAt(current.x, c1.x, c2.x, end.x, t),
                                cubicAt(current.y, c1.y, c2.y, end.y, t)});
                }
                current = end;
                bounds.add(current);
                break;
            }
            case PathElementType::Close:
                current = subpathStart;
                break;
            case PathElementType::Oval:
            case PathElementType::RoundedRect:
                bounds.add({element.rect.x, element.rect.y});
                bounds.add({element.rect.x + element.rect.width,
                            element.rect.y + element.rect.height});
                break;
        }
    }
    if (bounds.empty) {
        return {};
    }
    return {bounds.minX, bounds.minY, bounds.maxX - bounds.minX, bounds.maxY - bounds.minY};
}

const std::vector<PathElement> & Path::getElements() const
{
    return m_elements;
}

Path smoothPath(const Point * points, std::size_t count)
{
    Path path;
    if (points == nullptr || count < 2) {
        return path;
    }
    path.moveTo(points[0]);
    for (std::size_t i = 0; i < count; ++i) {
        const Point p0 = points[(i + count - 1) % count];
        const Point p1 = points[i];
        const Point p2 = points[(i + 1) % count];
        const Point p3 = points[(i + 2) % count];
        path.curveTo({p1.x + (p2.x - p0.x) / 6, p1.y + (p2.y - p0.y) / 6},
                     {p2.x - (p3.x - p1.x) / 6, p2.y - (p3.y - p1.y) / 6}, p2);
    }
    path.close();
    return path;
}

Path smoothOpenPath(const Point * points, std::size_t count)
{
    Path path;
    if (points == nullptr || count < 2) {
        return path;
    }
    path.moveTo(points[0]);
    for (std::size_t i = 0; i + 1 < count; ++i) {
        const Point p0 = points[i == 0 ? 0 : i - 1];
        const Point p1 = points[i];
        const Point p2 = points[i + 1];
        const Point p3 = points[i + 2 < count ? i + 2 : count - 1];
        path.curveTo({p1.x + (p2.x - p0.x) / 6, p1.y + (p2.y - p0.y) / 6},
                     {p2.x - (p3.x - p1.x) / 6, p2.y - (p3.y - p1.y) / 6}, p2);
    }
    return path;
}

Path hexagon(Point center, double radius)
{
    constexpr double PI = std::numbers::pi;
    Path path;
    for (int k = 0; k < 6; ++k) {
        const double angle = PI / 6 + k * PI / 3;
        const Point vertex = {center.x + radius * std::cos(angle),
                              center.y + radius * std::sin(angle)};
        if (k == 0) {
            path.moveTo(vertex);
        } else {
            path.lineTo(vertex);
        }
    }
    path.close();
    return path;
}

} // namespace loniric::seekerd
