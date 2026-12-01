/*!************************************************************
 * \file
 * \brief     This file contains the implementation of the MouseWidget class
 * \details   Port of the macOS panel's MouseView: studio backdrop in light
 *            mode, callout boxes, leader lines drawn over the mouse with a
 *            dark halo, Logi-style markers, hover and click.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#include "MouseWidget.hpp"

#include <QFont>
#include <QFontMetricsF>
#include <QMouseEvent>
#include <QPainter>
#include <QRadialGradient>

#include <algorithm>
#include <cmath>

#include "PanelText.hpp"
#include "QtCanvas.hpp"

namespace loniric::seekerd {

namespace {

constexpr double MARKER_RADIUS = 12;

QRectF toQRect(const Rect & rect)
{
    return {rect.x, rect.y, rect.width, rect.height};
}

QColor withAlphaF(QColor color, double alpha)
{
    color.setAlphaF(static_cast<float>(alpha));
    return color;
}

QColor grayF(double white, double alpha = 1)
{
    return toQColor(gray(white, alpha));
}

QFont fontOfPixelSize(int pixelSize, bool bold)
{
    QFont font;
    font.setPixelSize(pixelSize);
    font.setBold(bold);
    return font;
}

bool isEqual(const char * text, const std::string & key)
{
    return text != nullptr && key == text;
}

} // namespace

MouseWidget::MouseWidget(QWidget * parent) : QWidget(parent)
{
    setMouseTracking(true);
    m_callouts = getCallouts(m_side);
}

void MouseWidget::setSide(MouseSide side)
{
    m_side = side;
    m_callouts = getCallouts(side);
    m_hoveredKey.clear();
    update();
}

MouseSide MouseWidget::getSide() const
{
    return m_side;
}

void MouseWidget::setSelectedKey(const std::string & key)
{
    m_selectedKey = key;
    update();
}

void MouseWidget::setHoveredKey(const std::string & key)
{
    if (key == m_hoveredKey) {
        return;
    }
    m_hoveredKey = key;
    update();
}

void MouseWidget::setActionLabel(const std::string & key, const QString & label)
{
    m_labels[key] = label;
    update();
}

std::vector<std::string> MouseWidget::getEditableKeys() const
{
    std::vector<std::string> keys;
    for (const CalloutData & callout : m_callouts) {
        if (callout.editable) {
            keys.emplace_back(callout.key);
        }
    }
    return keys;
}

QString MouseWidget::getTitle(const std::string & key) const
{
    for (const MouseSide side : {m_side, MouseSide::Thumb, MouseSide::Finger}) {
        for (const CalloutData & callout : getCallouts(side)) {
            if (isEqual(callout.key, key)) {
                return getText(callout.titleKey);
            }
        }
    }
    return QString::fromStdString(key);
}

void MouseWidget::setOnControlClicked(std::function<void(const std::string &)> callback)
{
    m_onControlClicked = std::move(callback);
}

// Canvas → widget: uniform scaling, centered.
QTransform MouseWidget::getCanvasTransform() const
{
    const double scale = std::min(width() / CANVAS_WIDTH, height() / CANVAS_HEIGHT);
    QTransform transform;
    transform.translate((width() - CANVAS_WIDTH * scale) / 2,
                        (height() - CANVAS_HEIGHT * scale) / 2);
    transform.scale(scale, scale);
    return transform;
}

bool MouseWidget::isDark() const
{
    return palette().color(QPalette::Window).lightness() < 128;
}

// Light theme: a studio backdrop, lighter behind the mouse and darker toward
// the edges, so that the black mouse stands out. Dark theme: plain window
// background.
void MouseWidget::drawBackdrop(QPainter & painter) const
{
    if (isDark()) {
        painter.fillRect(rect(), palette().color(QPalette::Window));
        return;
    }
    const QPointF center(width() / 2.0, height() / 2.0 + 10);
    QRadialGradient studio(center, std::hypot(width(), height()) / 2);
    studio.setColorAt(0, grayF(0.99));
    studio.setColorAt(1, grayF(0.86));
    painter.fillRect(rect(), studio);
}

void MouseWidget::drawBox(QPainter & painter, const CalloutData & callout) const
{
    const bool selected = isEqual(callout.key, m_selectedKey);
    const QColor accent = palette().color(QPalette::Highlight);
    const QColor text = palette().color(QPalette::Text);
    const QRectF box = toQRect(callout.box);
    QPainterPath frame;
    frame.addRoundedRect(box, 8, 8);
    painter.fillPath(frame, selected ? withAlphaF(accent, 0.14) : palette().color(QPalette::Base));
    QPen pen(selected ? accent : withAlphaF(text, 0.15));
    pen.setWidthF(selected ? 2 : 1);
    painter.strokePath(frame, pen);

    const QString title = getText(callout.titleKey);
    QString subtitle;
    if (callout.editable) {
        const auto label = m_labels.find(callout.key);
        subtitle = label != m_labels.end() ? label->second : QString();
    } else if (callout.subtitleKey != nullptr) {
        subtitle = getText(callout.subtitleKey);
    }
    const QRectF inner = box.adjusted(10, 8, -10, -8);
    const QFont titleFont = fontOfPixelSize(12, true);
    const QFont subtitleFont = fontOfPixelSize(11, false);
    painter.setFont(titleFont);
    painter.setPen(callout.editable ? text : withAlphaF(text, 0.3));
    painter.drawText(QRectF(inner.x(), inner.y(), inner.width(), 18), Qt::AlignLeft | Qt::AlignTop,
                     QFontMetricsF(titleFont).elidedText(title, Qt::ElideRight, inner.width()));
    painter.setFont(subtitleFont);
    painter.setPen(withAlphaF(text, callout.editable ? 0.55 : 0.3));
    painter.drawText(QRectF(inner.x(), inner.y() + 20, inner.width(), 16),
                     Qt::AlignLeft | Qt::AlignTop,
                     QFontMetricsF(subtitleFont).elidedText(subtitle, Qt::ElideRight,
                                                            inner.width()));
}

// Leader line: vertical if the anchor is above or below the callout box,
// otherwise from its side edge; it stops at the marker's edge. Drawn over
// the mouse, with a dark halo that keeps it readable.
void MouseWidget::drawLeader(QPainter & painter, const CalloutData & callout) const
{
    const bool selected = isEqual(callout.key, m_selectedKey);
    const QRectF box = toQRect(callout.box);
    const QPointF anchor(callout.anchor.x, callout.anchor.y);
    QPointF start;
    if (anchor.x() >= box.left() && anchor.x() <= box.right()) {
        start = {anchor.x(), anchor.y() > box.bottom() ? box.bottom() : box.top()};
    } else {
        start = {anchor.x() > box.right() ? box.right() : box.left(), box.center().y()};
    }
    const double length = std::hypot(anchor.x() - start.x(), anchor.y() - start.y());
    if (length <= MARKER_RADIUS) {
        return;
    }
    const QPointF end = start + (anchor - start) * ((length - MARKER_RADIUS) / length);
    QPen halo(grayF(0, 0.45));
    halo.setWidthF(selected ? 4 : 3);
    halo.setCapStyle(Qt::FlatCap);
    painter.setPen(halo);
    painter.drawLine(start, end);
    QPen line(selected ? palette().color(QPalette::Highlight) : grayF(0.85));
    line.setWidthF(selected ? 2 : 1.2);
    line.setCapStyle(Qt::FlatCap);
    painter.setPen(line);
    painter.drawLine(start, end);
}

// A white ring, filled with the accent color when hovered (lighter) or
// selected; dimmed for the controls that cannot be changed.
void MouseWidget::drawMarker(QPainter & painter, const CalloutData & callout) const
{
    const bool selected = isEqual(callout.key, m_selectedKey);
    const bool hovered = callout.editable && isEqual(callout.key, m_hoveredKey);
    const QColor accent = palette().color(QPalette::Highlight);
    const QPointF anchor(callout.anchor.x, callout.anchor.y);
    QPainterPath circle;
    circle.addEllipse(anchor, MARKER_RADIUS, MARKER_RADIUS);
    painter.fillPath(circle, selected  ? accent
                             : hovered ? withAlphaF(accent, 0.6)
                                       : grayF(0, 0.3));
    QPen ring(callout.editable ? grayF(1, 0.95) : grayF(1, 0.45));
    ring.setWidthF(selected ? 2.5 : 2);
    painter.strokePath(circle, ring);
    if (callout.glyph == nullptr) {
        return;
    }
    painter.setFont(fontOfPixelSize(12, true));
    painter.setPen(grayF(1));
    painter.drawText(QRectF(anchor.x() - MARKER_RADIUS, anchor.y() - MARKER_RADIUS,
                            2 * MARKER_RADIUS, 2 * MARKER_RADIUS),
                     Qt::AlignCenter, QString::fromUtf8(callout.glyph));
}

void MouseWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    drawBackdrop(painter);
    painter.setTransform(getCanvasTransform());
    for (const CalloutData & callout : m_callouts) {
        drawBox(painter, callout);
    }
    painter.save();
    QtCanvas canvas(painter);
    drawMouseSide(canvas, m_side);
    painter.restore();
    for (const CalloutData & callout : m_callouts) {
        drawLeader(painter, callout);
    }
    for (const CalloutData & callout : m_callouts) {
        drawMarker(painter, callout);
    }
}

// Editable control at `widgetPoint`: its marker first (markers of close
// controls may overlap their parts), then its box or its part.
std::string MouseWidget::getControlAt(const QPointF & widgetPoint) const
{
    const QPointF point = getCanvasTransform().inverted().map(widgetPoint);
    for (const CalloutData & callout : m_callouts) {
        if (callout.editable
            && std::hypot(point.x() - callout.anchor.x, point.y() - callout.anchor.y)
                   <= MARKER_RADIUS + 3) {
            return callout.key;
        }
    }
    for (const CalloutData & callout : m_callouts) {
        if (!callout.editable) {
            continue;
        }
        const QRectF part = toQRect(callout.part).adjusted(-4, -4, 4, 4);
        if (toQRect(callout.box).contains(point) || part.contains(point)) {
            return callout.key;
        }
    }
    return {};
}

void MouseWidget::mouseMoveEvent(QMouseEvent * event)
{
    setHoveredKey(getControlAt(event->position()));
    setCursor(m_hoveredKey.empty() ? Qt::ArrowCursor : Qt::PointingHandCursor);
}

void MouseWidget::leaveEvent(QEvent *)
{
    setHoveredKey({});
    unsetCursor();
}

void MouseWidget::mousePressEvent(QMouseEvent * event)
{
    if (event->button() != Qt::LeftButton) {
        return;
    }
    const std::string key = getControlAt(event->position());
    if (!key.empty() && m_onControlClicked) {
        m_onControlClicked(key);
    }
}

} // namespace loniric::seekerd
