/*!************************************************************
 * \file
 * \brief     This file contains the definition of the AppKitCanvas class
 * \details   The AppKitCanvas class implements the ICanvas interface over
 *            the current NSGraphicsContext (a flipped view).
 * \copyright Copyright (c) 2026 Loïc Touraine\n
 *            SPDX-License-Identifier: MIT
 ***************************************************************/

#ifndef SEEKERPANEL_APPKITCANVAS_HPP
#define SEEKERPANEL_APPKITCANVAS_HPP

#include "ICanvas.h"

namespace org::seekerd {

/**
 \class AppKitCanvas
 \brief   ICanvas drawing into the current AppKit graphics context
 \details Each operation maps to the AppKit call the visuals were tuned
          with, so that the shared drawing renders exactly as the original
          AppKit code did.
*/
class AppKitCanvas : public ICanvas
{
    public:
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
};

} // namespace org::seekerd

#endif //SEEKERPANEL_APPKITCANVAS_HPP
