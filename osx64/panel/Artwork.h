#pragma once

#import <AppKit/AppKit.h>

#include <vector>

// A mouse visual: its drawing and the location of each control. The canvas
// is 800×600 (y pointing down); the mouse is drawn in its own coordinate
// space, offset by `mouse_offset` in the canvas.
struct Callout {
  NSString* key;            // middle, button4… or decoration (left, right…)
  NSString* title_key;      // catalog key of the displayed name
  NSPoint anchor;           // mouse space: center of the circular marker
  NSRect part;              // mouse space: clickable area of the part
  NSRect box;               // canvas space: callout box
  bool editable;
  NSString* subtitle_key;   // catalog key, read-only callouts only
  NSString* glyph = nil;    // drawn inside the marker (thumb wheel arrows)
};

struct Artwork {
  NSString* identifier;     // preference key, one per view
  NSString* family;         // views grouped under one menu item
  NSString* menu_title_key; // catalog key of the family's menu item
  NSString* view_title_key; // catalog key of the view's name, nil if alone
  NSPoint mouse_offset;
  std::vector<Callout> callouts;
  void (*draw_mouse)();     // draws in mouse space
  bool leaders_over_mouse;  // leader lines drawn over the mouse
};

constexpr CGFloat kCanvasWidth = 800;
constexpr CGFloat kCanvasHeight = 600;

const Artwork& views_thumb_artwork();   // v3: thumb side, from a photo
const Artwork& views_finger_artwork();  // v3: finger side, from a photo
const Artwork& photo_artwork();         // v2: top view, 3D model
const Artwork& stylized_artwork();      // v1: freehand drawing

// All visuals, in menu order; the first one is the default.
const std::vector<const Artwork*>& all_artworks();
// Visual with the given identifier, or the default if unknown (stale
// preference).
const Artwork& artwork_named(NSString* identifier);
