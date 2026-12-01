/*!************************************************************
 * \file
 * \brief     This file contains the definition of the PanelWindow class
 * \details   The Linux settings panel: the mouse on the left, the actions
 *            of the selected control on the right, seekerd's status at
 *            the bottom. Changes are written to the config file, which
 *            seekerd watches and reloads.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#ifndef SEEKERPANEL_PANELWINDOW_HPP
#define SEEKERPANEL_PANELWINDOW_HPP

#include <QWidget>

#include <memory>
#include <string>
#include <vector>

#include "LinuxPresets.hpp"
#include "MouseViews.hpp"
#include "config_edit.hpp"

class ConfigStore;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QRadioButton;
class QTimer;

namespace loniric::seekerd {

class MouseWidget;

/**
 \class PanelWindow
 \brief   Main window of the Linux panel
*/
class PanelWindow : public QWidget
{
    public:
        PanelWindow(const std::string & configPath, std::vector<Preset> presets,
                    QWidget * parent = nullptr);
        ~PanelWindow() override;

        void selectControl(const std::string & key);
        // Shows `key` as hovered (snapshots: no pointer there).
        void hoverControl(const std::string & key);
        // Shows a side without storing it in the preferences (snapshots).
        void showSide(MouseSide side);

    private:
        void buildUi();
        QWidget * buildActionColumn();
        void reloadFromDisk();
        QString getActionLabel(const std::string & key) const;
        void syncRadios();
        void apply(const ConfigChange & change);
        void applyCustom();
        void onRadioClicked(int id);
        void showError(const QString & message);
        void refreshStatus();
        void refreshViewSwitch();
        void useSide(MouseSide side);

        std::vector<Preset> m_presets;
        std::unique_ptr<ConfigStore> m_store;
        std::string m_selectedKey;
        MouseWidget * m_mouseWidget = nullptr;
        QButtonGroup * m_viewButtons = nullptr;
        QLabel * m_titleLabel = nullptr;
        QLabel * m_currentLabel = nullptr;
        QLabel * m_hintLabel = nullptr;
        QLabel * m_errorLabel = nullptr;
        QLabel * m_statusLabel = nullptr;
        QButtonGroup * m_radios = nullptr;
        QRadioButton * m_defaultRadio = nullptr;
        QLineEdit * m_customField = nullptr;
        QTimer * m_statusTimer = nullptr;
};

} // namespace loniric::seekerd

#endif //SEEKERPANEL_PANELWINDOW_HPP
