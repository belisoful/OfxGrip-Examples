// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// SmartyPants: inverts a channel of the picture's red, green, and blue, of its hue, lightness, and saturation,
// or of its brightness and two color differences.
//
// Shows a choice parameter whose rows an `enum` names, and color under zero alpha: an inverted alpha shows
// it. `Unpremultiply` keeps the color of a pixel without alpha, so the effect sees it.
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/ext/Resolve.hpp>

#include <algorithm>
#include <cmath>

using namespace ofxgrip;

namespace {

/*! The rows of the menu. */
enum Channel : int { Rgb, Red, Green, Blue, Hls, Hue, Lightness, Saturation, Yiq, Luminance, InPhase, Quadrature, Alpha };

/*! Which of a color model's three channels to invert. The menu has the whole model first. */
struct Work {
	bool first;
	bool second;
	bool third;
};

constexpr Work workOf(int channel, int all) { return {channel == all || channel == all + 1, channel == all || channel == all + 2, channel == all || channel == all + 3}; }

PixelF invertRgb(const PixelF& in, const Work& work)
{
	return {work.first ? 1 - in.r : in.r, work.second ? 1 - in.g : in.g, work.third ? 1 - in.b : in.b, in.a};
}

/*! Works on colors from 0 to 1. A brighter one counts as 1. */
PixelF invertHls(const PixelF& in, const Work& work)
{
	const float r = std::clamp(in.r, 0.0f, 1.0f);
	const float g = std::clamp(in.g, 0.0f, 1.0f);
	const float b = std::clamp(in.b, 0.0f, 1.0f);
	const float most = std::max({r, g, b});
	const float least = std::min({r, g, b});
	const float range = most - least;
	float lightness = (most + least) / 2;
	float saturation = range > 0 ? range / (1 - std::abs(2 * lightness - 1)) : 0;
	float hue = 0;
	if (range > 0) {
		hue = most == r ? (g - b) / range : most == g ? (b - r) / range + 2 : (r - g) / range + 4;
	}
	hue = work.first ? 3 - hue : hue;
	lightness = work.second ? 1 - lightness : lightness;
	saturation = work.third ? 1 - saturation : saturation;
	const float chroma = saturation * std::min(lightness, 1 - lightness);
	// Each color stands two steps from the next on a circle of six.
	const auto level = [&](float center) {
		float d = std::fmod(hue - center, 6.0f);
		d = std::abs(d < -3 ? d + 6 : d > 3 ? d - 6 : d);
		return lightness + chroma * (2 * std::clamp(2 - d, 0.0f, 1.0f) - 1);
	};
	return {level(0), level(2), level(4), in.a};
}

PixelF invertYiq(const PixelF& in, const Work& work)
{
	// The matrix of the NTSC television standard, and its inverse.
	float y = 0.299f * in.r + 0.587f * in.g + 0.114f * in.b;
	float i = 0.595716f * in.r - 0.274453f * in.g - 0.321263f * in.b;
	float q = 0.211456f * in.r - 0.522591f * in.g + 0.311135f * in.b;
	y = work.first ? 1 - y : y;
	i = work.second ? -i : i;
	q = work.third ? -q : q;
	return {y + 0.9563f * i + 0.6210f * q, y - 0.2721f * i - 0.6474f * q, y - 1.1070f * i + 1.7046f * q, in.a};
}

class SmartyPants final : public FilterEffect {
protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "SmartyPants (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Inverts a channel of three color models";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		resolve::declareNoSpatialAwareness(effect);
	}
	void declare(ContextDescriptor& context) override
	{
		channel_ = context.params().addChoice("channel").label("Channel").option("RGB").option("Red").option("Green").option("Blue").option("HLS").option("Hue").option("Lightness").option("Saturation").option("YIQ").option("Luminance").option("In Phase Chrominance").option("Quadrature Chrominance").option("Alpha");
		blend_ = context.params().addPercent("blend").label("Blend with Original").hint("An inverted alpha does not blend.");
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const int channel = channel_.in(frame.snapshot);
		if (channel == Alpha) {
			return forEachPixel(frame, source, [&](PixelF in, int, int) {
				return PixelF{in.r, in.g, in.b, 1 - in.a};
			});
		}
		const auto blend = static_cast<float>(blend_.in(frame.snapshot));
		return forEachPixel(frame, source, [&](PixelF in, int, int) {
			const PixelF out = channel >= Yiq ? invertYiq(in, workOf(channel, Yiq)) : channel >= Hls ? invertHls(in, workOf(channel, Hls)) : invertRgb(in, workOf(channel, Rgb));
			return PixelF{std::lerp(out.r, in.r, blend), std::lerp(out.g, in.g, blend), std::lerp(out.b, in.b, blend), out.a};
		});
	}

private:
	ChoiceParam channel_;
	DoubleParam blend_;
};

void registerEffects()
{
	registerEffect<SmartyPants>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.smartypants.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
