// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxTemporalBlur: adds a frame, a later one, and an earlier one.
//
// Shows a kernel that reads other frames. `preRender` requests them at their times, and the kernel gets
// them by the names of its metadata.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>

OFXGRIP_DECLARE_KERNEL(TemporalKernel);

using namespace ofxgrip::aegrip;

namespace {

class FxTemporalBlur final : public Effect {
	static constexpr LayerRequest kNext{2};
	static constexpr LayerRequest kPrevious{3};

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "FxTemporalBlur (AEGrip)";
		descriptor.matchName = "BELI FxTemporalBlur N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Blends three frames";
		descriptor.readsOtherTimes = true;
		descriptor.rendersOnGpu = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		width_ = params.integerSlider(1, "Temporal Width (frames)").range(1, 1000).slider(1, 100).defaultValue(1);
	}
	Error preRender(PreRender& pre) const override
	{
		const RenderInfo& info = pre.info();
		const int width = pre.value(width_);
		const auto at = [&](int offset) { return HostTime::ofFrame(info.frame() + offset, info.frameRate).value_or(info.time); };
		pre.request(kInput, pre.requested());
		pre.request(kNext, pre.requested(), at(width));
		pre.request(kPrevious, pre.requested(), at(-width));
		pre.resultFrom(kInput);
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		return kernel_.run(frame, {.layers = {{"nextFrame", kNext}, {"previousFrame", kPrevious}}});
	}

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(TemporalKernel), KernelAlpha::Premultiplied};
	IntegerSliderParam width_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(FxTemporalBlur, "com.belisoful.ofxgrip.examples.aegrip.fxtemporalblur.adapter")
