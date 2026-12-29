// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxBrightness as an effect of AEGrip's own interface. The effect declares the slider and hands the kernel its value.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>

OFXGRIP_DECLARE_KERNEL(BrightnessKernel);

using namespace ofxgrip::aegrip;

namespace {

class FxBrightness final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "FxBrightness (AEGrip)";
		descriptor.matchName = "BELI FxBrightness N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Sets the brightness\nof your footage.";
		descriptor.everyPixelIndependent = true;
		descriptor.rendersOnGpu = true;
	}
	void declareParams(ParamDeclarations& params) override { brightness_ = params.floatSlider(1, "Brightness").range(0, 100).slider(0, 5).defaultValue(1); }
	Error render(const RenderFrame& frame) const override { return kernel_.run(frame, {{"brightness", Value(frame.value(brightness_))}}); }

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(BrightnessKernel)};
	FloatSliderParam brightness_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(FxBrightness, "com.belisoful.ofxgrip.examples.aegrip.fxbrightness.adapter")
