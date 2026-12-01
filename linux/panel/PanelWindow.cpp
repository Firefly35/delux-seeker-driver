/*!************************************************************
 * \file
 * \brief     This file contains the implementation of the PanelWindow class
 * \details   Port of the macOS panel's PanelController. The config is
 *            edited through ConfigStore (re-read, validated with seekerd's
 *            parser, written atomically); seekerd reloads it by itself
 *            (inotify), so the panel notifies nothing.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#include "PanelWindow.hpp"

#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSettings>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>

#include "MouseWidget.hpp"
#include "PanelText.hpp"
#include "config_store.hpp"
#include "keymap_linux.hpp"
#include "localized.hpp"

namespace loniric::seekerd {

namespace {

constexpr int DEFAULT_ID = 100000;
constexpr int CUSTOM_ID = 100001;

const std::vector<std::string> EDITABLE_CONTROLS = {"middle", "button4", "button5",
                                                    "wheel_left", "wheel_right"};

const std::map<std::string, std::string> DEFAULT_TITLE_KEYS = {
    {"middle", "panel.default.middle"},
    {"button4", "panel.default.button4"},
    {"button5", "panel.default.button5"},
    {"wheel_left", "panel.default.wheel"},
    {"wheel_right", "panel.default.wheel"},
};

// View switch: button id = index in this table.
struct ViewDescription
{
    MouseSide side;
    const char * settingsName;
    const char * titleKey;
};

const std::vector<ViewDescription> VIEWS = {
    {MouseSide::Thumb, "thumb", "view.thumb"},
    {MouseSide::Finger, "finger", "view.finger"},
};

const char * const VIEW_SETTINGS_KEY = "view";

QString getDefaultTitle(const std::string & key)
{
    const auto found = DEFAULT_TITLE_KEYS.find(key);
    return found != DEFAULT_TITLE_KEYS.end() ? getText(found->second) : QString();
}

QString getHint(const std::string & key)
{
    return getText(key.starts_with("wheel") ? "panel.hint.wheel" : "panel.hint.button");
}

// seekerd's PID if it is running, 0 otherwise.
int findSeekerdPid()
{
    std::error_code error;
    for (const auto & entry : std::filesystem::directory_iterator("/proc", error)) {
        const std::string name = entry.path().filename().string();
        if (name.empty() || !std::all_of(name.begin(), name.end(), ::isdigit)) {
            continue;
        }
        std::ifstream comm(entry.path() / "comm");
        std::string command;
        if (std::getline(comm, command) && command == "seekerd") {
            return std::stoi(name);
        }
    }
    return 0;
}

QLabel * makeLabel(int pixelSize, bool bold, double alpha, QWidget * parent)
{
    auto * label = new QLabel(parent);
    QFont font = label->font();
    font.setPixelSize(pixelSize);
    font.setBold(bold);
    label->setFont(font);
    label->setWordWrap(true);
    QPalette palette = label->palette();
    QColor color = palette.color(QPalette::WindowText);
    color.setAlphaF(static_cast<float>(alpha));
    palette.setColor(QPalette::WindowText, color);
    label->setPalette(palette);
    return label;
}

QFrame * makeSeparator(QFrame::Shape shape, QWidget * parent)
{
    auto * separator = new QFrame(parent);
    separator->setFrameShape(shape);
    separator->setFrameShadow(QFrame::Sunken);
    return separator;
}

} // namespace

PanelWindow::PanelWindow(const std::string & configPath, std::vector<Preset> presets,
                         QWidget * parent)
    : QWidget(parent), m_presets(std::move(presets))
{
    std::string layout = keymap::system_layout();
    if (!keymap::is_supported_layout(layout)) {
        layout = "us";  // as seekerd does
    }
    m_store = std::make_unique<ConfigStore>(
        configPath, [layout](const std::string & name) { return keymap::resolve(name, layout); },
        [] {});
    buildUi();

    const QString stored = QSettings().value(VIEW_SETTINGS_KEY).toString();
    for (const ViewDescription & view : VIEWS) {
        if (stored == view.settingsName) {
            m_mouseWidget->setSide(view.side);
        }
    }
    reloadFromDisk();
    selectControl("button4");
    refreshViewSwitch();
    refreshStatus();
    m_statusTimer = new QTimer(this);
    connect(m_statusTimer, &QTimer::timeout, this, [this] { refreshStatus(); });
    m_statusTimer->start(2000);
}

PanelWindow::~PanelWindow() = default;

void PanelWindow::buildUi()
{
    setWindowTitle(getText("panel.window_title"));
    resize(1180, 640);
    setMinimumSize(960, 560);

    auto * root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    auto * top = new QHBoxLayout();
    top->setSpacing(0);
    m_mouseWidget = new MouseWidget(this);
    m_mouseWidget->setOnControlClicked([this](const std::string & key) { selectControl(key); });
    top->addWidget(m_mouseWidget, 1);
    top->addWidget(makeSeparator(QFrame::VLine, this));
    auto * scroll = new QScrollArea(this);
    scroll->setFixedWidth(339);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(buildActionColumn());
    top->addWidget(scroll);
    root->addLayout(top, 1);
    root->addWidget(makeSeparator(QFrame::HLine, this));
    m_statusLabel = makeLabel(11, false, 0.6, this);
    m_statusLabel->setWordWrap(false);
    m_statusLabel->setContentsMargins(14, 7, 14, 7);
    root->addWidget(m_statusLabel);

    // View switch, over the mouse's top left corner.
    auto * switchBox = new QWidget(m_mouseWidget);
    auto * switchLayout = new QHBoxLayout(switchBox);
    switchLayout->setContentsMargins(0, 0, 0, 0);
    switchLayout->setSpacing(0);
    m_viewButtons = new QButtonGroup(this);
    for (std::size_t i = 0; i < VIEWS.size(); ++i) {
        auto * button = new QPushButton(getText(VIEWS[i].titleKey), switchBox);
        button->setCheckable(true);
        m_viewButtons->addButton(button, static_cast<int>(i));
        switchLayout->addWidget(button);
    }
    switchBox->move(14, 12);
    switchBox->adjustSize();
    connect(m_viewButtons, &QButtonGroup::idClicked, this, [this](int id) {
        if (id >= 0 && static_cast<std::size_t>(id) < VIEWS.size()) {
            useSide(VIEWS[static_cast<std::size_t>(id)].side);
        }
    });
}

QWidget * PanelWindow::buildActionColumn()
{
    auto * column = new QWidget();
    auto * layout = new QVBoxLayout(column);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(6);

    m_titleLabel = makeLabel(17, true, 1, column);
    m_currentLabel = makeLabel(12, false, 0.6, column);
    m_hintLabel = makeLabel(11, false, 0.4, column);
    m_errorLabel = makeLabel(11, false, 1, column);
    QPalette errorPalette = m_errorLabel->palette();
    errorPalette.setColor(QPalette::WindowText, QColor(215, 0, 21));
    m_errorLabel->setPalette(errorPalette);
    m_errorLabel->hide();
    for (QLabel * label : {m_titleLabel, m_currentLabel, m_hintLabel, m_errorLabel}) {
        layout->addWidget(label);
    }
    layout->addSpacing(14);

    m_radios = new QButtonGroup(this);
    m_defaultRadio = new QRadioButton(column);
    m_radios->addButton(m_defaultRadio, DEFAULT_ID);
    layout->addWidget(m_defaultRadio);
    std::string group;
    for (std::size_t i = 0; i < m_presets.size(); ++i) {
        if (m_presets[i].groupKey != group) {
            group = m_presets[i].groupKey;
            layout->addSpacing(14);
            QLabel * header = makeLabel(11, true, 0.6, column);
            header->setText(getText(group));
            layout->addWidget(header);
        }
        auto * radio = new QRadioButton(getText(m_presets[i].labelKey), column);
        m_radios->addButton(radio, static_cast<int>(i));
        layout->addWidget(radio);
    }

    layout->addSpacing(14);
    auto * custom = new QRadioButton(getText("panel.custom"), column);
    m_radios->addButton(custom, CUSTOM_ID);
    layout->addWidget(custom);
    auto * customRow = new QHBoxLayout();
    m_customField = new QLineEdit(column);
    m_customField->setPlaceholderText(QStringLiteral("key ctrl+shift+k   ·   media mute"));
    m_customField->setFixedWidth(190);
    auto * applyButton = new QPushButton(getText("panel.apply"), column);
    customRow->addWidget(m_customField);
    customRow->addWidget(applyButton);
    customRow->addStretch();
    layout->addLayout(customRow);
    QLabel * syntax = makeLabel(10, false, 0.4, column);
    syntax->setText(getText("panel.syntax"));
    layout->addWidget(syntax);
    layout->addStretch();

    connect(m_radios, &QButtonGroup::idClicked, this, [this](int id) { onRadioClicked(id); });
    connect(m_customField, &QLineEdit::returnPressed, this, [this] { applyCustom(); });
    connect(applyButton, &QPushButton::clicked, this, [this] { applyCustom(); });
    return column;
}

void PanelWindow::reloadFromDisk()
{
    if (const auto error = m_store->load()) {
        showError(getText("panel.config_invalid", {localized(*error)}));
    } else {
        showError({});
    }
    for (const std::string & key : EDITABLE_CONTROLS) {
        m_mouseWidget->setActionLabel(key, getActionLabel(key));
    }
}

QString PanelWindow::getActionLabel(const std::string & key) const
{
    const auto spec = m_store->spec_for(key);
    if (!spec) {
        return getText("panel.action.default");
    }
    if (const Preset * preset = findPreset(m_presets, *spec)) {
        return getText(preset->labelKey);
    }
    return getText("panel.action.custom", {*spec});
}

void PanelWindow::selectControl(const std::string & key)
{
    m_selectedKey = key;
    m_mouseWidget->setSelectedKey(key);
    m_titleLabel->setText(m_mouseWidget->getTitle(key));
    m_hintLabel->setText(getHint(key));
    syncRadios();
}

void PanelWindow::hoverControl(const std::string & key)
{
    m_mouseWidget->setHoveredKey(key);
}

void PanelWindow::syncRadios()
{
    const auto spec = m_store->spec_for(m_selectedKey);
    m_currentLabel->setText(
        getText("panel.current_action", {getActionLabel(m_selectedKey).toStdString()}));
    int active = DEFAULT_ID;
    if (spec) {
        active = CUSTOM_ID;
        for (std::size_t i = 0; i < m_presets.size(); ++i) {
            if (m_presets[i].spec == *spec) {
                active = static_cast<int>(i);
            }
        }
    }
    m_defaultRadio->setText(getDefaultTitle(m_selectedKey));
    if (QAbstractButton * button = m_radios->button(active)) {
        button->setChecked(true);
    }
    m_customField->setText(active == CUSTOM_ID ? QString::fromStdString(*spec) : QString());
}

void PanelWindow::apply(const ConfigChange & change)
{
    if (const auto error = m_store->apply(change)) {
        showError(QString::fromStdString(localized(*error)));
    } else {
        showError({});
        m_mouseWidget->setActionLabel(m_selectedKey, getActionLabel(m_selectedKey));
    }
    syncRadios();  // reflects the state actually saved
    refreshStatus();
}

void PanelWindow::applyCustom()
{
    const QString text = m_customField->text().trimmed();
    if (text.isEmpty()) {
        showError(getText("panel.enter_action"));
        return;
    }
    apply({m_selectedKey, text.toStdString()});
}

void PanelWindow::onRadioClicked(int id)
{
    if (id == CUSTOM_ID) {
        m_customField->setFocus();
        return;
    }
    if (id == DEFAULT_ID) {
        apply({m_selectedKey, std::nullopt});
        return;
    }
    if (id >= 0 && static_cast<std::size_t>(id) < m_presets.size()) {
        apply({m_selectedKey, m_presets[static_cast<std::size_t>(id)].spec});
    }
}

void PanelWindow::showError(const QString & message)
{
    m_errorLabel->setText(message);
    m_errorLabel->setVisible(!message.isEmpty());
}

void PanelWindow::refreshStatus()
{
    const int pid = findSeekerdPid();
    const QString daemon = pid != 0
                               ? getText("panel.status.running", {std::to_string(pid)})
                               : getText("panel.status.stopped");
    m_statusLabel->setText(daemon + QStringLiteral("      ")
                           + QString::fromStdString(m_store->path()));
}

// If the selected control is not editable in the displayed side, the
// selection moves to the first editable control of that side.
void PanelWindow::refreshViewSwitch()
{
    for (std::size_t i = 0; i < VIEWS.size(); ++i) {
        if (VIEWS[i].side == m_mouseWidget->getSide()) {
            m_viewButtons->button(static_cast<int>(i))->setChecked(true);
        }
    }
    const std::vector<std::string> editable = m_mouseWidget->getEditableKeys();
    if (!editable.empty()
        && std::find(editable.begin(), editable.end(), m_selectedKey) == editable.end()) {
        selectControl(editable.front());
    }
}

void PanelWindow::showSide(MouseSide side)
{
    m_mouseWidget->setSide(side);
    refreshViewSwitch();
    selectControl(m_selectedKey);
}

void PanelWindow::useSide(MouseSide side)
{
    showSide(side);
    for (const ViewDescription & view : VIEWS) {
        if (view.side == side) {
            QSettings().setValue(VIEW_SETTINGS_KEY, view.settingsName);
        }
    }
}

} // namespace loniric::seekerd
