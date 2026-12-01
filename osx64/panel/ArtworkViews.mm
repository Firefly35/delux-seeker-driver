#import "Artwork.h"
#import "AppKitCanvas.hpp"

#include "MouseViews.hpp"

// v3: the two three-quarter views shared with the Linux panel
// (common/src/MouseViews.cpp), drawn here through AppKit.

namespace {

using loniric::seekerd::AppKitCanvas;
using loniric::seekerd::CalloutData;
using loniric::seekerd::MouseSide;

NSString* ns_or_nil(const char* text) {
  return text ? [NSString stringWithUTF8String:text] : nil;
}

std::vector<Callout> callouts_of(MouseSide side) {
  std::vector<Callout> callouts;
  for (const CalloutData& data : loniric::seekerd::getCallouts(side)) {
    callouts.push_back({ns_or_nil(data.key), ns_or_nil(data.titleKey),
                        NSMakePoint(data.anchor.x, data.anchor.y),
                        NSMakeRect(data.part.x, data.part.y, data.part.width,
                                   data.part.height),
                        NSMakeRect(data.box.x, data.box.y, data.box.width,
                                   data.box.height),
                        data.editable, ns_or_nil(data.subtitleKey),
                        ns_or_nil(data.glyph)});
  }
  return callouts;
}

void draw_thumb_side() {
  AppKitCanvas canvas;
  loniric::seekerd::drawMouseSide(canvas, MouseSide::Thumb);
}

void draw_finger_side() {
  AppKitCanvas canvas;
  loniric::seekerd::drawMouseSide(canvas, MouseSide::Finger);
}

}  // namespace

const Artwork& views_thumb_artwork() {
  static const Artwork artwork = {
      @"views_thumb", @"views", @"artwork.views", @"view.thumb",
      {0, 0}, callouts_of(MouseSide::Thumb), draw_thumb_side, true,
  };
  return artwork;
}

const Artwork& views_finger_artwork() {
  static const Artwork artwork = {
      @"views_finger", @"views", @"artwork.views", @"view.finger",
      {0, 0}, callouts_of(MouseSide::Finger), draw_finger_side, true,
  };
  return artwork;
}
