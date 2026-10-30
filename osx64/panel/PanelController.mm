#import "PanelController.h"

#include <libproc.h>
#include <notify.h>

#include <memory>
#include <string>

#import "Localization.h"

#include "config_store.hpp"
#include "keymap.hpp"
#include "localized.hpp"
#include "presets.hpp"
#include "reload_notification.hpp"

namespace {

NSArray<NSString*>* editable_controls() {
  return @[ @"middle", @"button4", @"button5", @"wheel_left", @"wheel_right" ];
}

NSString* default_title(NSString* key) {
  if ([key isEqualToString:@"middle"]) return L(@"panel.default.middle");
  if ([key isEqualToString:@"button4"]) return L(@"panel.default.button4");
  if ([key isEqualToString:@"button5"]) return L(@"panel.default.button5");
  return L(@"panel.default.wheel");
}

NSString* hint(NSString* key) {
  if ([key hasPrefix:@"wheel"]) return L(@"panel.hint.wheel");
  return L(@"panel.hint.button");
}

NSString* ns(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()]; }

// seekerd's PID if it is running, 0 otherwise.
pid_t seekerd_pid() {
  const int capacity = proc_listallpids(nullptr, 0) + 64;
  std::unique_ptr<pid_t[]> pids(new pid_t[capacity]);
  const int count = proc_listallpids(pids.get(), capacity * sizeof(pid_t));
  for (int i = 0; i < count; ++i) {
    char name[2 * MAXCOMLEN + 1] = {};
    if (proc_name(pids[i], name, sizeof(name)) > 0 &&
        std::string(name) == "seekerd")
      return pids[i];
  }
  return 0;
}

NSString* const kArtworkDefaultsKey = @"artwork";

std::vector<const Artwork*> family_of(const Artwork& artwork) {
  std::vector<const Artwork*> views;
  for (const Artwork* candidate : all_artworks())
    if ([candidate->family isEqualToString:artwork.family])
      views.push_back(candidate);
  return views;
}

constexpr NSInteger kDefaultTag = -1;
constexpr NSInteger kCustomTag = -2;

}  // namespace

@interface FlippedView : NSView
@end
@implementation FlippedView
- (BOOL)isFlipped {
  return YES;
}
@end

@implementation PanelController {
  std::unique_ptr<ConfigStore> _store;
  MouseView* _mouseView;
  NSTextField* _titleLabel;
  NSTextField* _currentLabel;
  NSTextField* _hintLabel;
  NSTextField* _errorLabel;
  NSTextField* _statusLabel;
  NSTextField* _customField;
  NSMutableArray<NSButton*>* _radios;
  NSString* _selectedKey;
  NSTimer* _statusTimer;
  NSSegmentedControl* _viewSwitch;
}

- (instancetype)initWithConfigPath:(NSString*)path {
  if (!(self = [super init])) return nil;
  _store = std::make_unique<ConfigStore>(
      path.UTF8String, keymap::resolve_code,
      [] { notify_post(kReloadNotification); });
  _radios = [NSMutableArray array];
  [self buildWindow];
  _mouseView.artwork = &artwork_named(
      [NSUserDefaults.standardUserDefaults stringForKey:kArtworkDefaultsKey]);
  [self reloadFromDisk];
  [self selectControl:@"button4"];
  [self refreshViewSwitch];
  [self refreshStatus];
  _statusTimer = [NSTimer scheduledTimerWithTimeInterval:2
                                                  target:self
                                                selector:@selector(refreshStatus)
                                                userInfo:nil
                                                 repeats:YES];
  return self;
}

#pragma mark - Construction

- (NSTextField*)label:(NSString*)text size:(CGFloat)size bold:(BOOL)bold {
  NSTextField* label = [NSTextField wrappingLabelWithString:text];
  label.font = bold ? [NSFont boldSystemFontOfSize:size]
                    : [NSFont systemFontOfSize:size];
  label.preferredMaxLayoutWidth = 290;
  return label;
}

- (NSButton*)radio:(NSString*)title tag:(NSInteger)tag {
  NSButton* radio = [NSButton radioButtonWithTitle:title
                                            target:self
                                            action:@selector(radioChosen:)];
  radio.tag = tag;
  [_radios addObject:radio];
  return radio;
}

