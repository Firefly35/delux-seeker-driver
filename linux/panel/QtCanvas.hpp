/*!************************************************************
 * \file
 * \brief     This file contains the definition of the QtCanvas class
 * \details   The QtCanvas class implements the ICanvas interface over a
 *            QPainter, reproducing AppKit's gradient and shadow semantics.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#ifndef SEEKERPANEL_QTCANVAS_HPP
#define SEEKERPANEL_QTCANVAS_HPP

#include <QPainter>
#include <QPainterPath>

#include "ICanvas.h"

namespace loniric::seekerd {

/**
 \class QtCanvas
 \brief   ICanvas drawing through a QPainter
 \details The painter keeps its current transform (canvas → widget); the
          canvas never outlives the painter it was given.
*/
class QtCanvas : public ICanvas
{
    public:
        explicit QtCanvas(QPainter & painter);

        void save() override;
        void restore() override;
        void clip(const Path & path) override;
        void rotate(Point center, double degrees) override;
        void fill(const Path & path, const Color & color) override;
        void stroke(const Path & path, double width, const Color & color) override;
        void fillWithShadow(const Path & path, const Color & color,
                            const Shadow & shadow) override;
        void fillLinearGradient(const Path & path, const Gradient & gradient,
                                double angle) override;
        void fillRadialGradient(const Path & path, const Gradient & gradient,
                                Point relativeCenter) override;

    private:
        QPainter & m_painter;
};

// Conversions shared with the panel's own drawing.
QPainterPath toPainterPath(const Path & path);
QColor toQColor(const Color & color);

} // namespace loniric::seekerd

#endif //SEEKERPANEL_QTCANVAS_HPP
