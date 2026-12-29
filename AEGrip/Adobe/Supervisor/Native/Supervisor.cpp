// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Supervisor: a menu sets a color, a button sets a slider, and a mode hides the controls that only an
// advanced user needs.
//
// Shows changes that follow a change (`changed`) as one undo step, and controls that come and go
// (`Visibility`). Each mode has a flavor menu of its own, and the rules show the one that fits. Resolve and
// other hosts keep a menu's first entries, so one menu with changing rows would show the wrong names there.
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/ext/Resolve.hpp>
#include <ofxgrip/ofx/features/Visibility.hpp>

#include <algorithm>
#include <vector>

using namespace ofxgrip;

namespace {

struct Flavor {
	const char* name;
	RGB color;
};

/*! The flavors of a mode. */
const std::vector<Flavor>& flavors(bool advanced)
{
	static const std::vector<Flavor> kBasic{{"Chocolate", {0.35, 0.2, 0.1}}, {"Strawberry", {0.9, 0.35, 0.45}}, {"Sherbet", {1, 0.65, 0.3}}};
	static const std::vector<Flavor> kAdvanced{{"Pistachio", {0.6, 0.8, 0.45}}, {"Blueberry", {0.3, 0.35, 0.7}}, {"Licorice", {0.1, 0.08, 0.1}}, {"Lemon", {1, 0.95, 0.4}}};
	return advanced ? kAdvanced : kBasic;
}

class Supervisor final : public FilterEffect {
public:
	Error changed(const InstanceChangedArgs& change) override
	{
		if (change.reason != ChangeReason::UserEdited) {
			return Error::none();
		}
		if (change.name == setsAmount_.name) {
			return params().set(amount_, 50);
		}
		const bool advanced = params().get(mode_) != 0;
		const ChoiceParam& flavor = advanced ? advancedFlavor_ : basicFlavor_;
		if (change.name != mode_.name && change.name != flavor.name) {
			return Error::none();
		}
		const ParamSet::Edit undo(params(), "Flavor");
		if (change.name == mode_.name) {
			// Each mode starts with its first flavor.
			if (Error e = params().set(flavor, 0)) {
				return e;
			}
		}
		const std::vector<Flavor>& all = flavors(advanced);
		const int row = std::clamp(params().get(flavor), 0, static_cast<int>(all.size()) - 1);
		return params().set(color_, all[static_cast<std::size_t>(row)].color);
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Supervisor (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Controls that set and hide each other";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		resolve::declareNoSpatialAwareness(effect);
	}
	void declare(ContextDescriptor& context) override
	{
		ParamSetDescriptor& controls = context.params();
		mode_ = controls.addChoice("mode").label("Mode").option("Basic").option("Advanced").animates(false);
		const auto menu = [&controls](const char* name, bool advanced) {
			ChoiceBuilder choice = controls.addChoice(name).label("Flavor").animates(false).evaluateOnChange(false);
			for (const Flavor& flavor : flavors(advanced)) {
				choice.option(flavor.name);
			}
			return ChoiceParam(choice);
		};
		basicFlavor_ = menu("basicFlavor", false);
		advancedFlavor_ = menu("advancedFlavor", true);
		color_ = controls.addRGB("color").label("Color").defaultValue(flavors(false).front().color);
		amount_ = controls.addDouble("amount").label("Amount").defaultValue(28).range(0, 100).evaluateOnChange(false);
		setsAmount_ = controls.addPushButton("setAmount").label("Set the Amount to 50%");
		const std::string advanced = "mode == 'Advanced'";
		context.add<Visibility>(std::vector<VisibilityRule>{
			{"basicFlavor", "mode == 'Basic'", ""},
			{"advancedFlavor", advanced, ""},
			{"color", advanced, ""},
			{"amount", advanced, ""},
			{"setAmount", advanced, ""},
		});
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const RGB color = color_.in(frame.snapshot);
		return forEachPixel(frame, source, [&](PixelF in, int, int) {
			return PixelF{(in.r + static_cast<float>(color.r)) / 2, (in.g + static_cast<float>(color.g)) / 2, (in.b + static_cast<float>(color.b)) / 2, 1};
		});
	}

private:
	ChoiceParam mode_;
	ChoiceParam basicFlavor_;
	ChoiceParam advancedFlavor_;
	RGBParam color_;
	DoubleParam amount_;
	ButtonParam setsAmount_;
};

void registerEffects()
{
	registerEffect<Supervisor>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.supervisor.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
