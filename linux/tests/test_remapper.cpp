// Remapper tests: exact event sequences, not just "an event was emitted".
// The failure modes that matter cannot be seen in the field without a debug
// session: a swallowed release that leaves a button stuck down, modifiers
// released before the key, a thumb wheel that still scrolls while it also
// fires its action, or movement events lost on the way to the pointer.

#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

#include "codes.hpp"
#include "keymap_linux.hpp"
#include "remapper.hpp"

namespace {

int failures = 0;

#define CHECK(cond)                                                     \
  do {                                                                  \
    if (!(cond)) {                                                      \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
      ++failures;                                                       \
    }                                                                   \
  } while (0)

using codes::kEvKey;
using codes::kEvRel;
using codes::kEvSyn;
using Dev = Output::Device;

Config parse(const std::string& text) {
  std::istringstream input(text);
  return parse_config(input, [](const std::string& name) {
    return keymap::resolve(name, "us");
  });
}

Output kb(uint16_t code, int32_t value) { return {Dev::kKeyboard, {kEvKey, code, value}}; }
Output kb_sync() { return {Dev::kKeyboard, {kEvSyn, codes::kSynReport, 0}}; }
Output ptr(uint16_t type, uint16_t code, int32_t value) { return {Dev::kPointer, {type, code, value}}; }

constexpr uint16_t kBtnMiddle = codes::kBtnMouse + 2, kBtnSide = codes::kBtnMouse + 3,
                   kBtnExtra = codes::kBtnMouse + 4;

void test_key_action_sequence() {
  Remapper remapper(parse("button4 = key ctrl+shift+t\n"));
  const auto out = remapper.process({kEvKey, kBtnSide, 1});
  const uint16_t t = 20;  // KEY_T
  const std::vector<Output> expected = {
      kb(codes::kKeyLeftCtrl, 1), kb(codes::kKeyLeftShift, 1), kb_sync(),
      kb(t, 1), kb_sync(), kb(t, 0), kb_sync(),
      kb(codes::kKeyLeftShift, 0), kb(codes::kKeyLeftCtrl, 0), kb_sync()};
  CHECK(out == expected);
  // Release and autorepeat of the mapped button: swallowed, nothing emitted
  // (the action already ran entirely on press, nothing is left held down).
  CHECK(remapper.process({kEvKey, kBtnSide, 0}).empty());
  CHECK(remapper.process({kEvKey, kBtnSide, 2}).empty());
}

void test_key_without_modifier_and_media() {
  Remapper remapper(parse("middle = key space\nbutton5 = media play_pause\n"));
  CHECK(remapper.process({kEvKey, kBtnMiddle, 1}) ==
        (std::vector<Output>{kb(codes::kKeySpace, 1), kb_sync(),
                             kb(codes::kKeySpace, 0), kb_sync()}));
  CHECK(remapper.process({kEvKey, kBtnExtra, 1}) ==
        (std::vector<Output>{kb(codes::kKeyPlayPause, 1), kb_sync(),
                             kb(codes::kKeyPlayPause, 0), kb_sync()}));
}

void test_cmd_is_super_and_fn_ignored() {
  Remapper remapper(parse("button4 = key cmd+fn+left\n"));
  CHECK(remapper.process({kEvKey, kBtnSide, 1}) ==
        (std::vector<Output>{kb(codes::kKeyLeftMeta, 1), kb_sync(),
                             kb(codes::kKeyLeft, 1), kb_sync(),
                             kb(codes::kKeyLeft, 0), kb_sync(),
                             kb(codes::kKeyLeftMeta, 0), kb_sync()}));
}

void test_passthrough() {
  Remapper remapper(parse("button4 = key ctrl+c\n"));
  // Movement, vertical wheel, left/right clicks, unmapped buttons, sync.
  for (const InputEvent event :
       {InputEvent{kEvRel, codes::kRelX, 5}, InputEvent{kEvRel, codes::kRelY, -3},
        InputEvent{kEvRel, codes::kRelWheel, 1},
        InputEvent{kEvRel, codes::kRelWheelHiRes, 120},
        InputEvent{kEvKey, codes::kBtnLeft, 1}, InputEvent{kEvKey, codes::kBtnLeft, 0},
        InputEvent{kEvKey, kBtnExtra, 1}, InputEvent{kEvSyn, codes::kSynReport, 0}})
    CHECK(remapper.process(event) == std::vector<Output>{ptr(event.type, event.code, event.value)});
  // Scan codes are dropped.
  CHECK(remapper.process({codes::kEvMsc, 4, 0x90004}).empty());
}

void test_thumb_wheel() {
  Remapper remapper(parse("wheel_left = key ctrl+z\nwheel_threshold = 2\n"));
  const uint16_t z = 44;  // KEY_Z on "us"
  const std::vector<Output> undo = {kb(codes::kKeyLeftCtrl, 1), kb_sync(),
                                    kb(z, 1), kb_sync(), kb(z, 0), kb_sync(),
                                    kb(codes::kKeyLeftCtrl, 0), kb_sync()};
  // Mapped direction (left = negative): swallowed, action every 2 notches,
  // its high-resolution companions swallowed too.
  CHECK(remapper.process({kEvRel, codes::kRelHWheel, -1}).empty());
  CHECK(remapper.process({kEvRel, codes::kRelHWheelHiRes, -120}).empty());
  CHECK(remapper.process({kEvRel, codes::kRelHWheel, -1}) == undo);
  CHECK(remapper.process({kEvRel, codes::kRelHWheel, -1}).empty());
  // Unmapped direction (right): ordinary horizontal scrolling, and the
  // direction change restarts the count.
  CHECK(remapper.process({kEvRel, codes::kRelHWheel, 1}) ==
        std::vector<Output>{ptr(kEvRel, codes::kRelHWheel, 1)});
  CHECK(remapper.process({kEvRel, codes::kRelHWheelHiRes, 120}) ==
        std::vector<Output>{ptr(kEvRel, codes::kRelHWheelHiRes, 120)});
  CHECK(remapper.process({kEvRel, codes::kRelHWheel, -1}).empty());
  CHECK(remapper.process({kEvRel, codes::kRelHWheel, -1}) == undo);
}

void test_system_action_unsupported() {
  Remapper remapper(parse("button4 = system mission_control\n"));
  std::vector<std::string> reported;
  remapper.on_unsupported = [&reported](const Action& action) {
    reported.push_back(action.description);
  };
  CHECK(remapper.process({kEvKey, kBtnSide, 1}).empty());
  CHECK(reported == std::vector<std::string>{"system mission_control"});
}

void test_reload() {
  Remapper remapper(parse("button4 = key ctrl+c\n"));
  remapper.set_config(parse("button5 = media mute\n"));
  // button4 is no longer mapped: forwarded; button5 now is.
  CHECK(remapper.process({kEvKey, kBtnSide, 1}) ==
        std::vector<Output>{ptr(kEvKey, kBtnSide, 1)});
  CHECK(remapper.process({kEvKey, kBtnExtra, 1}).size() == 4);
}

}  // namespace

int main() {
  test_key_action_sequence();
  test_key_without_modifier_and_media();
  test_cmd_is_super_and_fn_ignored();
  test_passthrough();
  test_thumb_wheel();
  test_system_action_unsupported();
  test_reload();
  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("test_remapper: OK\n");
  return 0;
}
