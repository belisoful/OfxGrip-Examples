// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// VectorScale: scales the vectors of a motion pass, for an image that was resized.
//
// Shows data in place of color. The layer holds a motion pass, with the horizontal motion in red and the
// vertical one in green. Adobe has no planes beside the color, so the pass is a layer of its own. The
// vectors stay as they are where the layer is transparent, because AEGrip hands over straight color.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>

#include <cmath>

using namespace ofxgrip::aegrip;

namespace {

class VectorScale final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Vector Scale (AEGrip)";
		descriptor.matchName = "BELI VectorScale N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.readsTransparentPixels = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		scaleX_ = params.floatSlider(1, "Scale X").range(-100, 100).slider(0, 4).defaultValue(1);
		scaleY_ = params.floatSlider(2, "Scale Y").range(-100, 100).slider(0, 4).defaultValue(1);
		showMotion_ = params.checkbox(3, "Show Motion");
	}
	Error render(const RenderFrame& frame) const override
	{
		const auto sx = static_cast<float>(frame.value(scaleX_));
		const auto sy = static_cast<float>(frame.value(scaleY_));
		// The length of the motion as a gray, 1 for 100 pixels.
		const bool shows = frame.value(showMotion_);
		return frame.forEachPixel(kInput, [&](const PixelF& in, int, int) {
			const float x = in.r * sx;
			const float y = in.g * sy;
			const float length = std::hypot(x, y) / 100;
			return shows ? PixelF{length, length, length, 1} : PixelF{x, y, in.b, in.a};
		});
	}

private:
	FloatSliderParam scaleX_;
	FloatSliderParam scaleY_;
	CheckboxParam showMotion_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(VectorScale, "com.belisoful.ofxgrip.examples.aegrip.vectorscale.adapter")
