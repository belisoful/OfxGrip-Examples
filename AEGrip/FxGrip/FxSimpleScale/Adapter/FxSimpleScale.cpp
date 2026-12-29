// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxSimpleScale: scales the layer about its center.
//
// Shows a kernel in an effect that moves pixels. `requestTransformed` names the part of the layer the
// kernel reads and states the size of the output.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>
#include <ofxgrip/adapters/aegrip/FrameStage.hpp>

OFXGRIP_DECLARE_KERNEL(SimpleScaleKernel);

using namespace ofxgrip::aegrip;

namespace {

class FxSimpleScale final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "FxSimpleScale (AEGrip)";
		descriptor.matchName = "BELI FxSimpleScale N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Scales the image about its center";
		descriptor.expandsOutput = true;
		descriptor.rendersOnGpu = true;
	}
	void declareParams(ParamDeclarations& params) override { scale_ = params.floatSlider(1, "Scale").range(0.001, 100).slider(0.001, 10).defaultValue(1.5); }
	Error preRender(PreRender& pre) const override
	{
		const double scale = pre.value(scale_);
		return requestTransformed(pre, kInput, Transform2D::scaling({scale, scale}).about(center(pre.info())), ResampleFilter::Bilinear);
	}
	Error render(const RenderFrame& frame) const override
	{
		return kernel_.run(frame, {{"scale", Value(frame.value(scale_))}, {"center", Value(center(frame.info()))}});
	}

private:
	static Point2D center(const RenderInfo& info) { return {info.layerWidth / 2.0, info.layerHeight / 2.0}; }

	FrameKernel kernel_{OFXGRIP_KERNEL(SimpleScaleKernel), KernelAlpha::Premultiplied};
	FloatSliderParam scale_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(FxSimpleScale, "com.belisoful.ofxgrip.examples.aegrip.fxsimplescale.adapter")
