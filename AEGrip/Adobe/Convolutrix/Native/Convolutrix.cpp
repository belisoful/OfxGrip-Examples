// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Convolutrix: sharpens, and blends in a color.
//
// Shows an effect that reads the pixels around the one it draws: it names a larger region of its source
// (`regionsOfInterest`), so a tile has the neighbors it needs. The color controls are in a group that
// starts closed. OpenFX has no question for the files and fonts a project needs, which the AEGrip form answers.
#include "../NeighborSharpen.hpp"

#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

using namespace ofxgrip;

namespace {

class Convolutrix final : public FilterEffect {
public:
	std::optional<ClipRegions> regionsOfInterest(const RegionArgs& args, const RenderSnapshot& snapshot) override { return neighbor_sharpen::regions(args, snapshot); }
	/*! Without sharpness the effect does nothing, as the sample does. */
	std::optional<Identical> identity(const IsIdentityArgs&, const RenderSnapshot& snapshot) override
	{
		return amount_.in(snapshot) == 0 ? std::optional<Identical>(Identical{}) : std::nullopt;
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Convolutrix (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Sharpens, and blends in a color";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	}
	void declare(ContextDescriptor& context) override
	{
		ParamSetDescriptor& params = context.params();
		amount_ = params.addPercent("sharpness").label("Sharpness").defaultValue(0.5);
		const GroupParam group = params.addGroup("colorBlend").label("Color Blend").open(false);
		blend_ = params.addPercent("blend").label("Blend").defaultValue(0.5).parent(group);
		color_ = params.addRGB("color").label("Color").defaultValue({1, 0, 1}).parent(group);
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const auto amount = static_cast<float>(amount_.in(frame.snapshot));
		const auto blend = static_cast<float>(blend_.in(frame.snapshot));
		const RGB color = color_.in(frame.snapshot);
		const auto mix = [blend](float a, double b) { return a + (static_cast<float>(b) - a) * blend; };
		return forEachPixel(frame, [&](int x, int y) {
			const PixelF in = neighbor_sharpen::at(source.view, x, y, 1 + 4 * amount);
			// The color is opaque, so the alpha moves toward 1 with it.
			return PixelF{mix(in.r, color.r), mix(in.g, color.g), mix(in.b, color.b), mix(in.a, 1)};
		});
	}

private:
	DoubleParam amount_;
	DoubleParam blend_;
	RGBParam color_;
};

void registerEffects()
{
	registerEffect<Convolutrix>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.convolutrix.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
