// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// The curves, the levels, and the preset of Grade. Both ports share them.
#pragma once

#include <ofxgrip/core/Curve.hpp>
#include <ofxgrip/core/Histogram.hpp>
#include <ofxgrip/core/Value.hpp>

#include <string_view>
#include <utility>
#include <vector>

namespace look {

inline const std::vector<ofxgrip::CurveChannel>& channels()
{
	static const std::vector<ofxgrip::CurveChannel> list{{"luma", "Luma"}, {"red", "Red"}, {"green", "Green"}, {"blue", "Blue"}};
	return list;
}

/*! Lifts the dark parts and lowers the bright ones. */
inline ofxgrip::CurveSet faded()
{
	const std::vector<ofxgrip::Point2D> points{{0, 0.2}, {1, 0.8}};
	ofxgrip::CurveSet set;
	set.setCurve("luma", ofxgrip::CurveData(points, ofxgrip::CurveRole::Remap, ofxgrip::CurveDomain::Linear));
	return set;
}

/*! The kernel's values for the levels, by key. */
inline std::vector<std::pair<std::string_view, ofxgrip::Value>> levelValues(const ofxgrip::HistogramLevels& levels)
{
	using namespace ofxgrip;
	const auto of = [&](double ChannelLevels::*field) {
		const auto one = [&](HistogramChannel channel) { return levels.channel(channel).*field; };
		return Value(RGBA{one(HistogramChannel::Red), one(HistogramChannel::Green), one(HistogramChannel::Blue), one(HistogramChannel::Alpha)});
	};
	// The RGB channel follows the colors' own channels.
	const ChannelLevels& shared = levels.channel(HistogramChannel::RGB);
	return {
		{"blackIn", of(&ChannelLevels::blackIn)},
		{"whiteIn", of(&ChannelLevels::whiteIn)},
		{"gamma", of(&ChannelLevels::gamma)},
		{"blackOut", of(&ChannelLevels::blackOut)},
		{"whiteOut", of(&ChannelLevels::whiteOut)},
		{"sharedIn", Value(RGBA{shared.blackIn, shared.whiteIn, shared.gamma, 0})},
		{"sharedOut", Value(RGBA{shared.blackOut, shared.whiteOut, 0, 0})},
	};
}

}  // namespace look
