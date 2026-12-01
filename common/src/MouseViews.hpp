/*!************************************************************
 * \file
 * \brief     Shared drawing of the mouse, thumb side and finger side
 * \details   Three-quarter views redrawn from Loïc's photos, drawn through
 *            ICanvas on an 800×600 canvas (y pointing down), with the
 *            callout of each control. Used by the macOS and Linux panels.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#ifndef SEEKERD_MOUSEVIEWS_HPP
#define SEEKERD_MOUSEVIEWS_HPP

#include <vector>

#include "CanvasTypes.hpp"
#include "ICanvas.h"

namespace loniric::seekerd {

constexpr double CANVAS_WIDTH = 800;
constexpr double CANVAS_HEIGHT = 600;

enum class MouseSide { Thumb, Finger };

// One control of a view. Texts are catalog keys; nullptr when absent.
struct CalloutData
{
    const char * key = nullptr;          // middle, button4… or left, right, dpi
    const char * titleKey = nullptr;     // displayed name
    Point anchor;                        // canvas: center of the marker
    Rect part;                           // canvas: clickable area on the mouse
    Rect box;                            // canvas: callout box
    bool editable = false;
    const char * subtitleKey = nullptr;  // read-only controls only
    const char * glyph = nullptr;        // UTF-8, drawn inside the marker
};

void drawMouseSide(ICanvas & canvas, MouseSide side);

std::vector<CalloutData> getCallouts(MouseSide side);

} // namespace loniric::seekerd

#endif //SEEKERD_MOUSEVIEWS_HPP
