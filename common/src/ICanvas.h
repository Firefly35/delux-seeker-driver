/*!************************************************************
 * \file
 * \brief     This file contains the definition of the ICanvas interface
 * \details   Drawing surface of the shared mouse drawing (MouseViews.cpp),
 *            implemented over AppKit on macOS and over QPainter on Linux.
 *            The operations follow AppKit's semantics, the reference
 *            platform the visuals were tuned on.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#ifndef SEEKERD_ICANVAS_H
#define SEEKERD_ICANVAS_H

#include "CanvasTypes.hpp"
#include "Path.hpp"

namespace loniric::seekerd {

/**
 \class ICanvas
 \brief   Drawing surface in canvas units, y pointing down
*/
class ICanvas
{
    public:
        virtual ~ICanvas() = default;

        // Graphics state (clip and transform) stack.
        virtual void save() = 0;
        virtual void restore() = 0;

        // Intersects the clip with the path's interior (non-zero winding).
        virtual void clip(const Path & path) = 0;

        // Rotates the following drawing around `center`; positive degrees
        // turn clockwise on screen.
        virtual void rotate(Point center, double degrees) = 0;

        virtual void fill(const Path & path, const Color & color) = 0;

        // Round caps, miter joins.
        virtual void stroke(const Path & path, double width, const Color & color) = 0;

        virtual void fillWithShadow(const Path & path, const Color & color,
                                    const Shadow & shadow) = 0;

        // Linear gradient covering the path's bounds along `angle` degrees,
        // like NSGradient's drawInBezierPath:angle:.
        virtual void fillLinearGradient(const Path & path, const Gradient & gradient,
                                        double angle) = 0;

        // Radial gradient from the point at `relativeCenter` (-1 to 1 on each
        // axis of the path's bounds, 0 = center) to the bounds' edge, like
        // NSGradient's drawInBezierPath:relativeCenterPosition:.
        virtual void fillRadialGradient(const Path & path, const Gradient & gradient,
                                        Point relativeCenter) = 0;
};

} // namespace loniric::seekerd

#endif //SEEKERD_ICANVAS_H
