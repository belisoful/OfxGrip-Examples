// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Vignette: darkens the corners of its source with a Slang kernel.
//
// Shows an AEGrip effect with a kernel. The effect declares the parameters the way Adobe shows them and
// hands the kernel their values by key. One call renders on the CPU and the GPU.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>

OFXGRIP_DECLARE_KERNEL(VignetteKernel);

using namespace ofxgrip::aegrip;

namespace {

class Vignette final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Vignette (AEGrip)";
		descriptor.matchName = "BELI Vignette N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.rendersOnGpu = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		amount_ = params.floatSlider(1, "Amount").range(0, 1).defaultValue(0.5);
		params.topic(2, 5, "Shape", [&] {
			radius_ = params.floatSlider(3, "Radius").range(0, 2).slider(0, 1).defaultValue(0.5);
			softness_ = params.floatSlider(4, "Softness").range(0, 2).slider(0, 1).defaultValue(0.5);
		});
	}
	Error render(const RenderFrame& frame) const override
	{
		return kernel_.run(frame, {{"amount", Value(frame.value(amount_))}, {"radius", Value(frame.value(radius_))}, {"softness", Value(frame.value(softness_))}});
	}

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(VignetteKernel)};
	FloatSliderParam amount_;
	FloatSliderParam radius_;
	FloatSliderParam softness_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Vignette, "com.belisoful.ofxgrip.examples.aegrip.vignette.adapter")
