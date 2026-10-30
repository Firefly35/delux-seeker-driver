#import "Artwork.h"
#import "ArtworkDrawing.h"
#import "ArtworkViewsData.h"

#include <iterator>

// v3: two three-quarter views, thumb side and finger side, redrawn from
// Loïc's photos. Shapes are described in photo pixels, then mapped into the
// canvas; the control mapping comes from his answers: top disc = DPI button,
// small oval on the flank = thumb wheel, rectangular buttons = front
// (forward) and rear (back). The strip along the top, on the finger side, is
// the plastic frame around the buttons, not a key.

namespace {

using namespace draw;
using namespace views_data;

// Photo pixels → canvas: scale, then translate.
struct ViewTransform {
  CGFloat scale;
  NSPoint offset;

  NSPoint at(CGFloat x, CGFloat y) const {
    return {offset.x + x * scale, offset.y + y * scale};
  }
  NSRect rect(CGFloat x0, CGFloat y0, CGFloat x1, CGFloat y1) const {
    const NSPoint a = at(x0, y0), b = at(x1, y1);
    return NSMakeRect(a.x, a.y, b.x - a.x, b.y - a.y);
  }
  NSAffineTransform* affine() const {
    NSAffineTransform* transform = [NSAffineTransform transform];
    [transform translateXBy:offset.x yBy:offset.y];
    [transform scaleBy:scale];
    return transform;
  }
};

const ViewTransform kThumb = {0.43, {-87.5, -25}};
const ViewTransform kFinger = {0.38, {39.3, 21.6}};

template <size_t N>
NSBezierPath* shape(const ViewTransform& t, const NSPoint (&points)[N]) {
  NSBezierPath* path = smooth_path(points);
  [path transformUsingAffineTransform:t.affine()];
  return path;
}

NSBezierPath* oval(const ViewTransform& t, CGFloat cx, CGFloat cy, CGFloat rx,
                   CGFloat ry) {
  return [NSBezierPath
      bezierPathWithOvalInRect:t.rect(cx - rx, cy - ry, cx + rx, cy + ry)];
}

template <size_t N>
NSBezierPath* polyline(const ViewTransform& t, const NSPoint (&points)[N]) {
  NSBezierPath* path = [NSBezierPath bezierPath];
  [path moveToPoint:t.at(points[0].x, points[0].y)];
  for (size_t i = 1; i < N; ++i) [path lineToPoint:t.at(points[i].x, points[i].y)];
  return path;
}

void fill_with_shadow(NSBezierPath* path, NSColor* color, CGFloat blur,
                      NSSize offset, CGFloat alpha) {
  NSShadow* shadow = [[NSShadow alloc] init];
  shadow.shadowColor = gray(0, alpha);
  shadow.shadowBlurRadius = blur;
  shadow.shadowOffset = offset;
  [NSGraphicsContext saveGraphicsState];
  [shadow set];
  [color setFill];
  [path fill];
  [NSGraphicsContext restoreGraphicsState];
}

void draw_gloss(NSBezierPath* path, CGFloat angle) {
  [gray(0.06) setFill];
  [path fill];
  NSGradient* gloss = [[NSGradient alloc]
      initWithColorsAndLocations:gray(1, 0), 0.0, gray(1, 0.14), 0.4,
                                 gray(1, 0.03), 0.65, gray(1, 0), 1.0, nil];
  [gloss drawInBezierPath:path angle:angle];
  stroke_line(path, 1, gray(0.02));
}

void draw_disc(NSBezierPath* ring, NSBezierPath* plateau) {
  [gray(0.03) setFill];
  [ring fill];
  NSGradient* gradient =
      [[NSGradient alloc] initWithStartingColor:gray(0.27) endingColor:gray(0.12)];
  [gradient drawInBezierPath:plateau angle:-70];
  stroke_line(plateau, 1, gray(0.42, 0.6));
}

void draw_key(NSBezierPath* key) {
  NSGradient* gradient =
      [[NSGradient alloc] initWithStartingColor:gray(0.3) endingColor:gray(0.14)];
  [gradient drawInBezierPath:key angle:-90];
  stroke_line(key, 1.4, gray(0.02));
}

NSColor* led_blue(CGFloat alpha) {
  return [NSColor colorWithRed:0.25 green:0.42 blue:1 alpha:alpha];
}

void draw_thumb_side() {
  const ViewTransform& t = kThumb;
  NSBezierPath* outline = shape(t, kThumbOutline);
  fill_with_shadow(outline, gray(0.13), 16, NSMakeSize(0, -5), 0.35);

  // Hand rest: honeycomb texture on its top surface, above the smooth band
  // of its front edge (kThumbRestRim).
  NSBezierPath* rim_line = smooth_open_path(kThumbRestRim, std::size(kThumbRestRim));
  [rim_line transformUsingAffineTransform:t.affine()];
  NSBezierPath* above = [rim_line copy];
  [above lineToPoint:t.at(2100, 1000)];
  [above lineToPoint:t.at(2100, -100)];
  [above lineToPoint:t.at(1250, -100)];
  [above lineToPoint:t.at(1250, 1163)];
  [above closePath];
  [NSGraphicsContext saveGraphicsState];
  [above addClip];
  draw_hexes(outline, outline.bounds, 7, gray(0.3, 0.3), t.at(1650, 1000), 260,
             true, false);
  [NSGraphicsContext restoreGraphicsState];
  NSBezierPath* band = [rim_line copy];
  [band lineToPoint:t.at(2100, 1400)];
  [band lineToPoint:t.at(1250, 1400)];
  [band closePath];
  [NSGraphicsContext saveGraphicsState];
  [outline addClip];
  [gray(0.17) setFill];
  [band fill];
  stroke_line(rim_line, 1, gray(0.3, 0.8));
  [NSGraphicsContext restoreGraphicsState];
  stroke_line(outline, 1, gray(0.32));

  NSBezierPath* body = shape(t, kThumbBody);
  fill_with_shadow(body, gray(0.17), 10, NSMakeSize(2, -3), 0.4);
  NSGradient* matte =
      [[NSGradient alloc] initWithColors:@[ gray(0.27), gray(0.2), gray(0.12) ]];
  [matte drawInBezierPath:body angle:-80];

  // Sole: the lighter strip under the bottom edge of the shell.
  NSBezierPath* sole_line = smooth_open_path(kThumbSole, std::size(kThumbSole));
  [sole_line transformUsingAffineTransform:t.affine()];
  NSBezierPath* sole = [sole_line copy];
  [sole lineToPoint:t.at(1300, 1300)];
  [sole lineToPoint:t.at(300, 1300)];
  [sole closePath];
  [NSGraphicsContext saveGraphicsState];
  [body addClip];
  [gray(0.24) setFill];
  [sole fill];
  [NSGraphicsContext restoreGraphicsState];
  stroke_line(sole_line, 1.2, gray(0.04));

  // Thumb rest: wave-shaped grooves below the thumb wheel.
  for (int k = 0; k < 6; ++k) {
    const CGFloat x = 520 + 42 * k;
    NSBezierPath* groove = [NSBezierPath bezierPath];
    [groove moveToPoint:t.at(x, 690 + 6 * k)];
    [groove curveToPoint:t.at(x - 4, 860 - 4 * k)
           controlPoint1:t.at(x + 34, 740 + 6 * k)
           controlPoint2:t.at(x + 30, 820 - 4 * k)];
    stroke_line(groove, 1.6, gray(0.33, 0.55 - 0.05 * k));
  }
  stroke_line(body, 1.2, gray(0.36));

  NSBezierPath* honeycomb = shape(t, kThumbHoneycomb);
  draw_hexes(honeycomb, NSInsetRect(honeycomb.bounds, -8, -8), 9,
             led_blue(0.95), t.at(1200, 700), 120, false, true, 1.5);

  draw_gloss(shape(t, kThumbRidge), -15);
  NSBezierPath* seam = smooth_open_path(kThumbSeam, std::size(kThumbSeam));
  [seam transformUsingAffineTransform:t.affine()];
  stroke_line(seam, 1.6, gray(0.03));

  draw_disc(oval(t, 808, 288, 112, 48), oval(t, 796, 276, 82, 28));

  // Thumb wheel: a dome in its round socket.
  NSBezierPath* socket = oval(t, 708, 528, 100, 90);
  [gray(0.07) setFill];
  [socket fill];
  stroke_line(socket, 1, gray(0.34));
  NSBezierPath* wheel = oval(t, 714, 532, 88, 80);
  NSGradient* dome =
      [[NSGradient alloc] initWithStartingColor:gray(0.78) endingColor:gray(0.16)];
  [dome drawInBezierPath:wheel relativeCenterPosition:NSMakePoint(0.2, -0.3)];
  stroke_line(wheel, 1, gray(0.04));

  draw_key(shape(t, kThumbButtonFront));
  draw_key(shape(t, kThumbButtonBack));
}

void draw_finger_side() {
  const ViewTransform& t = kFinger;
  NSBezierPath* outline = shape(t, kFingerOutline);
  fill_with_shadow(outline, gray(0.13), 16, NSMakeSize(0, -5), 0.35);

  // Front edge of the base: a smooth band below the kFingerRim line; the top
  // surface, above it, carries the honeycomb texture.
  NSBezierPath* rim_line = smooth_open_path(kFingerRim, std::size(kFingerRim));
  [rim_line transformUsingAffineTransform:t.affine()];
  NSBezierPath* rim = [rim_line copy];
  const NSPoint last = t.at(std::end(kFingerRim)[-1].x, 1600);
  [rim lineToPoint:last];
  [rim lineToPoint:t.at(kFingerRim[0].x - 100, 1600)];
  [rim closePath];
  NSBezierPath* top_surface = [outline copy];
  [NSGraphicsContext saveGraphicsState];
  NSBezierPath* above = [rim_line copy];
  [above lineToPoint:t.at(2000, 1000)];
  [above lineToPoint:t.at(2000, -100)];
  [above lineToPoint:t.at(-100, -100)];
  [above closePath];
  [above addClip];
  draw_hexes(top_surface, outline.bounds, 7, gray(0.3, 0.3), t.at(700, 1150),
             260, true, false);
  [NSGraphicsContext restoreGraphicsState];
  [NSGraphicsContext saveGraphicsState];
  [outline addClip];
  [gray(0.17) setFill];
  [rim fill];
  [NSGraphicsContext restoreGraphicsState];
  stroke_line(rim_line, 1, gray(0.3, 0.8));
  stroke_line(outline, 1, gray(0.32));

  NSBezierPath* body = shape(t, kFingerBody);
  fill_with_shadow(body, gray(0.17), 10, NSMakeSize(-2, -3), 0.4);
  NSGradient* matte =
      [[NSGradient alloc] initWithColors:@[ gray(0.12), gray(0.2), gray(0.26) ]];
  [matte drawInBezierPath:body angle:-15];
  stroke_line(body, 1.2, gray(0.36));

  NSBezierPath* honeycomb = shape(t, kFingerHoneycomb);
  draw_hexes(honeycomb, NSInsetRect(honeycomb.bounds, -8, -8), 7,
             led_blue(0.95), t.at(860, 560), 150, false, true, 1.8);
  stroke_line(polyline(t, kFingerBackSeam), 1.4, gray(0.03));
  stroke_line(polyline(t, kFingerBaseSeam), 2.5, gray(0.05));

  // Glossy plastic frame around the buttons, along the top.
  draw_gloss(shape(t, kFingerTrim), -25);

  // DPI button, seen edge-on at the top.
  draw_disc(oval(t, 1300, 68, 82, 16), oval(t, 1300, 66, 64, 10));

  // Left click / right click seam, interrupted by the wheel.
  NSBezierPath* seam = [NSBezierPath bezierPath];
  [seam moveToPoint:t.at(1185, 522)];
  [seam lineToPoint:t.at(1550, 598)];
  [seam moveToPoint:t.at(1745, 652)];
  [seam lineToPoint:t.at(1815, 666)];
  stroke_line(seam, 1.4, gray(0.03));

  // Scroll wheel in its slot, tilted like the seam.
  const NSPoint center = t.at(1648, 619);
  NSAffineTransform* tilt = [NSAffineTransform transform];
  [tilt translateXBy:center.x yBy:center.y];
  [tilt rotateByDegrees:11.8];
  [tilt translateXBy:-center.x yBy:-center.y];
  [NSGraphicsContext saveGraphicsState];
  [tilt concat];
  const NSRect slot = NSMakeRect(center.x - 205 * t.scale / 2,
                                 center.y - 108 * t.scale / 2, 205 * t.scale,
                                 108 * t.scale);
  [gray(0.02) setFill];
  [[NSBezierPath bezierPathWithRoundedRect:slot xRadius:12 yRadius:12] fill];
  const NSRect tire = NSInsetRect(slot, 5, 5);
  NSBezierPath* wheel = [NSBezierPath bezierPathWithRoundedRect:tire
                                                        xRadius:9
                                                        yRadius:9];
  NSGradient* rubber =
      [[NSGradient alloc] initWithStartingColor:gray(0.3) endingColor:gray(0.08)];
  [rubber drawInBezierPath:wheel angle:-90];
  [wheel addClip];
  for (CGFloat x = tire.origin.x + 4; x < NSMaxX(tire); x += 5) {
    NSBezierPath* tread = [NSBezierPath bezierPath];
    [tread moveToPoint:{x, tire.origin.y}];
    [tread lineToPoint:{x, NSMaxY(tire)}];
    stroke_line(tread, 1, gray(0.04, 0.7));
  }
  [NSGraphicsContext restoreGraphicsState];
}

std::vector<Callout> thumb_callouts() {
  const ViewTransform& t = kThumb;
  return {
      {@"dpi", @"control.dpi", t.at(796, 276), t.rect(696, 240, 920, 336),
       {{20, 44}, {170, 54}}, false, @"subtitle.mouse_managed"},
      {@"wheel_left", @"control.wheel_left_short", t.at(670, 532),
       t.rect(610, 440, 714, 620), {{230, 20}, {180, 54}}, true, nil, @"←"},
      {@"wheel_right", @"control.wheel_right_short", t.at(758, 532),
       t.rect(714, 440, 810, 620), {{580, 20}, {180, 54}}, true, nil, @"→"},
      {@"button5", @"control.button5", t.at(640, 935), t.rect(566, 854, 714, 1014),
       {{90, 526}, {200, 54}}, true, nil},
      {@"button4", @"control.button4", t.at(815, 1000),
       t.rect(720, 912, 907, 1085), {{300, 526}, {200, 54}}, true, nil},
  };
}

std::vector<Callout> finger_callouts() {
  const ViewTransform& t = kFinger;
  return {
      {@"dpi", @"control.dpi", t.at(1300, 66), t.rect(1215, 50, 1385, 86),
       {{20, 50}, {220, 54}}, false, @"subtitle.mouse_managed"},
      {@"left", @"control.left", t.at(1450, 380), t.rect(1180, 120, 1830, 560),
       {{20, 120}, {220, 54}}, false, @"subtitle.read_only"},
      {@"right", @"control.right", t.at(1450, 820), t.rect(1180, 600, 1800, 1050),
       {{20, 190}, {220, 54}}, false, @"subtitle.read_only"},
      {@"middle", @"control.middle", t.at(1648, 619), t.rect(1540, 545, 1755, 695),
       {{600, 10}, {190, 54}}, true, nil},
  };
}

}  // namespace

const Artwork& views_thumb_artwork() {
  static const Artwork artwork = {
      @"views_thumb", @"views", @"artwork.views", @"view.thumb",
      {0, 0}, thumb_callouts(), draw_thumb_side, true,
  };
  return artwork;
}

const Artwork& views_finger_artwork() {
  static const Artwork artwork = {
      @"views_finger", @"views", @"artwork.views", @"view.finger",
      {0, 0}, finger_callouts(), draw_finger_side, true,
  };
  return artwork;
}
