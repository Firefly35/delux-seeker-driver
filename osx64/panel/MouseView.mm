#import "MouseView.h"
#import "Localization.h"

namespace {

NSColor* gray(CGFloat white) { return [NSColor colorWithWhite:white alpha:1]; }

}  // namespace

@implementation MouseView {
  NSMutableDictionary<NSString*, NSString*>* _labels;
}

- (instancetype)initWithFrame:(NSRect)frame {
  if ((self = [super initWithFrame:frame])) {
    _labels = [NSMutableDictionary dictionary];
    _artwork = &photo_artwork();
  }
  return self;
}

- (BOOL)isFlipped {
  return YES;
}

- (void)setArtwork:(const Artwork*)artwork {
  _artwork = artwork;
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

  // Selected part, highlighted.
  for (const auto& callout : _artwork->callouts) {
    if (![callout.key isEqualToString:_selectedKey]) continue;
    NSBezierPath* outline =
        [NSBezierPath bezierPathWithRoundedRect:NSInsetRect(callout.part, -3, -3)
                                        xRadius:9
                                        yRadius:9];
    outline.lineWidth = 3;
    [NSColor.controlAccentColor setStroke];
    [outline stroke];
  }
  [NSGraphicsContext restoreGraphicsState];
}

// Leader line: vertical if the anchor is above or below the callout box,
// otherwise from its side edge.
- (void)drawLeader:(const Callout&)callout {
  const bool selected = [callout.key isEqualToString:_selectedKey];
  const NSRect box = callout.box;
  const NSPoint anchor = [self toCanvas:callout.anchor];
  NSPoint start;
  if (anchor.x >= NSMinX(box) && anchor.x <= NSMaxX(box))
    start = {anchor.x, anchor.y > NSMaxY(box) ? NSMaxY(box) : NSMinY(box)};
  else
    start = {anchor.x > NSMaxX(box) ? NSMaxX(box) : NSMinX(box), NSMidY(box)};

  NSBezierPath* leader = [NSBezierPath bezierPath];
  [leader moveToPoint:start];
  [leader lineToPoint:anchor];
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

// After the mouse, to stay visible over its dark body.
- (void)drawAnchor:(const Callout&)callout {
  const bool selected = [callout.key isEqualToString:_selectedKey];
  const NSPoint anchor = [self toCanvas:callout.anchor];
  NSBezierPath* dot = [NSBezierPath
      bezierPathWithOvalInRect:NSMakeRect(anchor.x - 4, anchor.y - 4, 8, 8)];
  [(selected ? NSColor.controlAccentColor : gray(0.75)) setFill];
  [dot fill];
  dot.lineWidth = 1.5;
  [gray(0.1) setStroke];
  [dot stroke];
}

- (void)drawRect:(NSRect)dirty {
  [NSColor.windowBackgroundColor setFill];
  NSRectFill(dirty);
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
  for (const auto& callout : _artwork->callouts) [self drawAnchor:callout];
  [NSGraphicsContext restoreGraphicsState];
}

- (void)mouseDown:(NSEvent*)event {
  NSAffineTransform* inverse = [self canvasTransform];
  [inverse invert];
  const NSPoint point = [inverse
      transformPoint:[self convertPoint:event.locationInWindow fromView:nil]];
  for (const auto& callout : _artwork->callouts) {
    if (!callout.editable) continue;
    const NSRect part = NSOffsetRect(NSInsetRect(callout.part, -4, -4),
                                     _artwork->mouse_offset.x,
                                     _artwork->mouse_offset.y);
    if (NSPointInRect(point, callout.box) || NSPointInRect(point, part)) {
      [self.delegate mouseView:self didSelectControl:callout.key];
      return;
    }
  }
}

@end
