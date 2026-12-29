// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxBrightnessAnalysis: gives every frame the same brightness.
//
// Shows the `Analysis` feature. A button measures every frame of the layer, and After Effects shows the
// progress. The render reads the record of its own frame. Adobe lends an effect the frames of its own layer
// alone, so the image well of FxGrip's version is left out. Premiere Pro lends none.
#include "FrameBrightness.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>
#include <ofxgrip/adapters/aegrip/features/Analysis.hpp>
#include <ofxgrip/adapters/aegrip/SystemServices.hpp>

#include <memory>

OFXGRIP_DECLARE_KERNEL(EqualizeKernel);

using namespace ofxgrip::aegrip;

namespace {

/*! Keeps the mean luminance of each frame. */
class BrightnessPass final : public AnalysisPass {
public:
	Error analyze(const ImageView& frame, Time, long, Bytes& record, bool& store) override
	{
		record = brightnessRecord(frame);
		store = true;
		return Error::none();
	}
};

class FxBrightnessAnalysis final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "FxBrightnessAnalysis (AEGrip)";
		descriptor.matchName = "BELI FxBrightnessAnalysis N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Gives every frame the same brightness";
		descriptor.variesOverTime = true;
		descriptor.rendersOnGpu = true;
		analysis_ = &descriptor.add<Analysis>(std::make_shared<SystemPaths>("org.belisoful.aegrip.examples.fxbrightnessanalysis"));
	}
	void declareParams(ParamDeclarations& params) override
	{
		brightness_ = params.floatSlider(1, "Desired Brightness").range(0, 10).slider(0, 1).defaultValue(0.5);
		start_ = params.button(2, "Analysis").label("Start Analysis");
		backwards_ = params.checkbox(3, "Backwards Analysis");
	}
	Error paramChanged(ParamChange& change) const override
	{
		if (!change.is(start_)) {
			return Error::none();
		}
		BrightnessPass pass;
		return analysis_->run(change, {.backward = change.value(backwards_)}, pass).error;
	}
	Error preRender(PreRender& pre) const override
	{
		const std::shared_ptr<const FrameData> records = analysis_->records(pre.value(kInstanceState));
		const auto frame = static_cast<long>(pre.info().frame());
		pre.keep(Gain{brightnessGain(records ? records->at(frame) : std::nullopt, pre.value(brightness_))});
		pre.request(kInput, pre.requested());
		pre.resultFrom(kInput);
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		return kernel_.run(frame, {{"gain", Value(frame.kept<Gain>().value)}, {"weights", Value(brightnessWeights())}});
	}

private:
	struct Gain {
		double value{1};
	};
	FrameKernel kernel_{OFXGRIP_KERNEL(EqualizeKernel), KernelAlpha::Premultiplied};
	const Analysis* analysis_{nullptr};
	FloatSliderParam brightness_;
	ButtonParam start_;
	CheckboxParam backwards_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(FxBrightnessAnalysis, "com.belisoful.ofxgrip.examples.aegrip.fxbrightnessanalysis.adapter")
