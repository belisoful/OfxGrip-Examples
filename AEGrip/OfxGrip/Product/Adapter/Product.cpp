// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Product: what a plug-in for sale has around its picture. `ProductFeatures.hpp` says what.
#include "ProductFeatures.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>

#include <algorithm>
#include <cmath>

using namespace ofxgrip::aegrip;

namespace {

class Product final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Product (AEGrip)";
		descriptor.matchName = "BELI Product N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.version = {product::kVersion.major, product::kVersion.minor};
		descriptor.everyPixelIndependent = true;
		product::addFeatures(descriptor, "com.belisoful.ofxgrip.examples.aegrip.product.adapter");
	}
	void declareParams(ParamDeclarations& params) override
	{
		params.floatSlider(product::kOldGain, "Gain (Version 1)").range(0, 100).slider(0, 4).defaultValue(1).hidden();
		gain_ = params.floatSlider(product::kGain, "Gain").range(0, 100).slider(0, 4).defaultValue(1);
		clips_ = params.checkbox(product::kClips, "Clip to White");
	}
	Error render(const RenderFrame& frame) const override
	{
		const auto gain = static_cast<float>(frame.value(gain_));
		const float most = frame.value(clips_) ? 1.0f : INFINITY;
		return frame.forEachPixel(kInput, [&](const PixelF& in, int, int) {
			return PixelF{std::min(in.r * gain, most), std::min(in.g * gain, most), std::min(in.b * gain, most), in.a};
		});
	}

private:
	FloatSliderParam gain_;
	CheckboxParam clips_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Product, "com.belisoful.ofxgrip.examples.aegrip.product.adapter")