- (void)buildWindow {
  const NSRect frame = NSMakeRect(0, 0, 1180, 640);
  _window = [[NSWindow alloc]
      initWithContentRect:frame
                styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                          NSWindowStyleMaskMiniaturizable |
                          NSWindowStyleMaskResizable
                  backing:NSBackingStoreBuffered
                    defer:NO];
  _window.title = L(@"panel.window_title");
  _window.contentMinSize = NSMakeSize(960, 560);
  NSView* content = _window.contentView;

  _mouseView = [[MouseView alloc] initWithFrame:NSMakeRect(0, 32, 840, 608)];
  _mouseView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
  _mouseView.delegate = self;
  [content addSubview:_mouseView];

  _viewSwitch = [NSSegmentedControl
      segmentedControlWithLabels:@[ @"", @"" ]
                    trackingMode:NSSegmentSwitchTrackingSelectOne
                          target:self
                          action:@selector(viewSwitched:)];
  _viewSwitch.frame = NSMakeRect(14, 12, 220, 24);
  [_mouseView addSubview:_viewSwitch];

  NSBox* separator = [[NSBox alloc] initWithFrame:NSMakeRect(840, 32, 1, 608)];
  separator.boxType = NSBoxSeparator;
  separator.autoresizingMask = NSViewMinXMargin | NSViewHeightSizable;
  [content addSubview:separator];

  NSScrollView* scroll =
      [[NSScrollView alloc] initWithFrame:NSMakeRect(841, 32, 339, 608)];
  scroll.autoresizingMask = NSViewMinXMargin | NSViewHeightSizable;
  scroll.hasVerticalScroller = YES;
  scroll.drawsBackground = NO;
  FlippedView* document = [[FlippedView alloc] init];
  document.translatesAutoresizingMaskIntoConstraints = NO;
  scroll.documentView = document;
  [NSLayoutConstraint activateConstraints:@[
    [document.leadingAnchor constraintEqualToAnchor:scroll.contentView.leadingAnchor],
    [document.trailingAnchor constraintEqualToAnchor:scroll.contentView.trailingAnchor],
    [document.topAnchor constraintEqualToAnchor:scroll.contentView.topAnchor],
  ]];
  [content addSubview:scroll];

  NSStackView* stack = [[NSStackView alloc] init];
  stack.orientation = NSUserInterfaceLayoutOrientationVertical;
  stack.alignment = NSLayoutAttributeLeading;
  stack.spacing = 6;
  stack.translatesAutoresizingMaskIntoConstraints = NO;
  [document addSubview:stack];
  [NSLayoutConstraint activateConstraints:@[
    [stack.leadingAnchor constraintEqualToAnchor:document.leadingAnchor constant:20],
    [stack.trailingAnchor constraintEqualToAnchor:document.trailingAnchor constant:-20],
    [stack.topAnchor constraintEqualToAnchor:document.topAnchor constant:18],
    [stack.bottomAnchor constraintEqualToAnchor:document.bottomAnchor constant:-18],
  ]];

  _titleLabel = [self label:@"" size:17 bold:YES];
  _currentLabel = [self label:@"" size:12 bold:NO];
  _currentLabel.textColor = NSColor.secondaryLabelColor;
  _hintLabel = [self label:@"" size:11 bold:NO];
  _hintLabel.textColor = NSColor.tertiaryLabelColor;
  _errorLabel = [self label:@"" size:11 bold:NO];
  _errorLabel.textColor = NSColor.systemRedColor;
  _errorLabel.hidden = YES;
  [stack addArrangedSubview:_titleLabel];
  [stack addArrangedSubview:_currentLabel];
  [stack addArrangedSubview:_hintLabel];
  [stack addArrangedSubview:_errorLabel];
  [stack setCustomSpacing:14 afterView:_errorLabel];
  [stack setCustomSpacing:14 afterView:_hintLabel];

  [stack addArrangedSubview:[self radio:@"" tag:kDefaultTag]];

  std::string group;
  const auto& presets = action_presets();
  for (size_t i = 0; i < presets.size(); ++i) {
    if (presets[i].group_key != group) {
      group = presets[i].group_key;
      NSTextField* header = [self label:L(ns(group)) size:11 bold:YES];
      header.textColor = NSColor.secondaryLabelColor;
      NSView* previous = stack.arrangedSubviews.lastObject;
      [stack setCustomSpacing:14 afterView:previous];
      [stack addArrangedSubview:header];
    }
    [stack addArrangedSubview:[self radio:L(ns(presets[i].label_key))
                                      tag:static_cast<NSInteger>(i)]];
  }

  NSButton* custom = [self radio:L(@"panel.custom") tag:kCustomTag];
  [stack setCustomSpacing:14 afterView:stack.arrangedSubviews.lastObject];
  [stack addArrangedSubview:custom];
  _customField = [NSTextField textFieldWithString:@""];
  _customField.placeholderString = @"key cmd+shift+k   ·   media mute";
  _customField.target = self;
  _customField.action = @selector(applyCustom:);
  NSButton* apply = [NSButton buttonWithTitle:L(@"panel.apply")
                                       target:self
                                       action:@selector(applyCustom:)];
  NSStackView* custom_row =
      [NSStackView stackViewWithViews:@[ _customField, apply ]];
  [_customField.widthAnchor constraintEqualToConstant:190].active = YES;
  [stack addArrangedSubview:custom_row];
  NSTextField* syntax = [self
      label:L(@"panel.syntax")
       size:10
       bold:NO];
  syntax.textColor = NSColor.tertiaryLabelColor;
  [stack addArrangedSubview:syntax];

  NSBox* status_separator =
      [[NSBox alloc] initWithFrame:NSMakeRect(0, 31, 1180, 1)];
  status_separator.boxType = NSBoxSeparator;
  status_separator.autoresizingMask = NSViewWidthSizable;
  [content addSubview:status_separator];
  _statusLabel = [NSTextField labelWithString:@""];
  _statusLabel.frame = NSMakeRect(14, 7, 1150, 17);
  _statusLabel.autoresizingMask = NSViewWidthSizable;
  _statusLabel.font = [NSFont systemFontOfSize:11];
  _statusLabel.textColor = NSColor.secondaryLabelColor;
  _statusLabel.lineBreakMode = NSLineBreakByTruncatingMiddle;
  [content addSubview:_statusLabel];
}

