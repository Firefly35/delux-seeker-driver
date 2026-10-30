#import <AppKit/AppKit.h>

#import "MouseView.h"

@interface PanelController : NSObject <MouseViewDelegate, NSMenuItemValidation>
@property(nonatomic, readonly) NSWindow* window;
- (instancetype)initWithConfigPath:(NSString*)path;
- (void)selectControl:(NSString*)key;
// Shows `key` as hovered (--snapshot renders, no pointer there).
- (void)hoverControl:(NSString*)key;
// Artwork identifier (see all_artworks()). useArtwork: stores it in the
// preferences, showArtwork: does not (--snapshot renders).
- (void)useArtwork:(NSString*)identifier;
- (void)showArtwork:(NSString*)identifier;
// Action of the Présentation menu items (representedObject = identifier).
- (void)chooseArtwork:(NSMenuItem*)sender;
@end
