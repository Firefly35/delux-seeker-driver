/*!************************************************************
 * \file
 * \brief     This file contains the shared drawing of the mouse
 * \details   Two three-quarter views, thumb side and finger side, redrawn
 *            from Loïc's photos. Shapes are described in photo pixels, then
 *            mapped into the canvas; the control mapping comes from his
 *            answers: top disc = DPI button, small oval on the flank =
 *            thumb wheel, rectangular buttons = front (forward) and rear
 *            (back). The strip along the top, on the finger side, is the
 *            plastic frame around the buttons, not a key.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#include "MouseViews.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>

#include "MouseViewsData.hpp"
#include "Path.hpp"

namespace loniric::seekerd {

namespace {

using namespace mousedata;

// Photo pixels → canvas: scale, then translate.
struct ViewTransform
{
    double scale = 1;
    Point offset;

    Point at(double x, double y) const
    {
        return {offset.x + x * scale, offset.y + y * scale};
    }

    Rect rect(double x0, double y0, double x1, double y1) const
    {
        const Point a = at(x0, y0);
        const Point b = at(x1, y1);
        return {a.x, a.y, b.x - a.x, b.y - a.y};
    }
};

const ViewTransform THUMB_TRANSFORM = {0.43, {-87.5, -25}};
const ViewTransform FINGER_TRANSFORM = {0.38, {39.3, 21.6}};

// Hexagonal tiling, as on the LED panel and the hand rest.
struct HexPattern
{
    double radius = 0;
    Color color;
    Point center;          // alpha (and size if shrinking) fade away from it
    double falloff = 0;    // fading distance; 0 = no fading
    bool outlined = false;
    bool shrinking = false;
    double stretch = 1;    // elongates the fading vertically
};

template <std::size_t N>
Path shape(const ViewTransform & transform, const Point (&points)[N])
{
    return smoothPath(points).transformed(transform.scale, transform.offset);
}

template <std::size_t N>
Path openShape(const ViewTransform & transform, const Point (&points)[N])
{
    return smoothOpenPath(points).transformed(transform.scale, transform.offset);
}

Path oval(const ViewTransform & transform, double cx, double cy, double rx, double ry)
{
    Path path;
    path.addOval(transform.rect(cx - rx, cy - ry, cx + rx, cy + ry));
    return path;
}

template <std::size_t N>
Path polyline(const ViewTransform & transform, const Point (&points)[N])
{
    Path path;
    path.moveTo(transform.at(points[0].x, points[0].y));
    for (std::size_t i = 1; i < N; ++i) {
        path.lineTo(transform.at(points[i].x, points[i].y));
    }
    return path;
}

Color ledBlue(double alpha)
{
    return {0.25, 0.42, 1, alpha};
}

void fillWithShadow(ICanvas & canvas, const Path & path, const Color & color, double blur,
                    double offsetX, double offsetY, double alpha)
{
    canvas.fillWithShadow(path, color, {gray(0, alpha), blur, offsetX, offsetY});
}

void drawHexes(ICanvas & canvas, const Path & clip, const Rect & area, const HexPattern & pattern)
{
    canvas.save();
    canvas.clip(clip);
    const double dx = pattern.radius * 2.05;
    const double dy = pattern.radius * 1.78;
    int row = 0;
    for (double y = area.y; y < area.y + area.height; y += dy, ++row) {
        for (double x = area.x + (row % 2) * dx / 2; x < area.x + area.width; x += dx) {
            const double distance =
                std::hypot(x - pattern.center.x, (y - pattern.center.y) / pattern.stretch);
            const double closeness =
                pattern.falloff > 0 ? std::max(0.0, 1 - distance / pattern.falloff) : 1;
            const double alpha = pattern.shrinking ? 0.45 + 0.55 * closeness
                                                   : std::max(0.12, closeness);
            const double size = pattern.shrinking ? 0.45 + 0.55 * closeness : 1;
            const Path hex = hexagon({x, y}, pattern.radius * 0.78 * size);
            const Color color = withAlpha(pattern.color, pattern.color.alpha * alpha);
            if (pattern.outlined) {
                canvas.stroke(hex, 0.8, color);
            } else {
                canvas.fill(hex, color);
            }
        }
    }
    canvas.restore();
}

void drawGloss(ICanvas & canvas, const Path & path, double angle)
{
    canvas.fill(path, gray(0.06));
    canvas.fillLinearGradient(path,
                              {{gray(1, 0), 0.0},
                               {gray(1, 0.14), 0.4},
                               {gray(1, 0.03), 0.65},
                               {gray(1, 0), 1.0}},
                              angle);
    canvas.stroke(path, 1, gray(0.02));
}

void drawDisc(ICanvas & canvas, const Path & ring, const Path & plateau)
{
    canvas.fill(ring, gray(0.03));
    canvas.fillLinearGradient(plateau, evenGradient({gray(0.27), gray(0.12)}), -70);
    canvas.stroke(plateau, 1, gray(0.42, 0.6));
}

void drawKey(ICanvas & canvas, const Path & key)
{
    canvas.fillLinearGradient(key, evenGradient({gray(0.3), gray(0.14)}), -90);
    canvas.stroke(key, 1.4, gray(0.02));
}

void drawThumbSide(ICanvas & canvas)
{
    const ViewTransform & t = THUMB_TRANSFORM;
    const Path outline = shape(t, THUMB_OUTLINE);
    fillWithShadow(canvas, outline, gray(0.13), 16, 0, 5, 0.35);

    // Hand rest: honeycomb texture on its top surface, above the smooth band
    // of its front edge (THUMB_REST_RIM).
    const Path rimLine = openShape(t, THUMB_REST_RIM);
    Path above = rimLine;
    above.lineTo(t.at(2100, 1000));
    above.lineTo(t.at(2100, -100));
    above.lineTo(t.at(1250, -100));
    above.lineTo(t.at(1250, 1163));
    above.close();
    canvas.save();
    canvas.clip(above);
    drawHexes(canvas, outline, outline.getBounds(),
              {7, gray(0.3, 0.3), t.at(1650, 1000), 260, true, false});
    canvas.restore();
    Path band = rimLine;
    band.lineTo(t.at(2100, 1400));
    band.lineTo(t.at(1250, 1400));
    band.close();
    canvas.save();
    canvas.clip(outline);
    canvas.fill(band, gray(0.17));
    canvas.stroke(rimLine, 1, gray(0.3, 0.8));
    canvas.restore();
    canvas.stroke(outline, 1, gray(0.32));

    const Path body = shape(t, THUMB_BODY);
    fillWithShadow(canvas, body, gray(0.17), 10, 2, 3, 0.4);
    canvas.fillLinearGradient(body, evenGradient({gray(0.27), gray(0.2), gray(0.12)}), -80);

    // Sole: the lighter strip under the bottom edge of the shell.
    const Path soleLine = openShape(t, THUMB_SOLE);
    Path sole = soleLine;
    sole.lineTo(t.at(1300, 1300));
    sole.lineTo(t.at(300, 1300));
    sole.close();
    canvas.save();
    canvas.clip(body);
    canvas.fill(sole, gray(0.24));
    canvas.restore();
    canvas.stroke(soleLine, 1.2, gray(0.04));

    // Thumb rest: wave-shaped grooves below the thumb wheel.
    for (int k = 0; k < 6; ++k) {
        const double x = 520 + 42 * k;
        Path groove;
        groove.moveTo(t.at(x, 690 + 6 * k));
        groove.curveTo(t.at(x + 34, 740 + 6 * k), t.at(x + 30, 820 - 4 * k),
                       t.at(x - 4, 860 - 4 * k));
        canvas.stroke(groove, 1.6, gray(0.33, 0.55 - 0.05 * k));
    }
    canvas.stroke(body, 1.2, gray(0.36));

    const Path honeycomb = shape(t, THUMB_HONEYCOMB);
    drawHexes(canvas, honeycomb, insetRect(honeycomb.getBounds(), -8, -8),
              {9, ledBlue(0.95), t.at(1200, 700), 120, false, true, 1.5});

    drawGloss(canvas, shape(t, THUMB_RIDGE), -15);
    canvas.stroke(openShape(t, THUMB_SEAM), 1.6, gray(0.03));

    drawDisc(canvas, oval(t, 808, 288, 112, 48), oval(t, 796, 276, 82, 28));

    // Thumb wheel: a dome in its round socket.
    const Path socket = oval(t, 708, 528, 100, 90);
    canvas.fill(socket, gray(0.07));
    canvas.stroke(socket, 1, gray(0.34));
    const Path wheel = oval(t, 714, 532, 88, 80);
    canvas.fillRadialGradient(wheel, evenGradient({gray(0.78), gray(0.16)}), {0.2, -0.3});
    canvas.stroke(wheel, 1, gray(0.04));

    drawKey(canvas, shape(t, THUMB_BUTTON_FRONT));
    drawKey(canvas, shape(t, THUMB_BUTTON_BACK));
}

void drawFingerSide(ICanvas & canvas)
{
    const ViewTransform & t = FINGER_TRANSFORM;
    const Path outline = shape(t, FINGER_OUTLINE);
    fillWithShadow(canvas, outline, gray(0.13), 16, 0, 5, 0.35);

    // Front edge of the base: a smooth band below the FINGER_RIM line; the
    // top surface, above it, carries the honeycomb texture.
    const Path rimLine = openShape(t, FINGER_RIM);
    Path rim = rimLine;
    rim.lineTo(t.at(std::end(FINGER_RIM)[-1].x, 1600));
    rim.lineTo(t.at(FINGER_RIM[0].x - 100, 1600));
    rim.close();
    canvas.save();
    Path above = rimLine;
    above.lineTo(t.at(2000, 1000));
    above.lineTo(t.at(2000, -100));
    above.lineTo(t.at(-100, -100));
    above.close();
    canvas.clip(above);
    drawHexes(canvas, outline, outline.getBounds(),
              {7, gray(0.3, 0.3), t.at(700, 1150), 260, true, false});
    canvas.restore();
    canvas.save();
    canvas.clip(outline);
    canvas.fill(rim, gray(0.17));
    canvas.restore();
    canvas.stroke(rimLine, 1, gray(0.3, 0.8));
    canvas.stroke(outline, 1, gray(0.32));

    const Path body = shape(t, FINGER_BODY);
    fillWithShadow(canvas, body, gray(0.17), 10, -2, 3, 0.4);
    canvas.fillLinearGradient(body, evenGradient({gray(0.12), gray(0.2), gray(0.26)}), -15);
    canvas.stroke(body, 1.2, gray(0.36));

    const Path honeycomb = shape(t, FINGER_HONEYCOMB);
    drawHexes(canvas, honeycomb, insetRect(honeycomb.getBounds(), -8, -8),
              {7, ledBlue(0.95), t.at(860, 560), 150, false, true, 1.8});
    canvas.stroke(polyline(t, FINGER_BACK_SEAM), 1.4, gray(0.03));
    canvas.stroke(polyline(t, FINGER_BASE_SEAM), 2.5, gray(0.05));

    // Glossy plastic frame around the buttons, along the top.
    drawGloss(canvas, shape(t, FINGER_TRIM), -25);

    // DPI button, seen edge-on at the top.
    drawDisc(canvas, oval(t, 1300, 68, 82, 16), oval(t, 1300, 66, 64, 10));

    // Left click / right click seam, interrupted by the wheel.
    Path seam;
    seam.moveTo(t.at(1185, 522));
    seam.lineTo(t.at(1550, 598));
    seam.moveTo(t.at(1745, 652));
    seam.lineTo(t.at(1815, 666));
    canvas.stroke(seam, 1.4, gray(0.03));

    // Scroll wheel in its slot, tilted like the seam.
    const Point center = t.at(1648, 619);
    canvas.save();
    canvas.rotate(center, 11.8);
    const Rect slot = {center.x - 205 * t.scale / 2, center.y - 108 * t.scale / 2,
                       205 * t.scale, 108 * t.scale};
    Path slotPath;
    slotPath.addRoundedRect(slot, 12);
    canvas.fill(slotPath, gray(0.02));
    const Rect tire = insetRect(slot, 5, 5);
    Path wheel;
    wheel.addRoundedRect(tire, 9);
    canvas.fillLinearGradient(wheel, evenGradient({gray(0.3), gray(0.08)}), -90);
    canvas.clip(wheel);
    for (double x = tire.x + 4; x < tire.x + tire.width; x += 5) {
        Path tread;
        tread.moveTo({x, tire.y});
        tread.lineTo({x, tire.y + tire.height});
        canvas.stroke(tread, 1, gray(0.04, 0.7));
    }
    canvas.restore();
}

std::vector<CalloutData> getThumbCallouts()
{
    const ViewTransform & t = THUMB_TRANSFORM;
    return {
        {"dpi", "control.dpi", t.at(796, 276), t.rect(696, 240, 920, 336),
         {20, 44, 170, 54}, false, "subtitle.mouse_managed", nullptr},
        {"wheel_left", "control.wheel_left_short", t.at(670, 532),
         t.rect(610, 440, 714, 620), {230, 20, 180, 54}, true, nullptr, "←"},
        {"wheel_right", "control.wheel_right_short", t.at(758, 532),
         t.rect(714, 440, 810, 620), {580, 20, 180, 54}, true, nullptr, "→"},
        {"button5", "control.button5", t.at(640, 935), t.rect(566, 854, 714, 1014),
         {90, 526, 200, 54}, true, nullptr, nullptr},
        {"button4", "control.button4", t.at(815, 1000), t.rect(720, 912, 907, 1085),
         {300, 526, 200, 54}, true, nullptr, nullptr},
    };
}

std::vector<CalloutData> getFingerCallouts()
{
    const ViewTransform & t = FINGER_TRANSFORM;
    return {
        {"dpi", "control.dpi", t.at(1300, 66), t.rect(1215, 50, 1385, 86),
         {20, 50, 220, 54}, false, "subtitle.mouse_managed", nullptr},
        {"left", "control.left", t.at(1450, 380), t.rect(1180, 120, 1830, 560),
         {20, 120, 220, 54}, false, "subtitle.read_only", nullptr},
        {"right", "control.right", t.at(1450, 820), t.rect(1180, 600, 1800, 1050),
         {20, 190, 220, 54}, false, "subtitle.read_only", nullptr},
        {"middle", "control.middle", t.at(1648, 619), t.rect(1540, 545, 1755, 695),
         {600, 10, 190, 54}, true, nullptr, nullptr},
    };
}

struct SideDescription
{
    void (*draw)(ICanvas &);
    std::vector<CalloutData> (*callouts)();
};

const std::map<MouseSide, SideDescription> SIDES = {
    {MouseSide::Thumb, {drawThumbSide, getThumbCallouts}},
    {MouseSide::Finger, {drawFingerSide, getFingerCallouts}},
};

} // namespace

void drawMouseSide(ICanvas & canvas, MouseSide side)
{
    const auto found = SIDES.find(side);
    if (found == SIDES.end()) {
        return;
    }
    found->second.draw(canvas);
}

std::vector<CalloutData> getCallouts(MouseSide side)
{
    const auto found = SIDES.find(side);
    if (found == SIDES.end()) {
        return {};
    }
    return found->second.callouts();
}

} // namespace loniric::seekerd
