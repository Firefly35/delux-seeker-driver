#import "Artwork.h"

// v1: first drawing, made without any photo of the mouse. Kept as is.

namespace {

const NSRect kWheel = {{260, 110}, {22, 60}};
const NSRect kDpi = {{263, 192}, {16, 24}};
const NSRect kButton5 = {{162, 242}, {34, 28}};
const NSRect kButton4 = {{146, 292}, {34, 28}};
const NSRect kThumbWheel = {{114, 336}, {20, 50}};
const NSRect kLeftClick = {{190, 120}, {50, 60}};
const NSRect kRightClick = {{300, 120}, {50, 60}};

NSColor* gray(CGFloat white) { return [NSColor colorWithWhite:white alpha:1]; }

NSBezierPath* body_path() {
  NSBezierPath* path = [NSBezierPath bezierPath];
  [path moveToPoint:{250, 70}];
  [path curveToPoint:{380, 260} controlPoint1:{320, 65} controlPoint2:{375, 140}];
  [path curveToPoint:{300, 515} controlPoint1:{385, 380} controlPoint2:{360, 480}];
  [path curveToPoint:{150, 490} controlPoint1:{250, 540} controlPoint2:{180, 530}];
  [path curveToPoint:{105, 350} controlPoint1:{115, 445} controlPoint2:{95, 400}];
  [path curveToPoint:{155, 230} controlPoint1:{115, 300} controlPoint2:{150, 280}];
  [path curveToPoint:{250, 70} controlPoint1:{160, 140} controlPoint2:{180, 75}];
  [path closePath];
  return path;
}

void draw_ridged(NSRect rect, CGFloat radius) {
  [gray(0.08) setFill];
  [[NSBezierPath bezierPathWithRoundedRect:rect xRadius:radius yRadius:radius]
      fill];
  [gray(0.38) setStroke];
  for (CGFloat y = rect.origin.y + 6; y < NSMaxY(rect) - 4; y += 6) {
    NSBezierPath* ridge = [NSBezierPath bezierPath];
    [ridge moveToPoint:{rect.origin.x + 4, y}];
    [ridge lineToPoint:{NSMaxX(rect) - 4, y}];
    ridge.lineWidth = 1;
    [ridge stroke];
  }
}

void draw_key(NSRect rect) {
  NSBezierPath* path = [NSBezierPath bezierPathWithRoundedRect:rect
                                                       xRadius:7
                                                       yRadius:7];
  [gray(0.24) setFill];
  [path fill];
  [gray(0.45) setStroke];
  path.lineWidth = 1;
  [path stroke];
}

void draw_mouse() {
  NSBezierPath* body = body_path();
  NSShadow* shadow = [[NSShadow alloc] init];
  shadow.shadowColor = [NSColor colorWithWhite:0 alpha:0.35];
  shadow.shadowBlurRadius = 18;
  shadow.shadowOffset = NSMakeSize(0, -6);
  [NSGraphicsContext saveGraphicsState];
  [shadow set];
  [gray(0.2) setFill];
  [body fill];
  [NSGraphicsContext restoreGraphicsState];
  NSGradient* sheen = [[NSGradient alloc] initWithStartingColor:gray(0.32)
                                                    endingColor:gray(0.14)];
  [sheen drawInBezierPath:body angle:-60];
  [gray(0.42) setStroke];
  body.lineWidth = 1.5;
  [body stroke];

  // Seams of the main clicks.
  NSBezierPath* seams = [NSBezierPath bezierPath];
  [seams moveToPoint:{157, 228}];
  [seams curveToPoint:{379, 245} controlPoint1:{230, 252} controlPoint2:{320, 254}];
  [seams moveToPoint:{266, 72}];
  [seams lineToPoint:{272, 238}];
  seams.lineWidth = 1.5;
  [gray(0.05) setStroke];
  [seams stroke];

  draw_ridged(kWheel, 10);
  draw_key(kDpi);
  draw_key(kButton5);
  draw_key(kButton4);
  draw_ridged(kThumbWheel, 9);

  // OLED screen (decoration).
  const NSRect oled = {{176, 392}, {72, 40}};
  [gray(0.03) setFill];
  [[NSBezierPath bezierPathWithRoundedRect:oled xRadius:6 yRadius:6] fill];
  NSDictionary* oled_attrs = @{
    NSFontAttributeName : [NSFont monospacedSystemFontOfSize:10
                                                      weight:NSFontWeightMedium],
    NSForegroundColorAttributeName : [NSColor colorWithRed:0.35 green:0.75
                                                      blue:1 alpha:0.8],
  };
  [@"OLED" drawAtPoint:{oled.origin.x + 22, oled.origin.y + 13}
        withAttributes:oled_attrs];
}

}  // namespace

const Artwork& stylized_artwork() {
  static const Artwork artwork = {
      @"stylized",
      @"stylized",
      @"artwork.stylized",
      nil,
      {210, 20},
      {
          {@"left", @"control.left", {215, 150}, kLeftClick,
           {{16, 70}, {240, 54}}, false, @"subtitle.read_only"},
          {@"button5", @"control.button5", {179, 256}, kButton5,
           {{16, 200}, {240, 54}}, true, nil},
          {@"button4", @"control.button4", {163, 306}, kButton4,
           {{16, 280}, {240, 54}}, true, nil},
          {@"wheel_left", @"control.wheel_left", {124, 348},
           kThumbWheel, {{16, 370}, {240, 54}}, true, nil, @"←"},
          {@"wheel_right", @"control.wheel_right", {124, 376},
           kThumbWheel, {{16, 440}, {240, 54}}, true, nil, @"→"},
          {@"middle", @"control.middle", {271, 140}, kWheel,
           {{630, 70}, {160, 54}}, true, nil},
          {@"right", @"control.right", {325, 150}, kRightClick,
           {{630, 170}, {160, 54}}, false, @"subtitle.read_only"},
          {@"dpi", @"control.dpi", {271, 204}, kDpi,
           {{630, 270}, {160, 54}}, false, @"subtitle.mouse_managed"},
      },
      draw_mouse,
      false,
  };
  return artwork;
}
