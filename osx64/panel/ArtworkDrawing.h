#pragma once

#import <AppKit/AppKit.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

// Drawing primitives shared by the photo-based visuals.
namespace draw {

inline NSColor* gray(CGFloat white, CGFloat alpha = 1) {
  return [NSColor colorWithWhite:white alpha:alpha];
}

// Closed Catmull-Rom spline through every point.
inline NSBezierPath* smooth_path(const NSPoint* p, size_t n) {
  NSBezierPath* path = [NSBezierPath bezierPath];
  [path moveToPoint:p[0]];
  for (size_t i = 0; i < n; ++i) {
    const NSPoint p0 = p[(i + n - 1) % n], p1 = p[i], p2 = p[(i + 1) % n],
                  p3 = p[(i + 2) % n];
    [path curveToPoint:p2
         controlPoint1:NSMakePoint(p1.x + (p2.x - p0.x) / 6,
                                   p1.y + (p2.y - p0.y) / 6)
         controlPoint2:NSMakePoint(p2.x - (p3.x - p1.x) / 6,
                                   p2.y - (p3.y - p1.y) / 6)];
  }
  [path closePath];
  return path;
}

template <size_t N>
NSBezierPath* smooth_path(const NSPoint (&p)[N]) {
  return smooth_path(p, N);
}

// Open Catmull-Rom spline (end points repeated).
inline NSBezierPath* smooth_open_path(const NSPoint* p, size_t n) {
  NSBezierPath* path = [NSBezierPath bezierPath];
  [path moveToPoint:p[0]];
  for (size_t i = 0; i + 1 < n; ++i) {
    const NSPoint p0 = p[i == 0 ? 0 : i - 1], p1 = p[i], p2 = p[i + 1],
                  p3 = p[i + 2 < n ? i + 2 : n - 1];
    [path curveToPoint:p2
         controlPoint1:NSMakePoint(p1.x + (p2.x - p0.x) / 6,
                                   p1.y + (p2.y - p0.y) / 6)
         controlPoint2:NSMakePoint(p2.x - (p3.x - p1.x) / 6,
                                   p2.y - (p3.y - p1.y) / 6)];
  }
  return path;
}

inline NSBezierPath* hexagon(NSPoint center, CGFloat radius) {
  NSBezierPath* path = [NSBezierPath bezierPath];
  for (int k = 0; k < 6; ++k) {
    const CGFloat angle = M_PI / 6 + k * M_PI / 3;
    const NSPoint vertex = {center.x + radius * std::cos(angle),
                            center.y + radius * std::sin(angle)};
    k == 0 ? [path moveToPoint:vertex] : [path lineToPoint:vertex];
  }
  [path closePath];
  return path;
}

// Hexagonal tiling inside `clip`, with alpha (and size if `shrink`) fading
// away from `center`; `stretch` elongates the falloff vertically.
inline void draw_hexes(NSBezierPath* clip, NSRect area, CGFloat radius,
                       NSColor* color, NSPoint center, CGFloat falloff,
                       bool outline, bool shrink, CGFloat stretch = 1) {
  [NSGraphicsContext saveGraphicsState];
  [clip addClip];
  const CGFloat dx = radius * 2.05, dy = radius * 1.78;
  int row = 0;
  for (CGFloat y = area.origin.y; y < NSMaxY(area); y += dy, ++row) {
    for (CGFloat x = area.origin.x + (row % 2) * dx / 2; x < NSMaxX(area);
         x += dx) {
      const CGFloat d = std::hypot(x - center.x, (y - center.y) / stretch);
      const CGFloat closeness =
          falloff > 0 ? std::max(0.0, 1 - d / falloff) : 1;
      const CGFloat alpha = shrink ? 0.45 + 0.55 * closeness
                                   : std::max(0.12, closeness);
      const CGFloat size = shrink ? 0.45 + 0.55 * closeness : 1;
      NSBezierPath* hex = hexagon({x, y}, radius * 0.78 * size);
      if (outline) {
        [[color colorWithAlphaComponent:color.alphaComponent * alpha] setStroke];
        hex.lineWidth = 0.8;
        [hex stroke];
      } else {
        [[color colorWithAlphaComponent:color.alphaComponent * alpha] setFill];
        [hex fill];
      }
    }
  }
  [NSGraphicsContext restoreGraphicsState];
}

inline void stroke_line(NSBezierPath* path, CGFloat width, NSColor* color) {
  path.lineWidth = width;
  path.lineCapStyle = NSLineCapStyleRound;
  [color setStroke];
  [path stroke];
}

}  // namespace draw
