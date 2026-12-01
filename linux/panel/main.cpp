/*!************************************************************
 * \file
 * \brief     Entry point of the Linux settings panel (seeker-panel)
 * \details   seeker-panel [--config <file>]
 *            Options for visual checks without a screen (with
 *            QT_QPA_PLATFORM=offscreen): --view thumb|finger,
 *            --select <control>, --hover <control>, --appearance
 *            light|dark (Fusion style with a fixed palette),
 *            --snapshot <png>.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#include <QApplication>
#include <QPalette>
#include <QPixmap>
#include <QStringList>
#include <QStyle>
#include <QStyleFactory>

#include <cstdlib>
#include <map>

#include "LinuxPresets.hpp"
#include "PanelWindow.hpp"
#include "host_linux.hpp"

namespace {

using namespace loniric::seekerd;

const std::map<QString, MouseSide> SIDES = {
    {QStringLiteral("thumb"), MouseSide::Thumb},
    {QStringLiteral("finger"), MouseSide::Finger},
};

QString getArgumentAfter(const QStringList & arguments, const QString & option)
{
    const qsizetype index = arguments.indexOf(option);
    if (index < 0 || index + 1 >= arguments.size()) {
        return {};
    }
    return arguments[index + 1];
}

// Fusion palette with macOS-like colors, for snapshots that do not depend on
// the machine's theme.
QPalette getFixedPalette(bool dark)
{
    QPalette palette = QApplication::style()->standardPalette();
    if (dark) {
        const QColor window(30, 30, 30);
        const QColor base(42, 42, 42);
        palette.setColor(QPalette::Window, window);
        palette.setColor(QPalette::WindowText, Qt::white);
        palette.setColor(QPalette::Base, base);
        palette.setColor(QPalette::AlternateBase, window);
        palette.setColor(QPalette::Text, Qt::white);
        palette.setColor(QPalette::Button, QColor(60, 60, 60));
        palette.setColor(QPalette::ButtonText, Qt::white);
    }
    palette.setColor(QPalette::Highlight, QColor(10, 132, 255));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    return palette;
}

} // namespace

int main(int argc, char ** argv)
{
    QApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("seekerd"));
    QCoreApplication::setApplicationName(QStringLiteral("panel"));
    init_i18n_linux();

    const QStringList arguments = QCoreApplication::arguments();
    const QString appearance = getArgumentAfter(arguments, QStringLiteral("--appearance"));
    if (!appearance.isEmpty()) {
        QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
        QApplication::setPalette(getFixedPalette(appearance == QStringLiteral("dark")));
    }

    QString configPath = getArgumentAfter(arguments, QStringLiteral("--config"));
    if (configPath.isEmpty()) {
        configPath = QString::fromStdString(default_config_path());
    }
    PanelWindow window(configPath.toStdString(),
                       getActionPresets(isGnomeDesktop(std::getenv("XDG_CURRENT_DESKTOP"))));

    const auto side = SIDES.find(getArgumentAfter(arguments, QStringLiteral("--view")));
    if (side != SIDES.end()) {
        window.showSide(side->second);
    }
    if (const QString key = getArgumentAfter(arguments, QStringLiteral("--select")); !key.isEmpty()) {
        window.selectControl(key.toStdString());
    }
    if (const QString key = getArgumentAfter(arguments, QStringLiteral("--hover")); !key.isEmpty()) {
        window.hoverControl(key.toStdString());
    }
    const QString snapshot = getArgumentAfter(arguments, QStringLiteral("--snapshot"));
    if (!snapshot.isEmpty()) {
        window.setAttribute(Qt::WA_DontShowOnScreen);
        window.show();
        QApplication::processEvents();
        return window.grab().save(snapshot) ? 0 : 1;
    }
    window.show();
    return QApplication::exec();
}
