/*!************************************************************
 * \file
 * \brief     This file contains the implementation of the QtCanvas class
 * \details   AppKit semantics rebuilt over QPainter: linear gradients laid
 *            along an angle across the path's bounds, radial gradients
 *            around a relative center, blurred shadows in device pixels.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#include "QtCanvas.hpp"

#include <QImage>
#include <QLinearGradient>
#include <QPaintDevice>
#include <QPen>
#include <QRadialGradient>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace loniric::seekerd {

namespace {

template <typename QtGradient>
void setStops(QtGradient & qtGradient, const Gradient & gradient)
{
    for (const GradientStop & stop : gradient) {
        qtGradient.setColorAt(stop.location, toQColor(stop.color));
    }
}

// One pass of a box blur of radius `radius` along rows (or columns when
// `vertical`), in place.
void boxBlur(std::vector<float> & values, int width, int height, int radius, bool vertical)
{
    const int lines = vertical ? width : height;
    const int length = vertical ? height : width;
    const int stride = vertical ? width : 1;
    const int lineStep = vertical ? 1 : width;
    std::vector<float> line(static_cast<std::size_t>(length));
    const float scale = 1.0f / static_cast<float>(2 * radius + 1);
    for (int l = 0; l < lines; ++l) {
        const int base = l * lineStep;
        for (int i = 0; i < length; ++i) {
            line[static_cast<std::size_t>(i)] =
                values[static_cast<std::size_t>(base + i * stride)];
        }
        float sum = 0;
        for (int i = -radius; i <= radius; ++i) {
            sum += line[static_cast<std::size_t>(std::clamp(i, 0, length - 1))];
        }
        for (int i = 0; i < length; ++i) {
            values[static_cast<std::size_t>(base + i * stride)] = sum * scale;
            const int leaving = std::clamp(i - radius, 0, length - 1);
            const int entering = std::clamp(i + radius + 1, 0, length - 1);
            sum += line[static_cast<std::size_t>(entering)]
                   - line[static_cast<std::size_t>(leaving)];
        }
    }
}

// Gaussian blur of standard deviation `sigma` (pixels), approximated by
// three box blurs, on a premultiplied image of a single color.
void blurSingleColorImage(QImage & image, const QColor & color, double sigma)
{
    const int width = image.width();
    const int height = image.height();
    if (width == 0 || height == 0 || sigma <= 0) {
        return;
    }
    std::vector<float> alpha(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    for (int y = 0; y < height; ++y) {
        const QRgb * row = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < width; ++x) {
            alpha[static_cast<std::size_t>(y * width + x)] = static_cast<float>(qAlpha(row[x]));
        }
    }
    const int radius = std::max(1, static_cast<int>(std::lround(std::sqrt(4 * sigma * sigma + 1) / 2)));
    for (int pass = 0; pass < 3; ++pass) {
        boxBlur(alpha, width, height, radius, false);
        boxBlur(alpha, width, height, radius, true);
    }
    const float colorAlpha = static_cast<float>(color.alphaF());
    for (int y = 0; y < height; ++y) {
        QRgb * row = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < width; ++x) {
            const float a = alpha[static_cast<std::size_t>(y * width + x)] / 255.0f * colorAlpha;
            const auto channel = [a](int value) {
                return static_cast<int>(std::lround(static_cast<float>(value) * a));
            };
            row[x] = qRgba(channel(color.red()), channel(color.green()),
                           channel(color.blue()), channel(255));
        }
    }
}

} // namespace

QPainterPath toPainterPath(const Path & path)
{
    QPainterPath result;
    result.setFillRule(Qt::WindingFill);
    for (const PathElement & element : path.getElements()) {
        const auto & points = element.points;
        const QRectF rect(element.rect.x, element.rect.y, element.rect.width, element.rect.height);
        switch (element.type) {
            case PathElementType::MoveTo:
                result.moveTo(points[0].x, points[0].y);
                break;
            case PathElementType::LineTo:
                result.lineTo(points[0].x, points[0].y);
                break;
            case PathElementType::CurveTo:
                result.cubicTo(points[0].x, points[0].y, points[1].x, points[1].y,
                               points[2].x, points[2].y);
                break;
            case PathElementType::Close:
                result.closeSubpath();
                break;
            case PathElementType::Oval:
                result.addEllipse(rect);
                break;
            case PathElementType::RoundedRect:
                result.addRoundedRect(rect, element.radius, element.radius);
                break;
        }
    }
    return result;
}

QColor toQColor(const Color & color)
{
    return QColor::fromRgbF(static_cast<float>(color.red), static_cast<float>(color.green),
                            static_cast<float>(color.blue), static_cast<float>(color.alpha));
}

QtCanvas::QtCanvas(QPainter & painter) : m_painter(painter)
{
}

void QtCanvas::save()
{
    m_painter.save();
}

void QtCanvas::restore()
{
    m_painter.restore();
}

void QtCanvas::clip(const Path & path)
{
    m_painter.setClipPath(toPainterPath(path),
                          m_painter.hasClipping() ? Qt::IntersectClip : Qt::ReplaceClip);
}

void QtCanvas::rotate(Point center, double degrees)
{
    m_painter.translate(center.x, center.y);
    m_painter.rotate(degrees);
    m_painter.translate(-center.x, -center.y);
}

void QtCanvas::fill(const Path & path, const Color & color)
{
    m_painter.fillPath(toPainterPath(path), toQColor(color));
}

void QtCanvas::stroke(const Path & path, double width, const Color & color)
{
    QPen pen(toQColor(color));
    pen.setWidthF(width);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::MiterJoin);
    m_painter.strokePath(toPainterPath(path), pen);
}

// The shape is filled with the shadow color into an offscreen image in
// device pixels, blurred, then composited at the offset; then the shape
// itself is filled. AppKit's blur radius is about twice the deviation.
void QtCanvas::fillWithShadow(const Path & path, const Color & color, const Shadow & shadow)
{
    const QPainterPath painterPath = toPainterPath(path);
    const QTransform world = m_painter.worldTransform();
    const double margin = 2 * shadow.blur + 2;
    const QRectF area = world.map(painterPath).boundingRect().adjusted(-margin, -margin,
                                                                      margin, margin);
    const qreal ratio = m_painter.device() != nullptr ? m_painter.device()->devicePixelRatioF() : 1;
    QImage image(static_cast<int>(std::ceil(area.width() * ratio)),
                 static_cast<int>(std::ceil(area.height() * ratio)),
                 QImage::Format_ARGB32_Premultiplied);
    if (!image.isNull()) {
        image.setDevicePixelRatio(ratio);
        image.fill(Qt::transparent);
        QPainter imagePainter(&image);
        imagePainter.setRenderHint(QPainter::Antialiasing);
        imagePainter.translate(-area.topLeft());
        imagePainter.setWorldTransform(world, true);
        imagePainter.fillPath(painterPath, Qt::black);
        imagePainter.end();
        blurSingleColorImage(image, toQColor(shadow.color), shadow.blur / 2 * ratio);
        m_painter.save();
        m_painter.resetTransform();
        m_painter.drawImage(area.topLeft() + QPointF(shadow.offsetX, shadow.offsetY), image);
        m_painter.restore();
    }
    fill(path, color);
}

void QtCanvas::fillLinearGradient(const Path & path, const Gradient & gradient, double angle)
{
    const Rect bounds = path.getBounds();
    const double radians = angle * std::numbers::pi / 180;
    const double dx = std::cos(radians);
    const double dy = std::sin(radians);
    const double half = bounds.width / 2 * std::abs(dx) + bounds.height / 2 * std::abs(dy);
    const QPointF center(bounds.x + bounds.width / 2, bounds.y + bounds.height / 2);
    QLinearGradient linear(center - QPointF(dx, dy) * half, center + QPointF(dx, dy) * half);
    setStops(linear, gradient);
    m_painter.fillPath(toPainterPath(path), linear);
}

void QtCanvas::fillRadialGradient(const Path & path, const Gradient & gradient,
                                  Point relativeCenter)
{
    const Rect bounds = path.getBounds();
    const QPointF center(bounds.x + bounds.width / 2 * (1 + relativeCenter.x),
                         bounds.y + bounds.height / 2 * (1 + relativeCenter.y));
    double radius = 0;
    for (const QPointF corner : {QPointF(bounds.x, bounds.y),
                                 QPointF(bounds.x + bounds.width, bounds.y),
                                 QPointF(bounds.x, bounds.y + bounds.height),
                                 QPointF(bounds.x + bounds.width, bounds.y + bounds.height)}) {
        radius = std::max(radius, std::hypot(corner.x() - center.x(), corner.y() - center.y()));
    }
    QRadialGradient radial(center, radius);
    setStops(radial, gradient);
    m_painter.fillPath(toPainterPath(path), radial);
}

} // namespace loniric::seekerd
