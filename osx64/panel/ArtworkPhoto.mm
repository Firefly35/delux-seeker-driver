#import "Artwork.h"
#import "ArtworkDrawing.h"

// v2: top view from Loïc's photos and the Tripo 3D model (../assets/). The
// base and body outlines are projected from the mesh (1 unit = 470 px, centered
// on 300,300, front up, thumb side left); the details are placed from its
// shaded rendering, cross-checked against the top photo.

namespace {

using namespace draw;

const NSPoint kPlate[] = {
    {297, 115}, {315, 123}, {325, 131}, {337, 139}, {371, 147}, {386, 155},
    {396, 163}, {405, 171}, {413, 179}, {418, 187}, {423, 195}, {427, 203},
    {431, 211}, {434, 219}, {439, 227}, {440, 235}, {443, 243}, {445, 251},
    {447, 259}, {449, 267}, {450, 275}, {451, 283}, {452, 291}, {453, 299},
    {454, 307}, {454, 323}, {454, 339}, {453, 355}, {451, 371}, {449, 387},
    {446, 403}, {442, 419}, {438, 435}, {432, 451}, {425, 467}, {416, 483},
    {404, 499}, {386, 515}, {365, 527}, {342, 534}, {305, 534}, {282, 527},
    {261, 515}, {249, 499}, {243, 483}, {239, 467}, {237, 451}, {237, 435},
    {239, 419}, {240, 403}, {230, 387}, {222, 371}, {215, 355}, {212, 339},
    {211, 323}, {211, 307}, {213, 299}, {219, 283}, {226, 267}, {230, 251},
    {231, 235}, {233, 219}, {235, 203}, {239, 187}, {243, 171}, {248, 155},
    {255, 139}, {260, 131}, {268, 123}, {282, 115},
};

const NSPoint kBody[] = {
    {297, 115}, {315, 123}, {325, 131}, {337, 139}, {343, 147}, {350, 155},
    {361, 171}, {370, 187}, {377, 203}, {384, 219}, {391, 235}, {396, 251},
    {400, 267}, {402, 283}, {403, 299}, {403, 315}, {401, 331}, {398, 347},
    {392, 363}, {383, 379}, {370, 391}, {344, 403}, {316, 411}, {296, 414},
    {275, 414}, {261, 411}, {247, 403}, {238, 395}, {230, 379}, {224, 363},
    {221, 347}, {221, 331}, {221, 315}, {221, 299}, {224, 283}, {229, 267},
    {230, 251}, {231, 235}, {233, 219}, {235, 203}, {239, 187}, {243, 171},
    {248, 155}, {255, 139}, {260, 131}, {268, 123}, {282, 115},
};

// Glossy ridge (top): from the nose to the disc.
const NSPoint kRidge[] = {
    {290, 117}, {272, 122}, {259, 133}, {250, 150}, {244, 170}, {239, 192},
    {235, 215}, {232, 240}, {231, 262}, {234, 282}, {245, 293}, {263, 297},
    {280, 289}, {289, 268}, {293, 240}, {296, 205}, {297, 170}, {298, 140},
    {296, 122},
};

// Backlit honeycomb area (palm): a narrow flame behind the seam, widening
// towards the back without reaching the flanks (plastic visible on both
// sides, per Loïc's annotations).
const NSPoint kHoneycomb[] = {
    {318, 296}, {330, 300}, {340, 312}, {350, 332}, {358, 352}, {362, 370},
    {360, 386}, {350, 396}, {330, 401}, {305, 402}, {282, 398}, {266, 388},
    {260, 372}, {263, 352}, {272, 333}, {288, 314}, {304, 300},
};

const NSRect kDisc = {{241, 245}, {32, 42}};
// Thumb wheel: small oval wheel on the flank, seen almost edge-on.
const NSRect kThumbWheel = {{221, 229}, {13, 30}};
const NSRect kTrim = {{298, 138}, {11, 98}};
const NSRect kWheel = {{353, 178}, {16, 50}};
const NSRect kButton5 = {{211, 285}, {16, 19}};
const NSRect kButton4 = {{211, 307}, {16, 19}};
const NSRect kLeftClick = {{312, 200}, {44, 80}};
const NSRect kRightClick = {{370, 236}, {24, 50}};

void draw_mouse() {
  // Base, with drop shadow and a subtle honeycomb texture.
  NSBezierPath* plate = smooth_path(kPlate);
  NSShadow* shadow = [[NSShadow alloc] init];
  shadow.shadowColor = gray(0, 0.35);
  shadow.shadowBlurRadius = 16;
  shadow.shadowOffset = NSMakeSize(0, -5);
  [NSGraphicsContext saveGraphicsState];
  [shadow set];
  [gray(0.13) setFill];
  [plate fill];
  [NSGraphicsContext restoreGraphicsState];
  draw_hexes(plate, plate.bounds, 6, gray(0.3, 0.35), {450, 330}, 120, true,
             false);
  stroke_line(plate, 1, gray(0.32));

  // Body: matte finger face, lit from the right.
  NSBezierPath* body = smooth_path(kBody);
  [NSGraphicsContext saveGraphicsState];
  shadow.shadowColor = gray(0, 0.45);
  shadow.shadowBlurRadius = 10;
  shadow.shadowOffset = NSMakeSize(-3, -3);
  [shadow set];
  [gray(0.18) setFill];
  [body fill];
  [NSGraphicsContext restoreGraphicsState];
  NSGradient* matte =
      [[NSGradient alloc] initWithColors:@[ gray(0.13), gray(0.2), gray(0.27) ]];
  [matte drawInBezierPath:body angle:0];
  stroke_line(body, 1.2, gray(0.36));

  // Backlit honeycomb area: cells cut into the plastic.
  NSBezierPath* honeycomb = smooth_path(kHoneycomb);
  draw_hexes(honeycomb, NSInsetRect(honeycomb.bounds, -6, -6), 4.6,
             [NSColor colorWithRed:0.25 green:0.42 blue:1 alpha:0.95],
             {312, 362}, 62, false, true, 1.9);

  // Glossy ridge.
  NSBezierPath* ridge = smooth_path(kRidge);
  [gray(0.07) setFill];
  [ridge fill];
  NSGradient* gloss = [[NSGradient alloc]
      initWithColorsAndLocations:gray(1, 0), 0.0, gray(1, 0.16), 0.35,
                                 gray(1, 0.03), 0.6, gray(1, 0), 1.0, nil];
  [gloss drawInBezierPath:ridge angle:-12];
  stroke_line(ridge, 1, gray(0.02));

  // Seams: left click / right click, and the rear edge of the clicks.
  NSBezierPath* seams = [NSBezierPath bezierPath];
  [seams moveToPoint:{363, 229}];
  [seams lineToPoint:{371, 300}];
  [seams moveToPoint:{268, 293}];
  [seams curveToPoint:{362, 292} controlPoint1:{300, 284} controlPoint2:{342, 283}];
  [seams curveToPoint:{387, 372} controlPoint1:{380, 301} controlPoint2:{386, 330}];
  stroke_line(seams, 1.6, gray(0.03));

  // Plastic frame around the buttons, under the ridge (not a key).
  NSBezierPath* trim = [NSBezierPath bezierPathWithRoundedRect:kTrim
                                                       xRadius:5.5
                                                       yRadius:5.5];
  [gray(0.09) setFill];
  [trim fill];
  stroke_line(trim, 1, gray(0.04));

  // Round disc at the end of the ridge: glossy ring, matte top.
  NSBezierPath* ring = [NSBezierPath bezierPathWithOvalInRect:kDisc];
  [gray(0.03) setFill];
  [ring fill];
  NSBezierPath* plateau =
      [NSBezierPath bezierPathWithOvalInRect:NSInsetRect(kDisc, 4, 5)];
  NSGradient* disc_gradient =
      [[NSGradient alloc] initWithStartingColor:gray(0.27) endingColor:gray(0.13)];
  [disc_gradient drawInBezierPath:plateau angle:-60];
  stroke_line(plateau, 1, gray(0.4, 0.6));

  // Thumb wheel, protruding from the flank: ridged oval wheel.
  NSBezierPath* thumb_slot = [NSBezierPath
      bezierPathWithOvalInRect:NSInsetRect(kThumbWheel, -2, -2)];
  [gray(0.02) setFill];
  [thumb_slot fill];
  NSBezierPath* roller = [NSBezierPath bezierPathWithOvalInRect:kThumbWheel];
  NSGradient* roller_gradient =
      [[NSGradient alloc] initWithStartingColor:gray(0.4) endingColor:gray(0.1)];
  [roller_gradient drawInBezierPath:roller angle:0];
  [NSGraphicsContext saveGraphicsState];
  [roller addClip];
  for (CGFloat y = kThumbWheel.origin.y + 4; y < NSMaxY(kThumbWheel) - 2;
       y += 4) {
    NSBezierPath* tread = [NSBezierPath bezierPath];
    [tread moveToPoint:{kThumbWheel.origin.x, y}];
    [tread lineToPoint:{NSMaxX(kThumbWheel), y}];
    stroke_line(tread, 0.8, gray(0.05, 0.8));
  }
  [NSGraphicsContext restoreGraphicsState];
  stroke_line(roller, 1, gray(0.04));

  // Thumb buttons (protruding from the flank).
  for (const NSRect& rect : {kButton5, kButton4}) {
    NSBezierPath* key = [NSBezierPath bezierPathWithRoundedRect:rect
                                                        xRadius:4
                                                        yRadius:4];
    [gray(0.24) setFill];
    [key fill];
    stroke_line(key, 1, gray(0.05));
  }

  // Scroll wheel, in its slot.
  NSBezierPath* slot =
      [NSBezierPath bezierPathWithRoundedRect:NSInsetRect(kWheel, -2, -2)
                                      xRadius:9
                                      yRadius:9];
  [gray(0.02) setFill];
  [slot fill];
  [gray(0.1) setFill];
  [[NSBezierPath bezierPathWithRoundedRect:kWheel xRadius:8 yRadius:8] fill];
  for (CGFloat y = kWheel.origin.y + 5; y < NSMaxY(kWheel) - 3; y += 5) {
    NSBezierPath* tread = [NSBezierPath bezierPath];
    [tread moveToPoint:{kWheel.origin.x + 3, y}];
    [tread lineToPoint:{NSMaxX(kWheel) - 3, y}];
    stroke_line(tread, 1, gray(0.34));
  }
}

}  // namespace

