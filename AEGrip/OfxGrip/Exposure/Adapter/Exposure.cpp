// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Exposure: a filter that brightens or darkens its source in stops.
//
// Shows an AEGrip effect with one function for a pixel. Adobe's frames hold straight color, so the gain
// needs no alpha. The mask and the mix of the OfxGrip version are the effect's Compositing Options in
// After Effects and its masks in Premiere Pro, so an AEGrip effect declares neither.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>

#include <cmath>

using namespace ofxgrip::aegrip;

namespace {

class Exposure final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Exposure (AEGrip)";
		descriptor.matchName = "BELI Exposure N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.everyPixelIndependent = true;
	}
	void declareParams(ParamDeclarations& params) override { stops_ = params.floatSlider(1, "Exposure").range(-20, 20).slider(-5, 5); }
	Error render(const RenderFrame& frame) const override
	{
		const auto gain = static_cast<float>(std::exp2(frame.value(stops_)));
		return frame.forEachPixel(kInput, [gain](const PixelF& in, int, int) { return PixelF{in.r * gain, in.g * gain, in.b * gain, in.a}; });
	}

private:
	FloatSliderParam stops_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Exposure, "com.belisoful.ofxgrip.examples.aegrip.exposure.adapter")
