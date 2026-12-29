// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Soft Focus: a model that changes the layer.
//
// Shows the `Inference` feature: it lends the layer to the model, keeps the frames it made, and shows the
// layer as it is while a model loads.
#include "ExampleModels.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/features/Inference.hpp>
#include <ofxgrip/adapters/aegrip/SystemServices.hpp>

#include <memory>

using namespace ofxgrip::aegrip;

namespace {

class SoftFocus final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Soft Focus (AEGrip)";
		descriptor.matchName = "BELI SoftFocus N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		inference_ = &descriptor.add<Inference>(std::make_shared<SystemPaths>("org.belisoful.aegrip.examples.softfocus"));
	}
	void declareParams(ParamDeclarations& params) override { radius_ = params.floatSlider(1, "Radius").range(0, 100).slider(0, 50).defaultValue(8); }
	Error preRender(PreRender& pre) const override
	{
		Inference::request(pre, kInput, *model_);
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		// The model counts pixels, so a frame at a lower resolution gets a smaller radius.
		return inference_->render(frame, {.backend = model_, .source = kInput, .parameters = {{"radius", Value(frame.value(radius_) * frame.info().downsample.x)}}});
	}

private:
	std::shared_ptr<InferenceBackend> model_{std::make_shared<models::FunctionBackend>("example.soften", &models::soften)};
	const Inference* inference_{nullptr};
	FloatSliderParam radius_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(SoftFocus, "com.belisoful.ofxgrip.examples.aegrip.softfocus.adapter")
