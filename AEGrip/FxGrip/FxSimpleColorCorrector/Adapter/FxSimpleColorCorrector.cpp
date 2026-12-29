// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxSimpleColorCorrector: multiplies the layer by a color picked on a wheel.
//
// Shows four features:
// - A parameter type of the effect's own, whose keyframes blend.
// - A control of the effect's own in the parameter's row.
// - Texts from a string table in the bundle.
// - Two buttons that move the time marker to the next or the previous layer with this effect.
#include "HueSaturation.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>
#include <ofxgrip/adapters/aegrip/features/Localization.hpp>
#include <ofxgrip/adapters/aegrip/SystemServices.hpp>
#include <ofxgrip/adapters/aegrip/ContentControl.hpp>
#include <ofxgrip/core/StringTable.hpp>

#include <cmath>
#include <memory>

OFXGRIP_DECLARE_KERNEL(ColorKernel);

using namespace ofxgrip::aegrip;
using namespace color_corrector;

namespace {

/*! An address in this bundle, which tells where its string tables are. */
const char kFile = 0;

/*! The hue and the saturation, as a project keeps them. */
struct HueSaturationValue {
	static constexpr std::uint16_t kVersion = 1;
	HueSaturation data;
	bool operator==(const HueSaturationValue&) const = default;
	void encode(ByteWriter& writer) const
	{
		writer.f64(data.hue);
		writer.f64(data.saturation);
	}
	static bool decode(ByteReader& reader, std::uint16_t, HueSaturationValue& out) { return reader.f64(out.data.hue) && reader.f64(out.data.saturation); }
	/*! The hue takes the shorter way around the wheel. */
	static HueSaturationValue interpolate(const HueSaturationValue& a, const HueSaturationValue& b, double t)
	{
		const double way = std::remainder(b.data.hue - a.data.hue, kTurn);
		const double hue = std::fmod(a.data.hue + way * t + kTurn, kTurn);
		return {{hue, std::lerp(a.data.saturation, b.data.saturation, t)}};
	}
	std::string toText() const { return data.toText(); }
	static bool fromText(std::string_view text, HueSaturationValue& out)
	{
		out.data = HueSaturation::fromText(text);
		return true;
	}
};

class FxSimpleColorCorrector final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "FxColorCorrector (AEGrip)";
		descriptor.matchName = "BELI FxSimpleColorCorrector N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Multiplies the image by a color picked on a color wheel";
		descriptor.everyPixelIndependent = true;
		descriptor.rendersOnGpu = true;
		if (std::optional<StringTable> texts = findStringTable(resourceBundleOf(pluginFileOf(&kFile)), preferredLanguages())) {
			descriptor.add<Localization>(std::move(*texts));
		}
	}
	void declareParams(ParamDeclarations& params) override
	{
		const auto side = static_cast<int>(kWheelSize);
		color_ = params.arbitrary<HueSaturationValue>(kHueSaturation, "Corrector::HueSaturation").control(side, side);
		value_ = params.floatSlider(kValue, "Corrector::Value").range(0, 1).defaultValue(1);
		next_ = params.button(kNextInstance, "").label("Corrector::NextInstance");
		previous_ = params.button(kPreviousInstance, "").label("Corrector::PreviousInstance");
	}
	Error paramChanged(ParamChange& change) const override
	{
		if (!change.is(next_) && !change.is(previous_)) {
			return Error::none();
		}
		const Result<std::vector<HostTime>> starts = change.effectStarts();
		if (!starts) {
			return starts.error();
		}
		const std::optional<HostTime> start = nearestStart(starts.value(), change.currentTime(), change.is(next_));
		return start ? change.movePlayhead(*start) : Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		return kernel_.run(frame, {{"color", Value(frame.value(color_).data.color(frame.value(value_)))}});
	}
	std::unique_ptr<EffectControl> createControl(ParameterId parameter, UiParameters& params) const override
	{
		if (parameter != color_.id) {
			return nullptr;
		}
		const auto wheel = std::make_shared<HueSaturationWheel>();
		wheel->onEdit = [&params, color = color_](const HueSaturation& picked, bool) { static_cast<void>(params.set(color, HueSaturationValue{picked})); };
		return std::make_unique<ContentControl>(params, wheel, [&params, color = color_, shown = wheel.get()] { shown->setValue(params.value(color).data); });
	}

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(ColorKernel), KernelAlpha::Premultiplied};
	ArbitraryParam<HueSaturationValue> color_;
	FloatSliderParam value_;
	ButtonParam next_;
	ButtonParam previous_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(FxSimpleColorCorrector, "com.belisoful.ofxgrip.examples.aegrip.fxsimplecolorcorrector.adapter")
