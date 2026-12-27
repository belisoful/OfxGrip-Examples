// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// What both ports of FxBrightnessAnalysis keep about a frame: its mean luminance.
#pragma once

#include <ofxgrip/core/ColorGamut.hpp>
#include <ofxgrip/core/Image.hpp>
#include <ofxgrip/core/Value.hpp>

#include <cstring>
#include <optional>

/*! The names the scanner derives from the labels of the kernel's records. */
inline constexpr const char* kStartAnalysis = "Start_Analysis";
inline constexpr const char* kBackwards = "Backwards_Analysis";
inline constexpr const char* kUseImageWell = "Analyze_Image_Well";
inline constexpr const char* kImageWell = "Image_Well";

inline ofxgrip::RGB brightnessWeights()
{
	const ofxgrip::ColorVector weights = ofxgrip::luminanceWeights(ofxgrip::ColorPrimaries::Rec709);
	return {weights[0], weights[1], weights[2]};
}

inline ofxgrip::Bytes brightnessRecord(const ofxgrip::ImageView& frame)
{
	const ofxgrip::RGBA mean = ofxgrip::averageColor(frame);
	const ofxgrip::RGB weights = brightnessWeights();
	const double luminance = mean.r * weights.r + mean.g * weights.g + mean.b * weights.b;
	ofxgrip::Bytes record(sizeof luminance);
	std::memcpy(record.data(), &luminance, sizeof luminance);
	return record;
}

/*! The gain that moves a frame to a brightness: 1 for a black frame, and for one without a record. */
inline double brightnessGain(const std::optional<ofxgrip::Bytes>& record, double desired)
{
	double luminance = 0;
	if (record && record->size() == sizeof luminance) {
		std::memcpy(&luminance, record->data(), sizeof luminance);
	}
	return luminance == 0 ? 1.0 : desired / luminance;
}
