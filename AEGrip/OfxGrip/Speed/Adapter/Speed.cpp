// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Speed: plays its layer faster or slower, and blends the two nearest frames.
//
// Shows an effect that reads its layer at other times. `preRender` works out the two frames, requests
// them, and keeps what the render needs again.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameStage.hpp>

#include <algorithm>
#include <cmath>

using namespace ofxgrip::aegrip;

namespace {

class Speed final : public Effect {
	static constexpr LayerRequest kAfter{2};

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Speed (AEGrip)";
		descriptor.matchName = "BELI Speed N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.readsOtherTimes = true;
		descriptor.rendersOnGpu = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		speed_ = params.floatSlider(1, "Speed").range(-100, 100).slider(0, 4).defaultValue(1);
		anchor_ = params.floatSlider(2, "Anchor Frame").range(-1000000, 1000000).slider(0, 1000);
	}
	Error preRender(PreRender& pre) const override
	{
		const RenderInfo& info = pre.info();
		const double anchor = pre.value(anchor_);
		const double source = anchor + (info.time.frames(info.frameRate) - anchor) * pre.value(speed_);
		// A time a rounding error off a frame is on it.
		constexpr double kOnFrame = 1e-6;
		const double before = std::floor(source + kOnFrame);
		const double amount = std::max(source - before, 0.0);
		const auto at = [&](double frame) { return HostTime::ofFrame(std::llround(frame), info.frameRate).value_or(info.time); };
		pre.request(kInput, pre.requested(), at(before));
		if (amount > kOnFrame) {
			pre.request(kAfter, pre.requested(), at(before + 1));
		}
		pre.keep(Between{amount > kOnFrame ? amount : 0});
		pre.resultFrom(kInput);
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		const double amount = frame.kept<Between>().amount;
		// Without a second frame, the first one stands for it. The dissolve runs on the GPU too.
		return drawDissolve(frame, kInput, amount == 0 ? kInput : kAfter, amount);
	}

private:
	/*! How far the source time is from the first frame to the second. */
	struct Between {
		double amount{0};
	};
	FloatSliderParam speed_;
	FloatSliderParam anchor_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Speed, "com.belisoful.ofxgrip.examples.aegrip.speed.adapter")
