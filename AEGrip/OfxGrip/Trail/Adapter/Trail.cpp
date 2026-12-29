// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Trail: averages the frames a shutter sees, in the channels the user picks.
//
// Shows a number of requests that depends on a parameter. Each frame gets a request of its own, and the
// render reads them all. The average is made of premultiplied color.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>

#include <algorithm>
#include <cmath>

using namespace ofxgrip::aegrip;

namespace {

class Trail final : public Effect {
	/*! The first of the shutter's frames. `kInput` is the frame itself, for the channels that are off. */
	static constexpr int kFirstSample = 10;
	static constexpr int kMostSamples = 64;

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Trail (AEGrip)";
		descriptor.matchName = "BELI Trail N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.readsOtherTimes = true;
		descriptor.readsTransparentPixels = true;
		descriptor.updatesParameterUI = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		shutter_ = params.floatSlider(1, "Shutter").range(0, 100).slider(0, 2).defaultValue(4);
		phase_ = params.popup(2, "Shutter Phase", {{"centered", "Centered"}, {"start", "Start"}, {"end", "End"}, {"custom", "Custom"}}).notifies();
		offset_ = params.floatSlider(3, "Shutter Offset").range(-100, 100).slider(-1, 1);
		samples_ = params.integerSlider(4, "Shutter Samples").range(1, kMostSamples).defaultValue(4);
		red_ = params.checkbox(5, "Red").defaultValue(true);
		green_ = params.checkbox(6, "Green").defaultValue(true);
		blue_ = params.checkbox(7, "Blue").defaultValue(true);
		alpha_ = params.checkbox(8, "Alpha").defaultValue(true);
	}
	Error updateParamsUI(ParamAppearance& params, const Instance&) const override
	{
		return params.setEnabled(offset_, params.entry(phase_) == "custom");
	}
	Error preRender(PreRender& pre) const override
	{
		const RenderInfo& info = pre.info();
		const double open = std::max(pre.value(shutter_), 0.0);
		const std::string& phase = pre.entry(phase_);
		const double starts = phase == "start" ? 0 : phase == "end" ? -open : phase == "custom" ? pre.value(offset_) : -open / 2;
		const int count = open > 0 ? pre.value(samples_) : 1;
		pre.request(kInput, pre.requested());
		for (int i = 0; i < count; ++i) {
			const double frame = info.time.frames(info.frameRate) + (open > 0 ? starts + open * (i + 0.5) / count : 0);
			pre.request({kFirstSample + i}, pre.requested(), HostTime::ofFrame(std::llround(frame), info.frameRate).value_or(info.time));
		}
		pre.keep(Samples{count});
		pre.resultFrom(kInput);
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		const int count = frame.kept<Samples>().count;
		const bool red = frame.value(red_);
		const bool green = frame.value(green_);
		const bool blue = frame.value(blue_);
		const bool alpha = frame.value(alpha_);
		return frame.forEachPixel(kInput, [&](const PixelF& in, int x, int y) {
			PixelF sum;
			for (int i = 0; i < count; ++i) {
				const PixelF color = frame.layer({kFirstSample + i}).at(x, y).premultiplied();
				sum = {sum.r + color.r, sum.g + color.g, sum.b + color.b, sum.a + color.a};
			}
			const auto n = static_cast<float>(count);
			const PixelF out = PixelF{sum.r / n, sum.g / n, sum.b / n, sum.a / n}.straight();
			return PixelF{red ? out.r : in.r, green ? out.g : in.g, blue ? out.b : in.b, alpha ? out.a : in.a};
		});
	}

private:
	struct Samples {
		int count{1};
	};
	FloatSliderParam shutter_;
	PopupParam phase_;
	FloatSliderParam offset_;
	IntegerSliderParam samples_;
	CheckboxParam red_;
	CheckboxParam green_;
	CheckboxParam blue_;
	CheckboxParam alpha_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Trail, "com.belisoful.ofxgrip.examples.aegrip.trail.adapter")
