#include "remapper.hpp"

#include <cstdlib>

#include "codes.hpp"

namespace {

uint16_t media_code(MediaKey key) {
  switch (key) {
    case MediaKey::kPlayPause: return codes::kKeyPlayPause;
    case MediaKey::kNext: return codes::kKeyNextSong;
    case MediaKey::kPrevious: return codes::kKeyPreviousSong;
    case MediaKey::kVolumeUp: return codes::kKeyVolumeUp;
    case MediaKey::kVolumeDown: return codes::kKeyVolumeDown;
    case MediaKey::kMute: return codes::kKeyMute;
  }
  return codes::kKeyPlayPause;
}

// Linux has no Fn key event: fn is ignored. cmd is the Super (Meta) key.
std::vector<uint16_t> modifier_codes(uint32_t modifiers) {
  std::vector<uint16_t> keys;
  if (modifiers & kModCtrl) keys.push_back(codes::kKeyLeftCtrl);
  if (modifiers & kModShift) keys.push_back(codes::kKeyLeftShift);
  if (modifiers & kModAlt) keys.push_back(codes::kKeyLeftAlt);
  if (modifiers & kModCmd) keys.push_back(codes::kKeyLeftMeta);
  return keys;
}

void key(std::vector<Output>& out, uint16_t code, int32_t value) {
  out.push_back({Output::Device::kKeyboard, {codes::kEvKey, code, value}});
}

void sync(std::vector<Output>& out) {
  out.push_back({Output::Device::kKeyboard, {codes::kEvSyn, codes::kSynReport, 0}});
}

}  // namespace

void Remapper::set_config(Config config) {
  config_ = std::move(config);
  wheel_accumulator_ = 0;
}

// Modifiers down, key down, key up, modifiers up: each step in its own
// report, so that every application sees the modifiers before the key.
void Remapper::emit_action(const Action& action, std::vector<Output>& out) {
  switch (action.type) {
    case Action::Type::kKey: {
      const auto modifiers = modifier_codes(action.modifiers);
      if (!modifiers.empty()) {
        for (uint16_t m : modifiers) key(out, m, 1);
        sync(out);
      }
      key(out, static_cast<uint16_t>(action.keycode), 1);
      sync(out);
      key(out, static_cast<uint16_t>(action.keycode), 0);
      sync(out);
      if (!modifiers.empty()) {
        for (auto it = modifiers.rbegin(); it != modifiers.rend(); ++it) key(out, *it, 0);
        sync(out);
      }
      break;
    }
    case Action::Type::kMedia:
      key(out, media_code(action.media_key), 1);
      sync(out);
      key(out, media_code(action.media_key), 0);
      sync(out);
      break;
    case Action::Type::kSystem:
      if (on_unsupported) on_unsupported(action);
      break;
  }
}

std::vector<Output> Remapper::process(const InputEvent& event) {
  std::vector<Output> out;
  if (event.type == codes::kEvMsc) return out;

  if (event.type == codes::kEvKey && event.code >= codes::kBtnMouse &&
      event.code <= codes::kBtnTask) {
    const auto it = config_.buttons.find(event.code - codes::kBtnMouse);
    if (it != config_.buttons.end()) {
      if (event.value == 1) emit_action(it->second, out);
      return out;  // release and autorepeat swallowed too
    }
  }

  if (event.type == codes::kEvRel &&
      (event.code == codes::kRelHWheel || event.code == codes::kRelHWheelHiRes) &&
      event.value != 0) {
    // REL_HWHEEL > 0 scrolls right. Any change of direction restarts the
    // count, even through an unmapped direction. The high-resolution events
    // that go with each notch are swallowed with it when it is mapped.
    if (event.code == codes::kRelHWheel &&
        (event.value > 0) != (wheel_accumulator_ > 0))
      wheel_accumulator_ = 0;
    const auto& action = event.value > 0 ? config_.wheel_right : config_.wheel_left;
    if (action) {
      if (event.code == codes::kRelHWheel) emit_wheel(event.value, out);
      return out;
    }
  }

  out.push_back({Output::Device::kPointer, event});
  return out;
}

void Remapper::emit_wheel(int32_t notches, std::vector<Output>& out) {
  wheel_accumulator_ += notches;
  if (std::abs(wheel_accumulator_) >= config_.wheel_threshold) {
    const auto& action = wheel_accumulator_ > 0 ? config_.wheel_right : config_.wheel_left;
    wheel_accumulator_ = 0;
    emit_action(*action, out);
  }
}
