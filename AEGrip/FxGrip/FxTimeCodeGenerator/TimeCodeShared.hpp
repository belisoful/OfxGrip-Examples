// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// What the time code examples on the adapter share: the parameters of the text, and the text as a picture for the
// kernel.
#pragma once

#include "TimeCodeText.hpp"

#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>
#include <ofxgrip/adapters/aegrip/features/FontMenu.hpp>
#include <ofxgrip/core/TextImage.hpp>

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace timecode {

using namespace ofxgrip::aegrip;

/*! The text's parameters. */
class TextParams {
public:
	ColorParam color;
	FloatSliderParam opacity;
	ColorParam background;
	FloatSliderParam backgroundOpacity;
	FloatSliderParam size;
	PointParam location;

	void setup(EffectDescriptor& descriptor) { menu_ = &descriptor.add<FontMenu>(FontMenuSpec{.id = kFont, .familyId = 10, .family = "Menlo"}); }
	void declare(ParamDeclarations& params)
	{
		menu_->declare(params);
		color = params.color(kFontColor, "Font Color").defaultValue(RGB{1, 1, 1});
		opacity = params.floatSlider(8, "Font Opacity").defaultValue(100).display(SliderDisplay::Percent);
		background = params.color(kBackgroundColor, "Background Color").defaultValue(RGB{0, 0, 0});
		backgroundOpacity = params.floatSlider(9, "Background Opacity").defaultValue(100).display(SliderDisplay::Percent);
		size = params.floatSlider(kFontSize, "Font Size").range(8, 256).defaultValue(100);
		location = params.point(kLocation, "Location").defaultValue(Point2D{50, 200.0 / 3});
	}
	std::string family(const PreRender& pre) const { return menu_->family(pre); }

private:
	FontMenu* menu_{nullptr};
};

/*! The text of one frame. `preRender` draws it, because its size gives the output of the generator. */
struct DrawnText {
	std::shared_ptr<const ImageBuffer> image;
};

inline DrawnText drawn(const PreRender& pre, const TextParams& params, const std::string& timeCode)
{
	const RGB color = pre.value(params.color);
	std::optional<ImageBuffer> image = textImage(timeCode, {.family = params.family(pre), .size = pre.value(params.size), .color = {color.r, color.g, color.b, pre.value(params.opacity) / 100}}, 0);
	return {image ? std::make_shared<const ImageBuffer>(std::move(*image)) : nullptr};
}

/*! Where the source and an image well are, in the pixels of the render. */
struct Places {
	PixelRect source;
	PixelRect well;
};

/*! The kernel's run with the text and its background, and with the well if it has a picture. */
inline KernelRun runOf(const RenderFrame& frame, const TextParams& params, const Places& at = {})
{
	// The kernel counts y up, so its low corner is at the bottom.
	const auto low = [](const PixelRect& r) { return Value(Point2D{static_cast<double>(r.left), static_cast<double>(r.bottom)}); };
	const auto high = [](const PixelRect& r) { return Value(Point2D{static_cast<double>(r.right), static_cast<double>(r.top)}); };
	const RGB background = frame.value(params.background);
	KernelRun run;
	// One by one, because GCC 13 warns of a list with this many values in an optimized build.
	run.inputs.emplace_back("backgroundColor", Value(RGBA{background.r, background.g, background.b, frame.value(params.backgroundOpacity) / 100}));
	run.inputs.emplace_back("showsWell", Value(!at.source.empty() && !at.well.empty()));
	run.inputs.emplace_back("sourceLow", low(at.source));
	run.inputs.emplace_back("sourceHigh", high(at.source));
	run.inputs.emplace_back("wellLow", low(at.well));
	run.inputs.emplace_back("wellHigh", high(at.well));
	if (const std::shared_ptr<const ImageBuffer>& image = frame.kept<DrawnText>().image) {
		run.pictures = {{"text", image}};
		run.placements = {{"text", frame.value(params.location), 1}};
	}
	return run;
}

/*! The entries of a menu of frame rates. Their places count as `StandardFrameRate` does. */
inline std::vector<PopupEntry> frameRateEntries()
{
	std::vector<PopupEntry> entries;
	for (const std::string_view name : standardFrameRateNames()) {
		entries.push_back({std::string(name), std::string(name)});
	}
	return entries;
}

inline void describe(EffectDescriptor& descriptor, const std::string& name, TextParams& text)
{
	text.setup(descriptor);
	descriptor.name = name + " (AEGrip)";
	descriptor.matchName = "BELI " + name + " N";
	descriptor.category = "OfxGrip Examples/AEGrip";
	descriptor.about = "Shows a time code";
	descriptor.variesOverTime = true;
	descriptor.readsTransparentPixels = true;
	descriptor.rendersOnGpu = true;
}

}  // namespace timecode
