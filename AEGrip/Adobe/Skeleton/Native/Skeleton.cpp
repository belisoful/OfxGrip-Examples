// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Skeleton: adds light to the color channels.
//
// Shows the least a native effect needs: a name, two parameters, and one function for a pixel. The
// `Unpremultiply` block takes the alpha out of the color before the function and puts it back after it.
// The color parameter does nothing, so it tells the host not to render again.
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/ext/Resolve.hpp>

using namespace ofxgrip;

namespace {

class Skeleton final : public FilterEffect {
public:
	std::optional<Identical> identity(const IsIdentityArgs&, const RenderSnapshot& snapshot) override
	{
		return gain_.in(snapshot) == 0 ? std::optional<Identical>(Identical{}) : std::nullopt;
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Skeleton (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Adds light to the color channels";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		resolve::declareNoSpatialAwareness(effect);
	}
	void declare(ContextDescriptor& context) override
	{
		gain_ = context.params().addDouble("gain").label("Gain").defaultValue(10).range(0, 100);
		context.params().addRGB("color").label("Color").defaultValue({0.5, 1, 1}).evaluateOnChange(false);
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const auto light = static_cast<float>(gain_.in(frame.snapshot) / 100);
		return forEachPixel(frame, source, [&](PixelF in, int, int) {
			return PixelF{in.r + light, in.g + light, in.b + light, in.a};
		});
	}

private:
	DoubleParam gain_;
};

void registerEffects()
{
	registerEffect<Skeleton>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.skeleton.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
