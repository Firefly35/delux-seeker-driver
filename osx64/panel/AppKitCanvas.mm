/*!************************************************************
 * \file
 * \brief     This file contains the implementation of the AppKitCanvas class
 * \details   Conversions of the portable path, colors and gradients into
 *            their AppKit counterparts.
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#import "AppKitCanvas.hpp"

// The SDK's headers can reach the compiler through -F (frameworks found by
// find_library in another SDK than the compiler's default), which makes them
// user headers, and their warnings errors under the strict flags.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#import <AppKit/AppKit.h>
#pragma clang diagnostic pop

#include <cmath>
#include <cstddef>

namespace loniric::seekerd {

namespace {

NSPoint toNSPoint(Point point)
{
    return NSMakePoint(point.x, point.y);
}

NSRect toNSRect(const Rect & rect)
{
    return NSMakeRect(rect.x, rect.y, rect.width, rect.height);
}

NSBezierPath * toBezierPath(const Path & path)
{
    NSBezierPath * result = [NSBezierPath bezierPath];
    for (const PathElement & element : path.getElements()) {
        switch (element.type) {
            case PathElementType::MoveTo:
                [result moveToPoint:toNSPoint(element.points[0])];
                break;
            case PathElementType::LineTo:
                [result lineToPoint:toNSPoint(element.points[0])];
                break;
            case PathElementType::CurveTo:
                [result curveToPoint:toNSPoint(element.points[2])
                       controlPoint1:toNSPoint(element.points[0])
                       controlPoint2:toNSPoint(element.points[1])];
                break;
            case PathElementType::Close:
                [result closePath];
                break;
            case PathElementType::Oval:
                [result appendBezierPathWithOvalInRect:toNSRect(element.rect)];
                break;
            case PathElementType::RoundedRect:
                [result appendBezierPathWithRoundedRect:toNSRect(element.rect)
                                                xRadius:element.radius
                                                yRadius:element.radius];
                break;
        }
    }
    return result;
}

// Grays in the gray color space, as colorWithWhite: always drew them.
NSColor * toNSColor(const Color & color)
{
    if (isGray(color)) {
        return [NSColor colorWithWhite:color.red alpha:color.alpha];
    }
    return [NSColor colorWithRed:color.red
                           green:color.green
                            blue:color.blue
                           alpha:color.alpha];
}

bool isEven(const Gradient & gradient)
{
    const std::size_t last = gradient.size() - 1;
    for (std::size_t i = 0; i < gradient.size(); ++i) {
        const double expected = static_cast<double>(i) / static_cast<double>(last);
        if (std::abs(gradient[i].location - expected) > 1e-9) {
            return false;
        }
    }
    return true;
}

// The constructor each original gradient used: evenly spread colors through
// initWithColors:, explicit locations in the generic RGB space (the space of
// initWithColorsAndLocations:).
NSGradient * toNSGradient(const Gradient & gradient)
{
    if (gradient.size() < 2) {
        return nil;
    }
    NSMutableArray<NSColor *> * colors = [NSMutableArray array];
    for (const GradientStop & stop : gradient) {
        [colors addObject:toNSColor(stop.color)];
    }
    if (isEven(gradient)) {
        return [[NSGradient alloc] initWithColors:colors];
    }
    CGFloat locations[16];
    if (gradient.size() > std::size(locations)) {
        return nil;
    }
    for (std::size_t i = 0; i < gradient.size(); ++i) {
        locations[i] = gradient[i].location;
    }
    return [[NSGradient alloc] initWithColors:colors
                                  atLocations:locations
                                   colorSpace:NSColorSpace.genericRGBColorSpace];
}

} // namespace

void AppKitCanvas::save()
{
    [NSGraphicsContext saveGraphicsState];
}

void AppKitCanvas::restore()
{
    [NSGraphicsContext restoreGraphicsState];
}

void AppKitCanvas::clip(const Path & path)
{
    [toBezierPath(path) addClip];
}

void AppKitCanvas::rotate(Point center, double degrees)
{
    NSAffineTransform * transform = [NSAffineTransform transform];
    [transform translateXBy:center.x yBy:center.y];
    [transform rotateByDegrees:degrees];
    [transform translateXBy:-center.x yBy:-center.y];
    [transform concat];
}

void AppKitCanvas::fill(const Path & path, const Color & color)
{
    [toNSColor(color) setFill];
    [toBezierPath(path) fill];
}

void AppKitCanvas::stroke(const Path & path, double width, const Color & color)
{
    NSBezierPath * bezierPath = toBezierPath(path);
    bezierPath.lineWidth = width;
    bezierPath.lineCapStyle = NSLineCapStyleRound;
    [toNSColor(color) setStroke];
    [bezierPath stroke];
}

void AppKitCanvas::fillWithShadow(const Path & path, const Color & color, const Shadow & shadow)
{
    NSShadow * nsShadow = [[NSShadow alloc] init];
    nsShadow.shadowColor = toNSColor(shadow.color);
    nsShadow.shadowBlurRadius = shadow.blur;
    // AppKit shadow offsets point up, whatever the view's flipping.
    nsShadow.shadowOffset = NSMakeSize(shadow.offsetX, -shadow.offsetY);
    [NSGraphicsContext saveGraphicsState];
    [nsShadow set];
    [toNSColor(color) setFill];
    [toBezierPath(path) fill];
    [NSGraphicsContext restoreGraphicsState];
}

void AppKitCanvas::fillLinearGradient(const Path & path, const Gradient & gradient, double angle)
{
    [toNSGradient(gradient) drawInBezierPath:toBezierPath(path) angle:angle];
}

void AppKitCanvas::fillRadialGradient(const Path & path, const Gradient & gradient,
                                      Point relativeCenter)
{
    [toNSGradient(gradient) drawInBezierPath:toBezierPath(path)
                      relativeCenterPosition:toNSPoint(relativeCenter)];
}

} // namespace loniric::seekerd
