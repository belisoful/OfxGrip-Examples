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

inline std::unique_ptr<ofxgrip::OverlayControl> shapeOverlay(ofxgrip::OverlayParameters& parameters)
{
	auto control = std::make_unique<ofxgrip::OverlayControl>(parameters);
	// The pointer reaches the last part first.
	control->addPart(std::make_unique<ofxgrip::CirclePart>(1, kCircleCenter, kCircleRadius));
	control->addPart(std::make_unique<ofxgrip::RectPart>(2, kLowerLeft, kUpperRight));
	return control;
}
