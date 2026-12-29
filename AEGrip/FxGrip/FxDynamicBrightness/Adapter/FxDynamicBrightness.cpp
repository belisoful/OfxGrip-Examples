// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxDynamicBrightness: a brightness with a menu that animates it over the layer.
//
// Shows a change that writes keyframes (`ParamChange::setKeys`). Premiere Pro takes none from an effect, and the
// effect tells the user so there.
#include "BrightnessPresets.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>

#include <cmath>
#include <utility>
#include <vector>

OFXGRIP_DECLARE_KERNEL(PresetKernel);

using namespace ofxgrip::aegrip;

namespace {

class FxDynamicBrightness final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "FxDynamicBrightness (AEGrip)";
		descriptor.matchName = "BELI FxDynamicBrightness N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "A brightness filter with animated presets";
		descriptor.rendersOnGpu = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		brightness_ = params.floatSlider(1, "Brightness").range(0, 100).slider(0, 10).defaultValue(1);
		preset_ = params.popup(2, "Presets", {{"custom", "Custom"}, {"fadeOut", "Fade to Black"}, {"fadeIn", "Fade from Black"}, {"dipBlack", "Dip to Black"}, {"dipWhite", "Dip to White"}}).notAnimated().notifies();
	}
	Error paramChanged(ParamChange& change) const override
	{
		if (!change.is(preset_)) {
			return Error::none();
		}
		const Rational rate = change.frameRate();
		const double last = std::round(change.duration().frames(rate)) - 1;
		const std::span<const double> levels = brightnessPreset(change.value(preset_) - 1);
		std::vector<std::pair<HostTime, double>> keys;
		for (std::size_t i = 0; i < levels.size(); ++i) {
			const double place = last * static_cast<double>(i) / static_cast<double>(levels.size() - 1);
			keys.emplace_back(HostTime::ofFrame(std::llround(place), rate).value_or(HostTime()), levels[i]);
		}
		if (Error error = change.setKeys(brightness_, keys)) {
			return error;
		}
		return keys.empty() ? change.set(brightness_, 1) : Error::none();
	}
	Error render(const RenderFrame& frame) const override { return kernel_.run(frame, {{"brightness", Value(frame.value(brightness_))}}); }

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(PresetKernel), KernelAlpha::Premultiplied};
	FloatSliderParam brightness_;
	PopupParam preset_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(FxDynamicBrightness, "com.belisoful.ofxgrip.examples.aegrip.fxdynamicbrightness.adapter")
