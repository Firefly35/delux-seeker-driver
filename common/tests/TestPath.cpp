/*!************************************************************
 * \file
 * \brief     Tests of the Path class
 * \details   Tight bounds (they place the honeycomb grids of the mouse
 *            drawing), transformation and spline construction. On macOS,
 *            the bounds were also checked equal to NSBezierPath.bounds on
 *            the real outlines; this test keeps them right on Linux, where
 *            no such reference exists.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#include <cmath>
#include <cstdio>
#include <string>

#include "Path.hpp"

namespace {

using namespace loniric::seekerd;

int failureCount = 0;

void check(bool condition, const std::string & what)
{
    if (!condition) {
        std::printf("FAIL: %s\n", what.c_str());
        ++failureCount;
    }
}

bool near(double actual, double expected)
{
    return std::abs(actual - expected) < 1e-9;
}

bool sameRect(const Rect & actual, const Rect & expected)
{
    return near(actual.x, expected.x) && near(actual.y, expected.y)
           && near(actual.width, expected.width) && near(actual.height, expected.height);
}

void testCurveBoundsReachTheExtremum()
{
    // Symmetric arch: its top, at t = 0.5, is 7.5, below the control points
    // (10): neither the end points nor the control points give the bounds.
    Path arch;
    arch.moveTo({0, 0});
    arch.curveTo({0, 10}, {10, 10}, {10, 0});
    check(sameRect(arch.getBounds(), {0, 0, 10, 7.5}), "arch bounds");
}

void testCurveBoundsOnBothAxes()
{
    // S-curve whose x overshoots both ends: x(t) = 30·t(1−t)(1−2t), extrema
    // ±5√3/3 at t = 1/2 ∓ √3/6.
    Path curve;
    curve.moveTo({0, 0});
    curve.curveTo({10, 0}, {-10, 10}, {0, 10});
    const double overshoot = 5 * std::sqrt(3.0) / 3;
    check(sameRect(curve.getBounds(), {-overshoot, 0, 2 * overshoot, 10}), "S-curve bounds");
}

void testOvalsAndRoundedRects()
{
    Path shapes;
    shapes.addOval({10, 20, 30, 40});
    shapes.addRoundedRect({-5, 0, 10, 10}, 3);
    check(sameRect(shapes.getBounds(), {-5, 0, 45, 60}), "oval and rounded rect bounds");
}

void testEmptyPath()
{
    check(sameRect(Path().getBounds(), {}), "empty path bounds");
    const Point single[] = {{1, 1}};
    check(smoothPath(single).getElements().empty(), "spline through one point is empty");
}

void testTransformed()
{
    Path path;
    path.moveTo({10, 20});
    path.addRoundedRect({0, 0, 100, 50}, 8);
    const Path mapped = path.transformed(0.5, {3, -4});
    check(near(mapped.getElements()[0].points[0].x, 8)
              && near(mapped.getElements()[0].points[0].y, 6),
          "transformed point");
    check(sameRect(mapped.getElements()[1].rect, {3, -4, 50, 25}), "transformed rect");
    check(near(mapped.getElements()[1].radius, 4), "transformed radius");
    check(path.getElements()[0].points[0].x == 10, "original left unchanged");
}

void testSmoothPathPassesThroughItsPoints()
{
    const Point square[] = {{0, 0}, {10, 0}, {10, 10}, {0, 10}};
    const Path closed = smoothPath(square);
    // moveTo, one curve per point, close.
    check(closed.getElements().size() == 6, "closed spline element count");
    for (std::size_t i = 0; i < 4; ++i) {
        const Point end = closed.getElements()[i + 1].points[2];
        const Point expected = square[(i + 1) % 4];
        check(near(end.x, expected.x) && near(end.y, expected.y),
              "closed spline passes through point " + std::to_string(i));
    }
    const Path open = smoothOpenPath(square);
    check(open.getElements().size() == 4, "open spline element count");
    check(open.getElements().back().type == PathElementType::CurveTo, "open spline not closed");
}

} // namespace

int main()
{
    testCurveBoundsReachTheExtremum();
    testCurveBoundsOnBothAxes();
    testOvalsAndRoundedRects();
    testEmptyPath();
    testTransformed();
    testSmoothPathPassesThroughItsPoints();
    if (failureCount > 0) {
        std::printf("%d failure(s)\n", failureCount);
        return 1;
    }
    std::printf("TestPath: OK\n");
    return 0;
}
