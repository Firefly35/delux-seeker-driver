/*!************************************************************
 * \file
 * \brief     Integration test of the Linux panel's window
 * \details   Drives the real PanelWindow without a screen
 *            (QT_QPA_PLATFORM=offscreen, SEEKERD_LANG=en): a click on a
 *            marker selects its control, the action radios and the custom
 *            field write the config file, and an action seekerd would
 *            reject is refused without touching the file. Snapshots cannot
 *            show any of this.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QTest>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "LinuxPresets.hpp"
#include "MouseViews.hpp"
#include "MouseWidget.hpp"
#include "PanelWindow.hpp"
#include "host_linux.hpp"

namespace {

using namespace loniric::seekerd;

int failureCount = 0;

void check(bool condition, const std::string & what)
{
    if (!condition) {
        std::printf("FAIL: %s\n", what.c_str());
        ++failureCount;
    }
}

std::string readFile(const std::filesystem::path & path)
{
    std::ifstream file(path);
    std::stringstream content;
    content << file.rdbuf();
    return content.str();
}

QRadioButton * findRadio(QWidget & window, const QString & text)
{
    for (QRadioButton * radio : window.findChildren<QRadioButton *>()) {
        if (radio->text() == text) {
            return radio;
        }
    }
    return nullptr;
}

// Click on the radio's indicator: a radio only takes clicks on its
// indicator and its text, not on the whole row it is stretched over.
void clickRadio(QRadioButton * radio)
{
    if (radio != nullptr) {
        QTest::mouseClick(radio, Qt::LeftButton, {}, QPoint(8, radio->height() / 2));
    }
}

bool hasLabel(QWidget & window, const QString & text, bool visibleOnly = false)
{
    const auto labels = window.findChildren<QLabel *>();
    return std::any_of(labels.begin(), labels.end(), [&](QLabel * label) {
        return label->text() == text && (!visibleOnly || label->isVisible());
    });
}

// Widget position of a canvas point, as MouseWidget maps its canvas.
QPoint toWidget(const QWidget & widget, Point point)
{
    const double scale = std::min(widget.width() / CANVAS_WIDTH, widget.height() / CANVAS_HEIGHT);
    const double left = (widget.width() - CANVAS_WIDTH * scale) / 2;
    const double top = (widget.height() - CANVAS_HEIGHT * scale) / 2;
    return {static_cast<int>(std::lround(left + point.x * scale)),
            static_cast<int>(std::lround(top + point.y * scale))};
}

Point anchorOf(MouseSide side, const std::string & key)
{
    for (const CalloutData & callout : getCallouts(side)) {
        if (key == callout.key) {
            return callout.anchor;
        }
    }
    return {};
}

} // namespace

int main(int argc, char ** argv)
{
    QApplication application(argc, argv);
    init_i18n_linux();
    const std::filesystem::path directory =
        std::filesystem::temp_directory_path() / "seeker_panel_test";
    std::filesystem::remove_all(directory);
    std::filesystem::create_directories(directory);
    const std::filesystem::path config = directory / "seekerd.conf";
    std::ofstream(config) << "# my settings\nbutton4 = key ctrl+z\n";

    PanelWindow window(config.string(), getActionPresets(false));
    window.showSide(MouseSide::Thumb);
    window.show();
    check(QTest::qWaitForWindowExposed(&window), "window shown");
    auto * mouse = window.findChild<MouseWidget *>();
    check(mouse != nullptr, "mouse widget present");
    if (mouse == nullptr) {
        return 1;
    }

    // Marker click selects the front button; the window shows its name.
    QTest::mouseClick(mouse, Qt::LeftButton, {}, toWidget(*mouse, anchorOf(MouseSide::Thumb, "button5")));
    check(hasLabel(window, "Front button"), "click on the front button's marker selects it");

    // A preset radio writes the directive, keeping the user's comment and
    // the other directive.
    QRadioButton * copy = findRadio(window, "Copy");
    check(copy != nullptr, "Copy radio present");
    clickRadio(copy);
    std::string text = readFile(config);
    check(text.find("button5 = key ctrl+c") != std::string::npos, "Copy written for button5");
    check(text.find("# my settings") != std::string::npos
              && text.find("button4 = key ctrl+z") != std::string::npos,
          "comment and other directive kept");

    // Custom action through the field and Enter.
    auto * field = window.findChild<QLineEdit *>();
    check(field != nullptr, "custom field present");
    if (field != nullptr) {
        field->clear();
        QTest::keyClicks(field, "key ctrl+shift+k");
        QTest::keyClick(field, Qt::Key_Return);
    }
    text = readFile(config);
    check(text.find("button5 = key ctrl+shift+k") != std::string::npos, "custom action written");

    // An action seekerd would reject: error shown, file unchanged.
    if (field != nullptr) {
        field->clear();
        QTest::keyClicks(field, "key hyper+k");
        QTest::keyClick(field, Qt::Key_Return);
    }
    check(readFile(config) == text, "rejected action leaves the file untouched");
    const auto labels = window.findChildren<QLabel *>();
    check(std::any_of(labels.begin(), labels.end(),
                      [](QLabel * label) { return label->isVisible() && label->text().contains("hyper"); }),
          "rejected action shows an error naming it");

    // Default removes the directive.
    QRadioButton * defaultRadio = findRadio(window, "Default (button 5)");
    check(defaultRadio != nullptr, "default radio titled for button 5");
    clickRadio(defaultRadio);
    check(readFile(config).find("button5") == std::string::npos, "default removes the directive");

    // The finger side has a single editable control: the selection moves
    // to the wheel click.
    window.showSide(MouseSide::Finger);
    check(hasLabel(window, "Wheel click"), "finger side selects the wheel click");

    if (failureCount > 0) {
        std::printf("%d failure(s)\n", failureCount);
        return 1;
    }
    std::printf("TestPanelWindow: OK\n");
    return 0;
}
