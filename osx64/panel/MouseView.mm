#import "MouseView.h"
#import "Localization.h"

#include <cmath>

namespace {

NSColor* gray(CGFloat white, CGFloat alpha = 1) {
  return [NSColor colorWithWhite:white alpha:alpha];
}

constexpr CGFloat kMarkerRadius = 12;

}  // namespace

@implementation MouseView {
  NSMutableDictionary<NSString*, NSString*>* _labels;
}

- (instancetype)initWithFrame:(NSRect)frame {
  if ((self = [super initWithFrame:frame])) {
    _labels = [NSMutableDictionary dictionary];
    _artwork = &views_thumb_artwork();
    [self addTrackingArea:[[NSTrackingArea alloc]
                              initWithRect:NSZeroRect
                                   options:NSTrackingMouseMoved |
                                           NSTrackingMouseEnteredAndExited |
                                           NSTrackingActiveInKeyWindow |
                                           NSTrackingInVisibleRect
                                     owner:self
                                  userInfo:nil]];
  }
  return self;
}

- (BOOL)isFlipped {
  return YES;
}

- (void)setArtwork:(const Artwork*)artwork {
  _artwork = artwork;
  _hoveredKey = nil;
  self.needsDisplay = YES;
}

- (NSString*)titleForControl:(NSString*)key {
  for (const auto& callout : _artwork->callouts)
    if ([callout.key isEqualToString:key]) return L(callout.title_key);
  for (const Artwork* artwork : all_artworks())
    for (const auto& callout : artwork->callouts)
      if ([callout.key isEqualToString:key]) return L(callout.title_key);
  return key;
}

- (void)setActionLabel:(NSString*)label forControl:(NSString*)key {
  _labels[key] = label;
  self.needsDisplay = YES;
}

- (void)setSelectedKey:(NSString*)key {
  _selectedKey = [key copy];
  self.needsDisplay = YES;
}

- (void)setHoveredKey:(NSString*)key {
  if (key == _hoveredKey || [key isEqualToString:_hoveredKey]) return;
  _hoveredKey = [key copy];
  self.needsDisplay = YES;
}

- (NSPoint)toCanvas:(NSPoint)p {
  return NSMakePoint(p.x + _artwork->mouse_offset.x,
                     p.y + _artwork->mouse_offset.y);
}

// Canvas → view: uniform scaling, centered.
- (NSAffineTransform*)canvasTransform {
  const NSRect bounds = self.bounds;
  const CGFloat scale = MIN(bounds.size.width / kCanvasWidth,
                            bounds.size.height / kCanvasHeight);
  NSAffineTransform* transform = [NSAffineTransform transform];
  [transform translateXBy:(bounds.size.width - kCanvasWidth * scale) / 2
                      yBy:(bounds.size.height - kCanvasHeight * scale) / 2];
  [transform scaleBy:scale];
  return transform;
}

- (void)drawMouse {
  NSAffineTransform* offset = [NSAffineTransform transform];
  [offset translateXBy:_artwork->mouse_offset.x yBy:_artwork->mouse_offset.y];
  [NSGraphicsContext saveGraphicsState];
  [offset concat];
  _artwork->draw_mouse();
  [NSGraphicsContext restoreGraphicsState];
}

