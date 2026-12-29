// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Color Box: tints its source with a color, which a drag in a box picks.
//
// Shows a control of the effect's own. An OpenFX color parameter holds the color, so the host's picker,
// its keyframes, and its undo work. The box is in the plug-in's window (`EffectWindow`), which a button
// opens. A drag is one undo step (`ParamSet::Edit`), and a change in the host moves the box's mark.
#include "PickerBox.hpp"

#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/ext/Resolve.hpp>
#include <ofxgrip/ofx/features/EffectWindow.hpp>

#include <memory>
#include <optional>

using namespace ofxgrip;

namespace {

class ColorBox final : public FilterEffect {
public:
	Error changed(const InstanceChangedArgs& change) override
	{
		if (box_ != nullptr) {
			box_->setColor(params().get(color_));
		}
		return change.name == show_.name ? showBox() : Error::none();
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Color Box (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Tints the image with a color picked in a box";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		resolve::declareNoSpatialAwareness(effect);
	}
	void declare(ContextDescriptor& context) override
	{
		color_ = context.params().addRGB("color").label("Color");
		show_ = context.params().addPushButton("showBox").label("Pick in a Box...");
		window_ = &context.add<EffectWindow>();
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const RGB color = color_.in(frame.snapshot);
		return forEachPixel(frame, source, [&](PixelF in, int, int) {
			return PixelF{(in.r + static_cast<float>(color.r)) / 2, (in.g + static_cast<float>(color.g)) / 2, (in.b + static_cast<float>(color.b)) / 2, in.a};
		});
	}

private:
	Error showBox()
	{
		constexpr WindowSize size{color_box::kSide, color_box::kSide};
		if (box_ == nullptr) {
			box_ = std::make_shared<color_box::PickerBox>();
			box_->setColor(params().get(color_));
			box_->onBegin = [this] { undo_.emplace(params(), "Pick a Color"); };
			box_->onEdit = [this](const RGB& color) { static_cast<void>(params().set(color_, color)); };
			box_->onEnd = [this] { undo_.reset(); };
			window_->setContentView(makeContentView(box_, size));
		}
		return window_->present(size);
	}

	RGBParam color_;
	ButtonParam show_;
	EffectWindow* window_{nullptr};
	std::shared_ptr<color_box::PickerBox> box_;
	std::optional<ParamSet::Edit> undo_;
};

void registerEffects()
{
	registerEffect<ColorBox>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.colorbox.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
