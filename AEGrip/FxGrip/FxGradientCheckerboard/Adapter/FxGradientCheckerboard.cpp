// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxGradientCheckerboard: draws a checkerboard in two colors, or in a color and a gradient.
//
// Shows a gradient as a parameter. Adobe has no gradient control, so the parameter holds a value of the
// framework's and draws an editor into its row. The kernel samples the gradient as a picture.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/EncodedValue.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>
#include <ofxgrip/adapters/aegrip/features/Visibility.hpp>
#include <ofxgrip/adapters/aegrip/ValueControls.hpp>
#include <ofxgrip/core/Gradient.hpp>

#include <memory>

OFXGRIP_DECLARE_KERNEL(CheckerKernel);

using namespace ofxgrip::aegrip;

namespace {

class FxGradientCheckerboard final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "FxGradientChecker (AEGrip)";
		descriptor.matchName = "BELI FxGradientCheckerboard N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Draws a checkerboard in two colors, or in a color and a gradient";
		descriptor.readsTransparentPixels = true;
		descriptor.rendersOnGpu = true;
		descriptor.add<Visibility>(std::vector<VisibilityRule>{{3, "", "!useGradient"}, {6, "", "!useGradient"}, {4, "", "useGradient"}});
	}
	void declareParams(ParamDeclarations& params) override
	{
		cell_ = params.floatSlider(1, "Cell Size").range(1, 1000).defaultValue(80);
		color1_ = params.color(2, "Color 1").defaultValue(RGB{1, 0, 0});
		opacity1_ = params.floatSlider(7, "Color 1 Opacity").defaultValue(100).display(SliderDisplay::Percent);
		usesGradient_ = params.checkbox(5, "Use Gradient for Color 2").key("useGradient");
		color2_ = params.color(3, "Color 2").defaultValue(RGB{1, 1, 1});
		opacity2_ = params.floatSlider(6, "Color 2 Opacity").defaultValue(100).display(SliderDisplay::Percent);
		gradient_ = params.arbitrary<GradientValue>(4, "Gradient").defaultValue(GradientValue{GradientData::blackToWhite()}).control(static_cast<int>(kGradientRow.width), static_cast<int>(kGradientRow.height));
	}
	Error preRender(PreRender& pre) const override
	{
		pre.setResult(pre.info().layerRect(), pre.info().layerRect());
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		const auto color = [&frame](ColorParam param, FloatSliderParam opacity) {
			const RGB rgb = frame.value(param);
			return Value(RGBA{rgb.r, rgb.g, rgb.b, frame.value(opacity) / 100});
		};
		return kernel_.run(frame, {
			.inputs = {{"checkerSize", Value(frame.value(cell_))}, {"color1", color(color1_, opacity1_)}, {"color2", color(color2_, opacity2_)}, {"useGradient", Value(frame.value(usesGradient_))}},
			.sources = {},
			.pictures = {{"gradient", std::make_shared<const ImageBuffer>(gradientImage(frame.value(gradient_).data))}},
		});
	}
	std::unique_ptr<EffectControl> createControl(ParameterId id, UiParameters& params) const override
	{
		return id == gradient_.id ? makeGradientControl(params, access(params, gradient_)) : nullptr;
	}

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(CheckerKernel), KernelAlpha::Premultiplied};
	FloatSliderParam cell_;
	ColorParam color1_;
	FloatSliderParam opacity1_;
	CheckboxParam usesGradient_;
	ColorParam color2_;
	FloatSliderParam opacity2_;
	ArbitraryParam<GradientValue> gradient_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(FxGradientCheckerboard, "com.belisoful.ofxgrip.examples.aegrip.fxgradientcheckerboard.adapter")
