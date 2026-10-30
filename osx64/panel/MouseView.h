#import <AppKit/AppKit.h>

#import "Artwork.h"

@class MouseView;

@protocol MouseViewDelegate
- (void)mouseView:(MouseView*)view didSelectControl:(NSString*)key;
@end

// Shows a mouse visual, with one callout per control linked to a circular
// marker on the mouse, like Logi Options: the marker fills with the accent
// color when its control is hovered or selected.
@interface MouseView : NSView
@property(nonatomic, weak) id<MouseViewDelegate> delegate;
@property(nonatomic, copy) NSString* selectedKey;
// Control under the pointer; settable for snapshots.
@property(nonatomic, copy) NSString* hoveredKey;
@property(nonatomic) const Artwork* artwork;
// Label of the current action, per control key (middle, button4…).
- (void)setActionLabel:(NSString*)label forControl:(NSString*)key;
// Display name of the control in the current visual.
- (NSString*)titleForControl:(NSString*)key;
@end
