// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// RandomFrameAccess: the picture of TemporalBlur, drawn without a kernel.
//
// Shows how a CPU render reads several frames. Adobe's hosts give a render only what `preRender` requested,
// so an effect cannot decide in the render which frame it reads.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>

using namespace ofxgrip::aegrip;

namespace {

class RandomFrameAccess final : public Effect {
	static constexpr LayerRequest kBefore{2};
	static constexpr LayerRequest kAfter{3};

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Random Frame Access (AEGrip)";
		descriptor.matchName = "BELI RandomFrameAccess N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Blends each frame with two others";
		descriptor.readsOtherTimes = true;
		descriptor.readsTransparentPixels = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		blend_ = params.floatSlider(1, "Blend").range(0, 1).defaultValue(0.5);
		interval_ = params.integerSlider(2, "Interval").range(0, 5).defaultValue(2);
	}
	Error preRender(PreRender& pre) const override
	{
		const RenderInfo& info = pre.info();
		const int interval = pre.value(interval_);
		const auto at = [&](int offset) { return HostTime::ofFrame(info.frame() + offset, info.frameRate).value_or(info.time); };
		pre.request(kInput, pre.requested());
		pre.request(kBefore, pre.requested(), at(-interval));
		pre.request(kAfter, pre.requested(), at(interval));
		pre.resultFrom(kInput);
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		// The frames lie over black in the order earlier, now, later, and each lets `blend` of what is under
		// it through.
		const auto blend = static_cast<float>(frame.value(blend_));
		const float now = (1 - blend) * blend;
		const float earlier = now * blend;
		const float later = 1 - blend;
		const FrameImage& before = frame.layer(kBefore);
		const FrameImage& after = frame.layer(kAfter);
		return frame.forEachPixel(kInput, [&](const PixelF& in, int x, int y) {
			const PixelF a = before.at(x, y).premultiplied();
			const PixelF b = in.premultiplied();
			const PixelF c = after.at(x, y).premultiplied();
			const auto mix = [&](float before, float current, float after) { return before * earlier + current * now + after * later; };
			return PixelF{mix(a.r, b.r, c.r), mix(a.g, b.g, c.g), mix(a.b, b.b, c.b), mix(a.a, b.a, c.a)}.straight();
		});
	}

private:
	FloatSliderParam blend_;
	IntegerSliderParam interval_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(RandomFrameAccess, "com.belisoful.ofxgrip.examples.aegrip.randomframeaccess.adapter")
