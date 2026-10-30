#import <AppKit/AppKit.h>

#import "Localization.h"
#import "PanelController.h"

#include "i18n_macos.hpp"

@interface AppDelegate : NSObject <NSApplicationDelegate>
@property(nonatomic, strong) PanelController* controller;
@end

@implementation AppDelegate
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app {
  return YES;
}
@end

namespace {

NSString* argument_after(NSArray<NSString*>* args, NSString* flag) {
  const NSUInteger index = [args indexOfObject:flag];
  if (index == NSNotFound || index + 1 >= args.count) return nil;
  return args[index + 1];
}

void add_menu(NSApplication* app, PanelController* controller) {
  NSMenu* bar = [[NSMenu alloc] init];
  NSMenuItem* app_item = [[NSMenuItem alloc] init];
  [bar addItem:app_item];
  NSMenu* app_menu = [[NSMenu alloc] init];
  [app_menu addItemWithTitle:L(@"menu.quit")
                      action:@selector(terminate:)
               keyEquivalent:@"q"];
  app_item.submenu = app_menu;
  NSMenuItem* edit_item = [[NSMenuItem alloc] init];
  [bar addItem:edit_item];
  NSMenu* edit = [[NSMenu alloc] initWithTitle:L(@"menu.edit")];
  [edit addItemWithTitle:L(@"menu.cut") action:@selector(cut:) keyEquivalent:@"x"];
  [edit addItemWithTitle:L(@"menu.copy") action:@selector(copy:) keyEquivalent:@"c"];
  [edit addItemWithTitle:L(@"menu.paste")
                  action:@selector(paste:)
           keyEquivalent:@"v"];
  [edit addItemWithTitle:L(@"menu.select_all")
                  action:@selector(selectAll:)
           keyEquivalent:@"a"];
  edit_item.submenu = edit;
  NSMenuItem* view_item = [[NSMenuItem alloc] init];
  [bar addItem:view_item];
  NSMenu* view = [[NSMenu alloc] initWithTitle:L(@"menu.view")];
  NSMutableSet<NSString*>* families = [NSMutableSet set];
  for (const Artwork* artwork : all_artworks()) {
    if ([families containsObject:artwork->family]) continue;
    [families addObject:artwork->family];
    NSMenuItem* item = [view addItemWithTitle:L(artwork->menu_title_key)
                                       action:@selector(chooseArtwork:)
                                keyEquivalent:@""];
    item.target = controller;
    item.representedObject = artwork->identifier;
  }
  view_item.submenu = view;
  app.mainMenu = bar;
}

// --snapshot: renders the window into a PNG without showing it (visual check
// without the screen recording permission).
int snapshot(PanelController* controller, NSString* path,
             NSString* appearance) {
  NSWindow* window = controller.window;
  if (appearance)
    window.appearance = [NSAppearance
        appearanceNamed:[appearance isEqualToString:@"dark"]
                            ? NSAppearanceNameDarkAqua
                            : NSAppearanceNameAqua];
  NSView* view = window.contentView;
  [view layoutSubtreeIfNeeded];
  NSBitmapImageRep* rep = [view bitmapImageRepForCachingDisplayInRect:view.bounds];
  [view cacheDisplayInRect:view.bounds toBitmapImageRep:rep];
  NSData* png = [rep representationUsingType:NSBitmapImageFileTypePNG
                                  properties:@{}];
  return [png writeToFile:path atomically:YES] ? 0 : 1;
}

}  // namespace

int main(int argc, const char* argv[]) {
  @autoreleasepool {
    init_i18n_macos();
    NSArray<NSString*>* args = NSProcessInfo.processInfo.arguments;
    NSString* config = argument_after(args, @"--config")
                           ?: [NSHomeDirectory()
                                  stringByAppendingPathComponent:
                                      @".config/seekerd.conf"];

    NSApplication* app = NSApplication.sharedApplication;
    app.activationPolicy = NSApplicationActivationPolicyRegular;
    AppDelegate* delegate = [[AppDelegate alloc] init];
    app.delegate = delegate;
    delegate.controller = [[PanelController alloc] initWithConfigPath:config];

    if (NSString* artwork = argument_after(args, @"--artwork"))
      [delegate.controller showArtwork:artwork];
    if (NSString* select = argument_after(args, @"--select"))
      [delegate.controller selectControl:select];
    if (NSString* hover = argument_after(args, @"--hover"))
      [delegate.controller hoverControl:hover];
    if (NSString* out = argument_after(args, @"--snapshot"))
      return snapshot(delegate.controller, out,
                      argument_after(args, @"--appearance"));

    add_menu(app, delegate.controller);
    [delegate.controller.window center];
    [delegate.controller.window makeKeyAndOrderFront:nil];
    [app activateIgnoringOtherApps:YES];
    [app run];
  }
  return 0;
}
