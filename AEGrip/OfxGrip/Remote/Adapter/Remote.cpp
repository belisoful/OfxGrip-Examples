// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Remote: a tint that a companion app sets while the host runs.
//
// Shows the `Channel` feature. The effects and the companion share a folder. A companion leaves a property
// list with the tint, for one effect or for all of them. Adobe takes a change of a parameter in a command
// only, so a message waits for the user's next change of the effect. A click on the button is such a change.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/features/Channel.hpp>
#include <ofxgrip/adapters/aegrip/SystemServices.hpp>

#include <memory>
#include <string>

using namespace ofxgrip::aegrip;

namespace {

constexpr const char* kIdentifier = "com.belisoful.ofxgrip.examples.aegrip.remote.adapter";

class Remote final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Remote (AEGrip)";
		descriptor.matchName = "BELI Remote N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.everyPixelIndependent = true;
		SystemPaths paths(kIdentifier);
		channel_ = &descriptor.add<Channel>(ChannelIdentity{.id = kIdentifier, .name = "Remote", .version = "1.0.0"},
		                                    std::make_shared<const ChannelMailbox>(paths.channelDirectory()), ChannelSettings{},
		                                    [this](const ChannelMessage& message, ParamChange& change) { return take(message, change); });
	}
	void declareParams(ParamDeclarations& params) override
	{
		tint_ = params.color(1, "Tint").defaultValue({1, 1, 1});
		ask_ = params.button(2, "").label("Ask the Companion");
	}
	Error paramChanged(ParamChange& change) const override
	{
		if (change.is(ask_)) {
			change.showMessage(channel_->statusText());
		}
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		const RGB tint = frame.value(tint_);
		return frame.forEachPixel(kInput, [&](const PixelF& in, int, int) {
			return PixelF{in.r * static_cast<float>(tint.r), in.g * static_cast<float>(tint.g), in.b * static_cast<float>(tint.b), in.a};
		});
	}

private:
	/*! Takes `tint`, an array of three numbers, from a message. */
	Error take(const ChannelMessage& message, ParamChange& change) const
	{
		const PlistValue* found = message.payload.get("tint");
		const PlistArray* tint = found != nullptr ? found->tryAs<PlistArray>() : nullptr;
		if (tint == nullptr || tint->size() != 3) {
			return Error::make(ErrorCode::Format, "The message has no tint").with("message", message.id);
		}
		return change.set(tint_, RGB{(*tint)[0].toDouble(1), (*tint)[1].toDouble(1), (*tint)[2].toDouble(1)});
	}

	const Channel* channel_{nullptr};
	ColorParam tint_;
	ButtonParam ask_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Remote, "com.belisoful.ofxgrip.examples.aegrip.remote.adapter")
