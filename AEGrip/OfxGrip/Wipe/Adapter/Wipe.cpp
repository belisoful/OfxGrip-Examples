// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Wipe: an edge crosses the layer at an angle and shows another layer behind it.
//
// Shows Adobe's form of a transition: a slider for the completion, and a layer parameter. Without a second
// layer the first one wipes away. The blend works on premultiplied color, so a transparent side adds none.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace ofxgrip::aegrip;

namespace {

class Wipe final : public Effect {
	static constexpr LayerRequest kTo{2};

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Wipe (AEGrip)";
		descriptor.matchName = "BELI Wipe N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.readsTransparentPixels = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		completion_ = params.floatSlider(1, "Transition Completion").display(SliderDisplay::Percent);
		to_ = params.layer(2, "Next Layer");
		angle_ = params.angle(3, "Angle");
		softness_ = params.floatSlider(4, "Softness").range(0, 1).defaultValue(0.1);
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
		// Adobe's dial starts at the top and turns clockwise. At 0 the edge moves up.
		const double radians = frame.value(angle_) * std::numbers::pi / 180;
		const double dx = std::sin(radians);
		const double dy = -std::cos(radians);
		const double softness = std::max(frame.value(softness_), 1e-6);
		const double width = frame.info().layerWidth;
		const double height = frame.info().layerHeight;
		// The edge runs over the layer along the angle, from 0 to 1.
		const double low = std::min(dx, 0.0) + std::min(dy, 0.0);
		const double span = std::abs(dx) + std::abs(dy);
		const double edge = frame.value(completion_) / 100 * (1 + softness);
		const FrameImage& to = frame.layer(kTo);
		return frame.forEachPixel(kInput, [&](const PixelF& in, int x, int y) {
			const double along = ((x + 0.5) / width * dx + (y + 0.5) / height * dy - low) / span;
			const auto t = static_cast<float>(std::clamp((edge - along) / softness, 0.0, 1.0));
			const PixelF a = in.premultiplied();
			const PixelF b = to.at(x, y).premultiplied();
			return PixelF{a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t}.straight();
		});
	}

private:
	FloatSliderParam completion_;
	LayerParam to_;
	AngleParam angle_;
	FloatSliderParam softness_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Wipe, "com.belisoful.ofxgrip.examples.aegrip.wipe.adapter")