const Artwork& photo_artwork() {
  static const Artwork artwork = {
      @"photo",
      @"photo",
      @"artwork.photo",
      nil,
      {111, -25},
      {
          {@"wheel_left", @"control.wheel_left", {227, 231},
           kThumbWheel, {{16, 120}, {240, 54}}, true, nil, @"←"},
          {@"wheel_right", @"control.wheel_right", {227, 258},
           kThumbWheel, {{16, 190}, {240, 54}}, true, nil, @"→"},
          {@"dpi", @"control.dpi", {257, 266}, kDisc,
           {{16, 260}, {240, 54}}, false, @"subtitle.mouse_managed"},
          {@"button5", @"control.button5", {217, 291}, kButton5,
           {{16, 340}, {240, 54}}, true, nil},
          {@"button4", @"control.button4", {217, 319}, kButton4,
           {{16, 410}, {240, 54}}, true, nil},
          {@"middle", @"control.middle", {361, 203}, kWheel,
           {{630, 150}, {160, 54}}, true, nil},
          {@"left", @"control.left", {333, 240}, kLeftClick,
           {{630, 230}, {160, 54}}, false, @"subtitle.read_only"},
          {@"right", @"control.right", {382, 262}, kRightClick,
           {{630, 310}, {160, 54}}, false, @"subtitle.read_only"},
      },
      draw_mouse,
      false,
  };
  return artwork;
}
