// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// The time codes of the three effects, and their image. Both ports share it.
#pragma once

#include <ofxgrip/core/TextImage.hpp>
#include <ofxgrip/core/Timecode.hpp>
#include <ofxgrip/ofx/archetypes/KernelProgram.hpp>
#include <ofxgrip/ofx/effect/RenderSnapshot.hpp>

#include <cmath>
#include <optional>
#include <string>

enum TimeCodeParameter : ofxgrip::ParameterId {
	kFont = 1,
	kFontColor = 2,
	kFontSize = 3,
	kLocation = 4,
	kFrameRate = 6,
};

/*! The time code of the timeline at the frame of a render. */
inline std::string timelineTimeCode(const ofxgrip::RenderInfo& info)
{
	const ofxgrip::FrameRate rate = ofxgrip::FrameRate::fromFramesPerSecond(info.frameRate);
	// OpenFX does not say whether a timeline counts in drop frame, so a rate that can does.
	return ofxgrip::timecodeString(std::llround(info.time), rate, ofxgrip::supportsDropFrame(rate));
}

/*! The time code of the footage at the frame of a render, at the rate the user picked. */
inline std::string footageTimeCode(const ofxgrip::RenderSnapshot& snapshot)
{
	const ofxgrip::FrameRate rate = ofxgrip::frameRateFor(static_cast<ofxgrip::StandardFrameRate>(snapshot.integer(kFrameRate)));
	const double seconds = snapshot.info().time / snapshot.info().frameRate;
	return ofxgrip::timecodeString(ofxgrip::frameIndexForSeconds(seconds, rate), rate, ofxgrip::supportsDropFrame(rate));
}

inline std::optional<ofxgrip::ImageBuffer> timeCodeImage(const std::string& timeCode, const ofxgrip::RenderSnapshot& snapshot)
{
	return ofxgrip::textImage(timeCode, {.family = snapshot.string(kFont), .size = snapshot.number(kFontSize, 100), .color = snapshot.rgba(kFontColor, {1, 1, 1, 1})}, 0);
}

/*! The box of the time code, which is all the generator draws. */
inline std::optional<ofxgrip::RectD> timeCodeBox(const std::string& timeCode, const ofxgrip::RenderSnapshot& snapshot)
{
	const std::optional<ofxgrip::ImageBuffer> image = timeCodeImage(timeCode, snapshot);
	if (!image) {
		return std::nullopt;
	}
	const ofxgrip::Point2D center = snapshot.point(kLocation);
	const double width = image->desc().bounds.width();
	const double height = image->desc().bounds.height();
	return ofxgrip::RectD{center.x - width / 2, center.y - height / 2, center.x + width / 2, center.y + height / 2};
}

/*! Tells the kernel where the source and the picture of the image well are. */
inline void setWellValues(ofxgrip::KernelValueMap& values, const ofxgrip::KernelMetadata& metadata, const std::optional<ofxgrip::RectD>& source, const std::optional<ofxgrip::RectD>& well)
{
	if (!source || !well) {
		return;
	}
	using ofxgrip::Point2D;
	using ofxgrip::Value;
	ofxgrip::setKernelValue(values, metadata, "showsWell", Value(true));
	ofxgrip::setKernelValue(values, metadata, "sourceLow", Value(Point2D{source->x1, source->y1}));
	ofxgrip::setKernelValue(values, metadata, "sourceHigh", Value(Point2D{source->x2, source->y2}));
	ofxgrip::setKernelValue(values, metadata, "wellLow", Value(Point2D{well->x1, well->y1}));
	ofxgrip::setKernelValue(values, metadata, "wellHigh", Value(Point2D{well->x2, well->y2}));
}
