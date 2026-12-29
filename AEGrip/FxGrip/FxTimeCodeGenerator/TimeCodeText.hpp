// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// The time codes of the three time code examples. 
#pragma once

#include <ofxgrip/core/Timecode.hpp>

#include <cmath>
#include <string>

enum TimeCodeParameter : ofxgrip::ParameterId {
	kFont = 1,
	kFontColor = 2,
	kFontSize = 3,
	kLocation = 4,
	kBackgroundColor = 5,
	kFrameRate = 6,
	kImageWell = 7,
};

/*! The time code of a frame at the timeline's rate. Adobe gives an effect no display setting of a composition,
    so a rate that can count in drop frame does. */
inline std::string timelineTimeCode(double frame, double framesPerSecond)
{
	const ofxgrip::FrameRate rate = ofxgrip::FrameRate::fromFramesPerSecond(framesPerSecond);
	return ofxgrip::timecodeString(std::llround(frame), rate, ofxgrip::supportsDropFrame(rate));
}

/*! The time code of the footage, at the rate the user picked. */
inline std::string footageTimeCode(double seconds, int standardRate)
{
	const ofxgrip::FrameRate rate = ofxgrip::frameRateFor(static_cast<ofxgrip::StandardFrameRate>(standardRate));
	return ofxgrip::timecodeString(ofxgrip::frameIndexForSeconds(seconds, rate), rate, ofxgrip::supportsDropFrame(rate));
}
