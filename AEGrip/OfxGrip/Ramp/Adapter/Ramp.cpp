// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Ramp: blends two colors from the bottom of its layer to the top.
//
// Shows an effect that reads no layer. It states its output in `preRender` and requests nothing. Adobe's
// color control has no alpha, so each color has a slider for its opacity. The layer gives the size.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>

#include <algorithm>
#include <span>

using namespace ofxgrip::aegrip;

namespace {

class Ramp final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Ramp (AEGrip)";
		descriptor.matchName = "BELI Ramp N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		// The ramp shows where the layer is transparent.
		descriptor.readsTransparentPixels = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		bottom_ = params.color(1, "Bottom").defaultValue(RGB{0, 0, 0});
		bottomOpacity_ = params.floatSlider(2, "Bottom Opacity").defaultValue(100).display(SliderDisplay::Percent);
		top_ = params.color(3, "Top").defaultValue(RGB{1, 1, 1});
		topOpacity_ = params.floatSlider(4, "Top Opacity").defaultValue(100).display(SliderDisplay::Percent);
	}
	Error preRender(PreRender& pre) const override
	{
		pre.setResult(pre.info().layerRect(), pre.info().layerRect());
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		const RGB from = frame.value(bottom_);
		const RGB to = frame.value(top_);
		const double fromAlpha = frame.value(bottomOpacity_) / 100;
		const double toAlpha = frame.value(topOpacity_) / 100;
		const double height = frame.info().layerHeight;
		return frame.forEachRow([&](int, int y, std::span<PixelF> row) {
			const double t = 1 - (y + 0.5) / height;
			const auto mix = [t](double a, double b) { return static_cast<float>(a + (b - a) * t); };
			const PixelF color{mix(from.r, to.r), mix(from.g, to.g), mix(from.b, to.b), mix(fromAlpha, toAlpha)};
			std::fill(row.begin(), row.end(), color);
		});
	}

private:
	ColorParam bottom_;
	FloatSliderParam bottomOpacity_;
	ColorParam top_;
	FloatSliderParam topOpacity_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Ramp, "com.belisoful.ofxgrip.examples.aegrip.ramp.adapter")
