// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Portable: moves the colors toward their average, and says which host runs it.
//
// Shows a button, a message, and the host's profile. An effect asks the profile for an ability
// (`capabilities`) or for a quirk (`has`), because the name of a host says little about what it can do.
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/ext/Resolve.hpp>

using namespace ofxgrip;

namespace {

class Portable final : public FilterEffect {
public:
	Error changed(const InstanceChangedArgs& change) override
	{
		return change.name == where_.name ? host().feedback().message(MessageKind::Message, "host", "This is " + host().profile().hostLabel + ".") : Error::none();
	}
	std::optional<Identical> identity(const IsIdentityArgs&, const RenderSnapshot& snapshot) override
	{
		return mix_.in(snapshot) == 0 ? std::optional<Identical>(Identical{}) : std::nullopt;
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Portable (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Moves the colors toward their average";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		resolve::declareNoSpatialAwareness(effect);
	}
	void declare(ContextDescriptor& context) override
	{
		mix_ = context.params().addDouble("mix").label("Mix Channels").hint("At 100 every pixel is gray. Above it the colors turn around.").defaultValue(10).range(0, 200);
		where_ = context.params().addPushButton("whichHost").label("Which Application?");
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const auto mix = static_cast<float>(mix_.in(frame.snapshot) / 100);
		return forEachPixel(frame, source, [&](PixelF pixel, int, int) {
			const float average = (pixel.r + pixel.g + pixel.b) / 3;
			const auto toward = [&](float c) { return average * mix + c * (1 - mix); };
			return PixelF{toward(pixel.r), toward(pixel.g), toward(pixel.b), pixel.a};
		});
	}

private:
	DoubleParam mix_;
	ButtonParam where_;
};

void registerEffects()
{
	registerEffect<Portable>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.portable.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