#pragma mark - Modèle

- (void)reloadFromDisk {
  if (auto error = _store->load())
    [self showError:L(@"panel.config_invalid", @[ ns(localized(*error)) ])];
  else
    [self showError:nil];
  for (NSString* key in editable_controls())
    [_mouseView setActionLabel:[self actionLabelFor:key] forControl:key];
}

- (NSString*)actionLabelFor:(NSString*)key {
  const auto spec = _store->spec_for(key.UTF8String);
  if (!spec) return L(@"panel.action.default");
  if (const Preset* preset = find_preset(*spec)) return L(ns(preset->label_key));
  return L(@"panel.action.custom", @[ ns(*spec) ]);
}

- (void)selectControl:(NSString*)key {
  _selectedKey = [key copy];
  _mouseView.selectedKey = key;
  _titleLabel.stringValue = [_mouseView titleForControl:key];
  _hintLabel.stringValue = hint(key);
  [self syncRadios];
}

- (void)syncRadios {
  const auto spec = _store->spec_for(_selectedKey.UTF8String);
  _currentLabel.stringValue =
      L(@"panel.current_action", @[ [self actionLabelFor:_selectedKey] ]);
  NSInteger active = kDefaultTag;
  if (spec) {
    active = kCustomTag;
    const auto& presets = action_presets();
    for (size_t i = 0; i < presets.size(); ++i)
      if (presets[i].spec == *spec) active = static_cast<NSInteger>(i);
  }
  for (NSButton* radio in _radios) {
    if (radio.tag == kDefaultTag) radio.title = default_title(_selectedKey);
    radio.state = radio.tag == active ? NSControlStateValueOn
                                      : NSControlStateValueOff;
  }
  _customField.stringValue = (active == kCustomTag) ? ns(*spec) : @"";
}

