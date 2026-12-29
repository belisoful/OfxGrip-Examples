// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Clouds: a model that makes an image from values.
//
// Shows the `Inference` feature without a source. The effect covers its layer.
#include "ExampleModels.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/features/Inference.hpp>
#include <ofxgrip/adapters/aegrip/SystemServices.hpp>

#include <memory>

using namespace ofxgrip::aegrip;

namespace {

class Clouds final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Clouds (AEGrip)";
		descriptor.matchName = "BELI Clouds N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		inference_ = &descriptor.add<Inference>(std::make_shared<SystemPaths>("org.belisoful.aegrip.examples.clouds"));
	}
	void declareParams(ParamDeclarations& params) override
	{
		seed_ = params.integerSlider(1, "Seed").range(0, 32000).slider(0, 100);
		detail_ = params.floatSlider(2, "Detail").range(1, 64).slider(1, 20).defaultValue(6);
	}
	Error preRender(PreRender& pre) const override
	{
		Inference::dependsOn(pre, *model_);
		pre.setResult(pre.info().layerRect(), pre.info().layerRect());
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		return inference_->render(frame, {
			.backend = model_,
			.inputs = {{"seed", InferenceItem(Value(static_cast<double>(frame.value(seed_))))}, {"detail", InferenceItem(Value(frame.value(detail_)))}},
		});
	}

private:
	std::shared_ptr<InferenceBackend> model_{std::make_shared<models::FunctionBackend>("example.clouds", &models::makeClouds)};
	const Inference* inference_{nullptr};
	IntegerSliderParam seed_;
	FloatSliderParam detail_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Clouds, "com.belisoful.ofxgrip.examples.aegrip.clouds.adapter")
