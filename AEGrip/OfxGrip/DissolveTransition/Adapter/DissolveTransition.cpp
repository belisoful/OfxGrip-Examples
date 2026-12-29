// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// DissolveTransition: a dissolve to another layer that can run faster than its transition.
//
// Shows `drawDissolve`, which blends two layers on the CPU or the GPU. A slider holds the completion, as in
// Adobe's own transitions.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameStage.hpp>

#include <algorithm>

using namespace ofxgrip::aegrip;

namespace {

class DissolveTransition final : public Effect {
	static constexpr LayerRequest kTo{2};

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Dissolve (AEGrip)";
		descriptor.matchName = "BELI DissolveTransition N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Dissolves from one layer to another";
		descriptor.readsTransparentPixels = true;
		descriptor.rendersOnGpu = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		completion_ = params.floatSlider(1, "Transition Completion").display(SliderDisplay::Percent);
		to_ = params.layer(2, "Next Layer");
		speed_ = params.floatSlider(3, "Dissolve Speed").range(1, 5).defaultValue(1);
	}
	Error preRender(PreRender& pre) const override
	{
		pre.request(kInput, pre.requested());
		pre.request(kTo, to_, pre.requested());
		pre.resultFrom(kInput);
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		return drawDissolve(frame, kInput, kTo, std::min(1.0, frame.value(completion_) / 100 * frame.value(speed_)));
	}

private:
	FloatSliderParam completion_;
	LayerParam to_;
	FloatSliderParam speed_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(DissolveTransition, "com.belisoful.ofxgrip.examples.aegrip.dissolvetransition.adapter")
