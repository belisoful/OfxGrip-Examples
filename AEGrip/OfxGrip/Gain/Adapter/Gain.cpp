// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Gain: scales the image, and each of its channels.
//
// Shows a kernel whose values the effect computes from its parameters, a rule that enables four sliders,
// and a drawing over the viewer. The kernel scales premultiplied color, so the frame states that form.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>
#include <ofxgrip/adapters/aegrip/features/Visibility.hpp>
#include <ofxgrip/adapters/aegrip/EffectControl.hpp>

#include <array>
#include <memory>
#include <vector>

OFXGRIP_DECLARE_KERNEL(ScaleKernel);

using namespace ofxgrip::aegrip;

namespace {

/*! A line, an ellipse, and a name at fixed places of the layer. */
class Drawing final : public EffectControl {
public:
	using EffectControl::EffectControl;
	void drawForeground(DrawKit& kit, const OverlayGeometry&) override
	{
		kit.setColor({1.0f, 0.3f, 0.3f, 1.0f});
		kit.lines({{0, 0}, {100, 100}});
		kit.ellipse({100, 100}, {200, 200});
		kit.text("Gain", {200, 200}, OverlayTextAlign::LeftBottom);
	}
};

class Gain final : public Effect {
	static constexpr ParameterId kFirstChannel = 4;

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Gain (AEGrip)";
		descriptor.matchName = "BELI Gain N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Scales the image, and each of its channels";
		descriptor.rendersOnGpu = true;
		descriptor.drawsOverlay = true;
		std::vector<VisibilityRule> rules;
		for (ParameterId id = kFirstChannel; id < kFirstChannel + 4; ++id) {
			rules.push_back({id, "", "scaleComponents"});
		}
		descriptor.add<Visibility>(rules);
	}
	void declareParams(ParamDeclarations& params) override
	{
		const auto slider = [&params](ParameterId id, const char* name) { return params.floatSlider(id, name).range(0, 10).defaultValue(1); };
		scale_ = slider(1, "Scale");
		params.topic(2, 8, "Components", [&] {
			perChannel_ = params.checkbox(3, "Scale Components").key("scaleComponents").defaultValue(true);
			constexpr std::array<const char*, 4> kNames{"Red", "Green", "Blue", "Alpha"};
			for (std::size_t c = 0; c < channels_.size(); ++c) {
				channels_[c] = slider(kFirstChannel + static_cast<ParameterId>(c), kNames[c]);
			}
		});
	}
	Error render(const RenderFrame& frame) const override
	{
		// The first slider scales the color. The alpha has only its own.
		const double all = frame.value(scale_);
		RGBA factors{all, all, all, 1};
		if (frame.value(perChannel_)) {
			factors = {all * frame.value(channels_[0]), all * frame.value(channels_[1]), all * frame.value(channels_[2]), frame.value(channels_[3])};
		}
		return kernel_.run(frame, {{"factors", Value(factors)}});
	}
	std::unique_ptr<EffectControl> createOverlay(UiParameters& params) const override { return std::make_unique<Drawing>(params); }

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(ScaleKernel), KernelAlpha::Premultiplied};
	FloatSliderParam scale_;
	CheckboxParam perChannel_;
	std::array<FloatSliderParam, 4> channels_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Gain, "com.belisoful.ofxgrip.examples.aegrip.gain.adapter")
