// Tests of the panel's line-by-line config editing. The failure mode
// targeted: the panel destroys what Loïc wrote by hand (comments, VID/PID,
// unmanaged directives), or produces a file seekerd rejects (a duplicate
// through the button3/middle alias). Comparisons are made against the EXACT
// expected text, not "contains".

#include <cstdio>
#include <sstream>
#include <string>

#include "../src/config.hpp"
#include "../src/config_edit.hpp"
#include "fake_resolver.hpp"

namespace {

int failures = 0;

#define CHECK(cond)                                                     \
  do {                                                                  \
    if (!(cond)) {                                                      \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
      ++failures;                                                       \
    }                                                                   \
  } while (0)

#define CHECK_TEXT(actual, expected)                                    \
  do {                                                                  \
    const std::string a_ = (actual), e_ = (expected);                   \
    if (a_ != e_) {                                                     \
      std::printf("FAIL %s:%d\n--- got ---\n%s--- expected ---\n%s", \
                  __FILE__, __LINE__, a_.c_str(), e_.c_str());          \
      ++failures;                                                       \
    }                                                                   \
  } while (0)

bool parses(const std::string& text) {
  try {
    std::istringstream input(text);
    parse_config(input, fake_resolve);
    return true;
  } catch (const std::exception&) {
    return false;
  }
}

const char* kOriginal =
    "# Ma config\n"
    "vendor_id = 0x320F\n"
    "\n"
    "  # commentaire indenté\n"
    "button4 = key cmd+left   \n"
    "#button5 = key cmd+right\n"
    "middle = media play_pause\n";

void test_replace_preserves_everything_else() {
  CHECK_TEXT(update_config_text(kOriginal, {{"button4", "system mission_control"}}),
             "# Ma config\n"
             "vendor_id = 0x320F\n"
             "\n"
             "  # commentaire indenté\n"
             "button4 = system mission_control\n"
             "#button5 = key cmd+right\n"
             "middle = media play_pause\n");
}

void test_remove() {
  CHECK_TEXT(update_config_text(kOriginal, {{"middle", std::nullopt}}),
             "# Ma config\n"
             "vendor_id = 0x320F\n"
             "\n"
             "  # commentaire indenté\n"
             "button4 = key cmd+left   \n"
             "#button5 = key cmd+right\n");
}

void test_commented_line_is_not_a_directive() {
  // button5 only exists as a comment: the commented line stays, the
  // directive is appended at the end.
  CHECK_TEXT(update_config_text(kOriginal, {{"button5", "media next"}}),
             std::string(kOriginal) + "button5 = media next\n");
  // Removing a directive that is only commented out changes nothing.
  CHECK_TEXT(update_config_text(kOriginal, {{"button5", std::nullopt}}),
             kOriginal);
}

void test_alias_button3_is_middle() {
  const std::string text = "button3 = key cmd+c\nbutton4 = key cmd+left\n";
  const std::string updated =
      update_config_text(text, {{"middle", "media mute"}});
  CHECK_TEXT(updated, "middle = media mute\nbutton4 = key cmd+left\n");
  CHECK(parses(updated));
}

void test_duplicates_collapsed() {
  // Already invalid file (duplicate): the update repairs it.
  const std::string text = "button4 = key cmd+left\nbutton4 = key cmd+c\n";
  CHECK(!parses(text));
  const std::string updated =
      update_config_text(text, {{"button4", "key cmd+v"}});
  CHECK_TEXT(updated, "button4 = key cmd+v\n");
  CHECK(parses(updated));
}

void test_edge_texts() {
  CHECK_TEXT(update_config_text("", {{"button4", "key cmd+left"}}),
             "button4 = key cmd+left\n");
  // No trailing newline: the last line is kept.
  CHECK_TEXT(update_config_text("vendor_id = 0x320F", {{"button5", "media next"}}),
             "vendor_id = 0x320F\nbutton5 = media next\n");
  // No change: text unchanged (up to normalization of the final \n).
  CHECK_TEXT(update_config_text(kOriginal, {}), kOriginal);
}

void test_multiple_changes_produce_valid_config() {
  const std::string updated = update_config_text(
      kOriginal, {{"button4", "system desktop_left"},
                  {"button5", "system desktop_right"},
                  {"middle", std::nullopt},
                  {"wheel_left", "media volume_down"}});
  CHECK(parses(updated));
  std::istringstream input(updated);
  const Config config = parse_config(input, fake_resolve);
  CHECK(config.buttons.size() == 2);
  CHECK(config.buttons.count(2) == 0);  // middle removed
  CHECK(config.buttons.at(3).system_action == SystemAction::kDesktopLeft);
  CHECK(config.buttons.at(4).system_action == SystemAction::kDesktopRight);
  CHECK(config.wheel_left && config.wheel_left->media_key == MediaKey::kVolumeDown);
  CHECK(config.vendor_id == 0x320F);  // unmanaged directive preserved
}

}  // namespace

int main() {
  test_replace_preserves_everything_else();
  test_remove();
  test_commented_line_is_not_a_directive();
  test_alias_button3_is_middle();
  test_duplicates_collapsed();
  test_edge_texts();
  test_multiple_changes_produce_valid_config();
  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("test_config_edit: OK\n");
  return 0;
}
