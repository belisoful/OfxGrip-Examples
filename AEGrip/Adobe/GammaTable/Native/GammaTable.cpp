// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Gamma Table: corrects the gamma.
//
// Shows an effect that keeps nothing between frames, so a host may render any number of them at once
// (`ThreadSafety::FullySafe`, the default). At a gamma of 1 it names its source as the output, and the
// host does not render at all.
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/ext/Resolve.hpp>

#include <algorithm>
#include <cmath>

using namespace ofxgrip;

namespace {

class GammaTable final : public FilterEffect {
public:
	std::optional<Identical> identity(const IsIdentityArgs&, const RenderSnapshot& snapshot) override
	{
		return gamma_.in(snapshot, 1) == 1 ? std::optional<Identical>(Identical{}) : std::nullopt;
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Gamma Table (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Corrects the gamma";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		resolve::declareNoSpatialAwareness(effect);
	}
	void declare(ContextDescriptor& context) override
	{
		gamma_ = context.params().addDouble("gamma").label("Gamma").defaultValue(1).range(0, 2).increment(0.01).digits(2);
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		// A gamma of 0 leaves white alone.
		const auto power = static_cast<float>(1 / std::max(gamma_.in(frame.snapshot, 1), 1e-6));
		const auto correct = [power](float c) { return c > 0 ? std::pow(c, power) : 0.0f; };
		return forEachPixel(frame, source, [&](PixelF in, int, int) {
			return PixelF{correct(in.r), correct(in.g), correct(in.b), in.a};
		});
	}

private:
	DoubleParam gamma_;
};

void registerEffects()
{
	registerEffect<GammaTable>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.gammatable.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