// Leader line: vertical if the anchor is above or below the callout box,
// otherwise from its side edge; it stops at the marker's edge.
- (void)drawLeader:(const Callout&)callout {
  const bool selected = [callout.key isEqualToString:_selectedKey];
  const NSRect box = callout.box;
  const NSPoint anchor = [self toCanvas:callout.anchor];
  NSPoint start;
  if (anchor.x >= NSMinX(box) && anchor.x <= NSMaxX(box))
    start = {anchor.x, anchor.y > NSMaxY(box) ? NSMaxY(box) : NSMinY(box)};
  else
    start = {anchor.x > NSMaxX(box) ? NSMaxX(box) : NSMinX(box), NSMidY(box)};

  const CGFloat length = std::hypot(anchor.x - start.x, anchor.y - start.y);
  if (length <= kMarkerRadius) return;
  const CGFloat keep = (length - kMarkerRadius) / length;
  NSBezierPath* leader = [NSBezierPath bezierPath];
  [leader moveToPoint:start];
  [leader lineToPoint:NSMakePoint(start.x + (anchor.x - start.x) * keep,
                                  start.y + (anchor.y - start.y) * keep)];
  if (_artwork->leaders_over_mouse) {
    // Over the mouse: a dark halo keeps it readable.
    leader.lineWidth = selected ? 4 : 3;
    [[NSColor colorWithWhite:0 alpha:0.45] setStroke];
    [leader stroke];
    leader.lineWidth = selected ? 2 : 1.2;
    [(selected ? NSColor.controlAccentColor
               : [NSColor colorWithWhite:0.85 alpha:1]) setStroke];
  } else {
    leader.lineWidth = selected ? 2 : 1;
    [(selected ? NSColor.controlAccentColor : NSColor.tertiaryLabelColor)
        setStroke];
  }
  [leader stroke];
}

- (void)drawBox:(const Callout&)callout {
  const bool selected = [callout.key isEqualToString:_selectedKey];
  const NSRect box = callout.box;
  NSBezierPath* frame = [NSBezierPath bezierPathWithRoundedRect:box
                                                        xRadius:8
                                                        yRadius:8];
  [(selected ? [NSColor.controlAccentColor colorWithAlphaComponent:0.14]
             : NSColor.controlBackgroundColor) setFill];
  [frame fill];
  frame.lineWidth = selected ? 2 : 1;
  [(selected ? NSColor.controlAccentColor : NSColor.separatorColor) setStroke];
  [frame stroke];

  NSDictionary* title_attrs = @{
    NSFontAttributeName : [NSFont boldSystemFontOfSize:12],
    NSForegroundColorAttributeName : callout.editable
                                         ? NSColor.labelColor
                                         : NSColor.tertiaryLabelColor,
  };
  NSString* subtitle = callout.editable
                           ? (_labels[callout.key] ?: @"")
                           : L(callout.subtitle_key);
  NSDictionary* subtitle_attrs = @{
    NSFontAttributeName : [NSFont systemFontOfSize:11],
    NSForegroundColorAttributeName : callout.editable
                                         ? NSColor.secondaryLabelColor
                                         : NSColor.tertiaryLabelColor,
  };
  const NSRect text = NSInsetRect(box, 10, 8);
  [L(callout.title_key) drawInRect:NSMakeRect(text.origin.x, text.origin.y,
                                       text.size.width, 18)
             withAttributes:title_attrs];
  [subtitle drawInRect:NSMakeRect(text.origin.x, text.origin.y + 20,
                                  text.size.width, 16)
        withAttributes:subtitle_attrs];
}

// After the mouse, to stay visible over its dark body. A white ring, filled
// with the accent color when hovered (lighter) or selected; dimmed for the
// controls that cannot be changed.
- (void)drawMarker:(const Callout&)callout {
  const bool selected = [callout.key isEqualToString:_selectedKey];
  const bool hovered = callout.editable && [callout.key isEqualToString:_hoveredKey];
  const NSPoint anchor = [self toCanvas:callout.anchor];
  NSBezierPath* circle = [NSBezierPath
      bezierPathWithOvalInRect:NSMakeRect(anchor.x - kMarkerRadius,
                                          anchor.y - kMarkerRadius,
                                          2 * kMarkerRadius, 2 * kMarkerRadius)];
  NSColor* accent = NSColor.controlAccentColor;
  [(selected  ? accent
    : hovered ? [accent colorWithAlphaComponent:0.6]
              : gray(0, 0.3)) setFill];
  [circle fill];
  circle.lineWidth = selected ? 2.5 : 2;
  [(callout.editable ? gray(1, 0.95) : gray(1, 0.45)) setStroke];
  [circle stroke];
  if (!callout.glyph) return;
  NSDictionary* attrs = @{
    NSFontAttributeName : [NSFont boldSystemFontOfSize:12],
    NSForegroundColorAttributeName : gray(1),
  };
  const NSSize size = [callout.glyph sizeWithAttributes:attrs];
  [callout.glyph drawAtPoint:NSMakePoint(anchor.x - size.width / 2,
                                         anchor.y - size.height / 2)
              withAttributes:attrs];
}

