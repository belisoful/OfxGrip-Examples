// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// The overlay both ports of FxShape draw: the rectangle and the circle move with the pointer.
#pragma once

#include <ofxgrip/core/Overlay.hpp>

#include <memory>

/*! The identifiers `ShapeKernel.slang` gives its parameters. */
enum ShapeParameter : ofxgrip::ParameterId {
	kLowerLeft = 1,
	kUpperRight = 2,
	kCircleCenter = 3,
	kCircleRadius = 4,
};

/*! Adds the handles. The pointer reaches the last part first. */
inline void addShapes(ofxgrip::OverlayControl& control)
{
	control.addPart(std::make_unique<ofxgrip::CirclePart>(1, kCircleCenter, kCircleRadius));
	control.addPart(std::make_unique<ofxgrip::RectPart>(2, kLowerLeft, kUpperRight));
}
