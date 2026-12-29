// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Checkout: the upper half of the frame shows another clip, some frames earlier or later.
//
// Shows a second input clip and a read at another time: `temporalAccess` on the clip, the frame's name in
// `framesNeeded`, and `inputAt` in the render. Without a second clip the effect reads its source, which is
// the default of the AEGrip form's layer. A button shows a text in the host's own dialog.
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

using namespace ofxgrip;

namespace {

class Checkout final : public FilterEffect {
public:
	Error changed(const InstanceChangedArgs& change) override
	{
		return change.name == more_.name ? host().feedback().message(MessageKind::Message, "more", "An effect can open a window of its own here.") : Error::none();
	}
	std::optional<ClipFrames> framesNeeded(Time time, const RenderSnapshot& snapshot) override
	{
		const Time other = time + offset_.in(snapshot);
		ClipFrames frames{{kClipSource, {{time, time}}}, {layer_.name, {{other, other}}}};
		if (!clip(layer_).connected()) {
			frames[kClipSource].push_back({other, other});
		}
		return frames;
	}
	std::optional<RectD> regionOfDefinition(const RegionArgs& args, const RenderSnapshot&) override { return clip(kClipSource).regionOfDefinition(args.time); }

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Checkout (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Shows another clip at another time in the upper half";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	}
	void declare(ContextDescriptor& context) override
	{
		context.clip(kClipSource).temporalAccess();
		layer_ = context.addClip("Layer").optional().temporalAccess();
		offset_ = context.params().addInteger("frameOffset").label("Frame Offset").range(-100, 100);
		more_ = context.params().addPushButton("more").label("More...");
		// One clip may hold straight color and the other premultiplied color.
		context.add<Unpremultiply>(UnpremultiplyOptions{.clips = {kClipSource, layer_.name}, .parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const Time time = frame.args.time + offset_.in(frame.snapshot);
		const InputImage* other = frame.inputAt(layer_.name, time);
		if (other == nullptr || !other->connected) {
			other = frame.inputAt(kClipSource, time);
		}
		// A frame outside of the clip's range is transparent.
		const ImageView upper = other != nullptr && other->connected ? other->view : ImageView{};
		const RectI& whole = source.view.desc.regionOfDefinition;
		const int middle = whole.y2 - whole.height() / 2;
		return forEachPixel(frame, [&](int x, int y) { return readPixel(y >= middle ? upper : source.view, x, y); });
	}

private:
	ClipHandle layer_;
	IntegerParam offset_;
	ButtonParam more_;
};

void registerEffects()
{
	registerEffect<Checkout>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.checkout.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
