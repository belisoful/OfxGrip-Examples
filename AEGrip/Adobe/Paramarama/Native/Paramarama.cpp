// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Paramarama: has a control of every common kind, and sharpens by the first one.
//
// Shows how a native effect declares each type of parameter. The host draws every control. The others
// change nothing in the picture, so `evaluateOnChange` keeps the host from rendering for them.
#include "../../Convolutrix/NeighborSharpen.hpp"

#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

using namespace ofxgrip;

namespace {

class Paramarama final : public FilterEffect {
public:
	Error changed(const InstanceChangedArgs& change) override
	{
		return change.name == button_.name ? host().feedback().message(MessageKind::Message, "button", "The button was pressed.") : Error::none();
	}
	std::optional<ClipRegions> regionsOfInterest(const RegionArgs& args, const RenderSnapshot& snapshot) override { return neighbor_sharpen::regions(args, snapshot); }
	std::optional<Identical> identity(const IsIdentityArgs&, const RenderSnapshot& snapshot) override
	{
		return center(snapshot) == 1 ? std::optional<Identical>(Identical{}) : std::nullopt;
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Paramarama (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Has a control of every common kind";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	}
	void declare(ContextDescriptor& context) override
	{
		ParamSetDescriptor& params = context.params();
		amount_ = params.addInteger("integer").label("An Integer Slider").defaultValue(93).range(0, 100);
		params.addRGB("color").label("A Color").defaultValue({0.4, 0.5, 0.6}).evaluateOnChange(false);
		params.addDouble("float").label("A Float Slider").defaultValue(27.62).range(2.387, 987.653).digits(2).evaluateOnChange(false);
		params.addBoolean("checkbox").label("A Checkbox").hint("Pick me").evaluateOnChange(false);
		params.addDouble("angle").label("An Angle").doubleType(DoubleType::Angle).evaluateOnChange(false);
		params.addChoice("popup").label("A Popup").option("One").option("Two").option("Three").option("Four").option("Five").evaluateOnChange(false);
		params.addDouble3D("point").label("A 3D Point").evaluateOnChange(false);
		button_ = params.addPushButton("button").label("Press Me");
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		return forEachPixel(frame, [&source, weight = center(frame.snapshot)](int x, int y) { return neighbor_sharpen::at(source.view, x, y, weight); });
	}

private:
	/*! The strength has six steps above none. */
	float center(const RenderSnapshot& snapshot) const { return static_cast<float>(1 + amount_.in(snapshot) / 16); }

	IntegerParam amount_;
	ButtonParam button_;
};

void registerEffects()
{
	registerEffect<Paramarama>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.paramarama.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
