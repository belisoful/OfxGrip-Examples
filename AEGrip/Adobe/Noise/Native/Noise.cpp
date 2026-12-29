// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Noise: adds a random brightness to each pixel.
//
// Shows a picture that changes from frame to frame with the same parameters (`frameVarying`), so the
// host does not keep one frame for all. A pixel's noise depends on its place and the frame alone:
// tiles, threads, and a second render of the frame agree.
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

#include <cmath>
#include <cstdint>

using namespace ofxgrip;

namespace {

class Noise final : public FilterEffect {
public:
	std::optional<Identical> identity(const IsIdentityArgs&, const RenderSnapshot& snapshot) override
	{
		return amount_.in(snapshot) == 0 ? std::optional<Identical>(Identical{}) : std::nullopt;
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Noise (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Adds a random brightness to each pixel";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		effect.frameVarying = true;
	}
	void declare(ContextDescriptor& context) override
	{
		amount_ = context.params().addDouble("amount").label("Noise").hint("In percent").defaultValue(10).range(0, 1000).displayRange(0, 100);
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const auto strength = static_cast<float>(amount_.in(frame.snapshot) / 100);
		const auto seed = static_cast<std::uint32_t>(std::llround(frame.args.time));
		// The noise counts from the picture's upper left corner, as the AEGrip form does.
		const RectI& whole = source.view.desc.regionOfDefinition;
		return forEachPixel(frame, source, [&](PixelF in, int x, int y) {
			const float light = random(static_cast<std::uint32_t>(x - whole.x1), static_cast<std::uint32_t>(whole.y2 - 1 - y), seed) * strength;
			return PixelF{in.r + light, in.g + light, in.b + light, in.a};
		});
	}

private:
	/*! A number from 0 to 1. */
	static float random(std::uint32_t x, std::uint32_t y, std::uint32_t seed) noexcept
	{
		std::uint32_t h = (x * 0x9E3779B1u) ^ (y * 0x85EBCA77u) ^ (seed * 0xC2B2AE3Du);
		h = (h ^ (h >> 15)) * 0x2C1B3C6Du;
		h = (h ^ (h >> 12)) * 0x297A2D39u;
		return static_cast<float>(h ^ (h >> 15)) / 4294967296.0f;
	}

	DoubleParam amount_;
};

void registerEffects()
{
	registerEffect<Noise>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.noise.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
