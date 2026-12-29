// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// TemporalBlur: blends each frame with an earlier and a later one.
//
// Shows a kernel that reads other frames of the layer. `preRender` requests them, and `KernelRun::layers`
// hands them to the textures the kernel's metadata names.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>

OFXGRIP_DECLARE_KERNEL(FramesKernel);

using namespace ofxgrip::aegrip;

namespace {

class TemporalBlur final : public Effect {
	static constexpr LayerRequest kBefore{2};
	static constexpr LayerRequest kAfter{3};

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Temporal Blur (AEGrip)";
		descriptor.matchName = "BELI TemporalBlur N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Blends each frame with an earlier and a later one";
		descriptor.readsOtherTimes = true;
		descriptor.rendersOnGpu = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		blend_ = params.floatSlider(1, "Blend").range(0, 1).defaultValue(0.5);
		interval_ = params.integerSlider(2, "Interval").range(0, 5).defaultValue(2);
	}
	Error preRender(PreRender& pre) const override
	{
		const RenderInfo& info = pre.info();
		const int interval = pre.value(interval_);
		const auto at = [&](int offset) { return HostTime::ofFrame(info.frame() + offset, info.frameRate).value_or(info.time); };
		pre.request(kInput, pre.requested());
		pre.request(kBefore, pre.requested(), at(-interval));
		pre.request(kAfter, pre.requested(), at(interval));
		pre.resultFrom(kInput);
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		return kernel_.run(frame, {.inputs = {{"blend", Value(frame.value(blend_))}}, .layers = {{"before", kBefore}, {"after", kAfter}}});
	}

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(FramesKernel), KernelAlpha::Premultiplied};
	FloatSliderParam blend_;
	IntegerSliderParam interval_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(TemporalBlur, "com.belisoful.ofxgrip.examples.aegrip.temporalblur.adapter")
