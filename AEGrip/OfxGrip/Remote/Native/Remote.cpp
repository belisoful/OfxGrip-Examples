// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Remote: a tint that a companion app sets while the host runs.
//
// Shows the `Channel` feature. The instances and the companion share a folder. A companion leaves a property
// list with the tint, for one instance or for all of them. A message waits for the next change of the
// instance. A click on the button is such a change, and so is the companion's nudge.
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/features/Channel.hpp>

using namespace ofxgrip;

namespace {

class Remote final : public FilterEffect {
public:
	Error changed(const InstanceChangedArgs& change) override
	{
		if (!change.isClip && change.name == ask_.name) {
			return host().feedback().message(MessageKind::Message, "", channel_->statusText());
		}
		return Error::none();
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Remote (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
	}
	void declare(ContextDescriptor& context) override
	{
		tint_ = context.params().addRGB("tint").label("Tint").defaultValue({1, 1, 1});
		ask_ = context.params().addPushButton("ask").label("Ask the Companion");
		channel_ = &context.add<Channel>([this](ImageEffect&, const ChannelMessage& message) { return take(message); }, ChannelOptions{.version = "1.0.0"});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const RGB tint = tint_.in(frame.snapshot);
		return forEachPixel(frame, source, [&](PixelF in, int, int) {
			return PixelF{in.r * static_cast<float>(tint.r), in.g * static_cast<float>(tint.g), in.b * static_cast<float>(tint.b), in.a};
		});
	}

private:
	/*! Takes `tint`, an array of three numbers, from a message. */
	Error take(const ChannelMessage& message)
	{
		const PlistValue* found = message.payload.get("tint");
		const PlistArray* tint = found != nullptr ? found->tryAs<PlistArray>() : nullptr;
		if (tint == nullptr || tint->size() != 3) {
			return Error::make(ErrorCode::Format, "The message has no tint").with("message", message.id);
		}
		return params().set(tint_, RGB{(*tint)[0].toDouble(1), (*tint)[1].toDouble(1), (*tint)[2].toDouble(1)});
	}

	RGBParam tint_;
	ParamHandle ask_;
	Channel* channel_{nullptr};
};

void registerEffects()
{
	registerEffect<Remote>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.remote.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