- (void)apply:(const ConfigChange&)change {
  if (auto error = _store->apply(change)) {
    [self showError:ns(localized(*error))];
  } else {
    [self showError:nil];
    [_mouseView setActionLabel:[self actionLabelFor:_selectedKey]
                    forControl:_selectedKey];
  }
  [self syncRadios];  // reflects the state actually saved
  [self refreshStatus];
}

- (void)showError:(NSString*)message {
  _errorLabel.stringValue = message ?: @"";
  _errorLabel.hidden = message == nil;
}

- (void)hoverControl:(NSString*)key {
  _mouseView.hoveredKey = key;
}

#pragma mark - Visuel

- (void)showArtwork:(NSString*)identifier {
  _mouseView.artwork = &artwork_named(identifier);
  [self refreshViewSwitch];
  [self selectControl:_selectedKey];
}

// View selector, shown when the visual's family has several views. If the
// selected control is not editable in the displayed view, the selection
// moves to the first editable control of that view.
- (void)refreshViewSwitch {
  const auto views = family_of(*_mouseView.artwork);
  _viewSwitch.hidden = views.size() < 2;
  _viewSwitch.segmentCount = static_cast<NSInteger>(views.size());
  for (size_t i = 0; i < views.size(); ++i) {
    [_viewSwitch setLabel:views[i]->view_title_key ? L(views[i]->view_title_key)
                                                  : @""
               forSegment:static_cast<NSInteger>(i)];
    [_viewSwitch setWidth:0 forSegment:static_cast<NSInteger>(i)];
    if (views[i] == _mouseView.artwork)
      _viewSwitch.selectedSegment = static_cast<NSInteger>(i);
  }
  [_viewSwitch sizeToFit];

  bool visible = false;
  NSString* first = nil;
  for (const auto& callout : _mouseView.artwork->callouts) {
    if (!callout.editable) continue;
    if (!first) first = callout.key;
    if ([callout.key isEqualToString:_selectedKey]) visible = true;
  }
  if (!visible && first) [self selectControl:first];
}

- (void)viewSwitched:(NSSegmentedControl*)sender {
  const auto views = family_of(*_mouseView.artwork);
  const auto index = static_cast<size_t>(sender.selectedSegment);
  if (index < views.size()) [self useArtwork:views[index]->identifier];
}

- (void)useArtwork:(NSString*)identifier {
  [self showArtwork:identifier];
  [NSUserDefaults.standardUserDefaults setObject:_mouseView.artwork->identifier
                                          forKey:kArtworkDefaultsKey];
}

// Menu item = family; stay on the current view if it is the same family.
- (void)chooseArtwork:(NSMenuItem*)sender {
  const Artwork& chosen = artwork_named(sender.representedObject);
  if ([chosen.family isEqualToString:_mouseView.artwork->family]) return;
  [self useArtwork:chosen.identifier];
}

- (BOOL)validateMenuItem:(NSMenuItem*)item {
  if (item.action == @selector(chooseArtwork:))
    item.state = [artwork_named(item.representedObject).family
                     isEqualToString:_mouseView.artwork->family]
                     ? NSControlStateValueOn
                     : NSControlStateValueOff;
  return YES;
}

#pragma mark - Actions

- (void)mouseView:(MouseView*)view didSelectControl:(NSString*)key {
  [self selectControl:key];
}

- (void)radioChosen:(NSButton*)sender {
  const std::string key = _selectedKey.UTF8String;
  if (sender.tag == kCustomTag) {
    [_window makeFirstResponder:_customField];
    return;
  }
  if (sender.tag == kDefaultTag) {
    [self apply:{key, std::nullopt}];
    return;
  }
  [self apply:{key, action_presets()[static_cast<size_t>(sender.tag)].spec}];
}

- (void)applyCustom:(id)sender {
  NSString* text = [_customField.stringValue
      stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
  if (text.length == 0) {
    [self showError:L(@"panel.enter_action")];
    return;
  }
  [self apply:{_selectedKey.UTF8String, std::string(text.UTF8String)}];
}

- (void)refreshStatus {
  const pid_t pid = seekerd_pid();
  NSString* daemon =
      pid ? L(@"panel.status.running", @[ @(pid).stringValue ])
          : L(@"panel.status.stopped");
  _statusLabel.stringValue =
      [NSString stringWithFormat:@"%@      %@", daemon, ns(_store->path())];
}

@end