// Light theme: a studio backdrop, lighter behind the mouse and darker toward
// the edges, so that the black mouse stands out. Dark theme: plain window
// background.
- (void)drawBackdrop:(NSRect)dirty {
  NSString* match = [self.effectiveAppearance bestMatchFromAppearancesWithNames:@[
    NSAppearanceNameAqua, NSAppearanceNameDarkAqua
  ]];
  if ([match isEqualToString:NSAppearanceNameDarkAqua]) {
    [NSColor.windowBackgroundColor setFill];
    NSRectFill(dirty);
    return;
  }
  const NSRect bounds = self.bounds;
  const NSPoint center = {NSMidX(bounds), NSMidY(bounds) + 10};
  NSGradient* studio = [[NSGradient alloc] initWithStartingColor:gray(0.99)
                                                     endingColor:gray(0.86)];
  [studio drawFromCenter:center
                  radius:0
                toCenter:center
                  radius:std::hypot(bounds.size.width, bounds.size.height) / 2
                 options:NSGradientDrawsAfterEndingLocation];
}

- (void)viewDidChangeEffectiveAppearance {
  [super viewDidChangeEffectiveAppearance];
  self.needsDisplay = YES;
}

- (void)drawRect:(NSRect)dirty {
  [self drawBackdrop:dirty];
  [NSGraphicsContext saveGraphicsState];
  [[self canvasTransform] concat];
  const bool over = _artwork->leaders_over_mouse;
  for (const auto& callout : _artwork->callouts) {
    if (!over) [self drawLeader:callout];
    [self drawBox:callout];
  }
  [self drawMouse];
  if (over)
    for (const auto& callout : _artwork->callouts) [self drawLeader:callout];
  for (const auto& callout : _artwork->callouts) [self drawMarker:callout];
  [NSGraphicsContext restoreGraphicsState];
}

// Editable control under `event`: its marker first (markers of close
// controls may overlap their parts), then its box or its part.
- (NSString*)controlAt:(NSEvent*)event {
  NSAffineTransform* inverse = [self canvasTransform];
  [inverse invert];
  const NSPoint point = [inverse
      transformPoint:[self convertPoint:event.locationInWindow fromView:nil]];
  for (const auto& callout : _artwork->callouts) {
    const NSPoint anchor = [self toCanvas:callout.anchor];
    if (callout.editable &&
        std::hypot(point.x - anchor.x, point.y - anchor.y) <= kMarkerRadius + 3)
      return callout.key;
  }
  for (const auto& callout : _artwork->callouts) {
    if (!callout.editable) continue;
    const NSRect part = NSOffsetRect(NSInsetRect(callout.part, -4, -4),
                                     _artwork->mouse_offset.x,
                                     _artwork->mouse_offset.y);
    if (NSPointInRect(point, callout.box) || NSPointInRect(point, part))
      return callout.key;
  }
  return nil;
}

- (void)mouseMoved:(NSEvent*)event {
  self.hoveredKey = [self controlAt:event];
  [(_hoveredKey ? NSCursor.pointingHandCursor : NSCursor.arrowCursor) set];
}

- (void)mouseExited:(NSEvent*)event {
  self.hoveredKey = nil;
  [NSCursor.arrowCursor set];
}

- (void)mouseDown:(NSEvent*)event {
  if (NSString* key = [self controlAt:event])
    [self.delegate mouseView:self didSelectControl:key];
}

@end
