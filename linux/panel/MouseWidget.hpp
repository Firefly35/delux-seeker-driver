/*!************************************************************
 * \file
 * \brief     This file contains the definition of the MouseWidget class
 * \details   Shows one side of the mouse with a callout per control,
 *            linked to a circular marker on the mouse, like Logi Options:
 *            the marker fills with the accent color when its control is
 *            hovered or selected.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#ifndef SEEKERPANEL_MOUSEWIDGET_HPP
#define SEEKERPANEL_MOUSEWIDGET_HPP

#include <QString>
#include <QTransform>
#include <QWidget>

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "MouseViews.hpp"

namespace loniric::seekerd {

/**
 \class MouseWidget
 \brief   One side of the mouse, its callouts and their markers
*/
class MouseWidget : public QWidget
{
    public:
        explicit MouseWidget(QWidget * parent = nullptr);

        void setSide(MouseSide side);
        MouseSide getSide() const;

        void setSelectedKey(const std::string & key);
        // Control shown as hovered; settable for snapshots.
        void setHoveredKey(const std::string & key);

        // Label of the current action of a control (middle, button4…).
        void setActionLabel(const std::string & key, const QString & label);

        // Editable controls of the displayed side, in callout order.
        std::vector<std::string> getEditableKeys() const;

        // Display name of a control, looked up on both sides.
        QString getTitle(const std::string & key) const;

        // Called with the key of the control the user clicked.
        void setOnControlClicked(std::function<void(const std::string &)> callback);

    protected:
        void paintEvent(QPaintEvent * event) override;
        void mouseMoveEvent(QMouseEvent * event) override;
        void leaveEvent(QEvent * event) override;
        void mousePressEvent(QMouseEvent * event) override;

    private:
        QTransform getCanvasTransform() const;
        bool isDark() const;
        std::string getControlAt(const QPointF & widgetPoint) const;
        void drawBackdrop(QPainter & painter) const;
        void drawBox(QPainter & painter, const CalloutData & callout) const;
        void drawLeader(QPainter & painter, const CalloutData & callout) const;
        void drawMarker(QPainter & painter, const CalloutData & callout) const;

        MouseSide m_side = MouseSide::Thumb;
        std::vector<CalloutData> m_callouts;
        std::map<std::string, QString> m_labels;
        std::string m_selectedKey;
        std::string m_hoveredKey;
        std::function<void(const std::string &)> m_onControlClicked;
};

} // namespace loniric::seekerd

#endif //SEEKERPANEL_MOUSEWIDGET_HPP
