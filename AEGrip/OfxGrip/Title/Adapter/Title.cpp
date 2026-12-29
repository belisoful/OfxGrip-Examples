// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Title: draws a line of text over its layer.
//
// Shows a text parameter with its row (`TextValue`, `makeTextControl`), a text as a picture (`textImage`), and
// keyframes: `setKeys` writes a fade over the layer at a click. Premiere Pro keeps no keyframes from an effect,
// and the buttons tell the user so there.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/ValueControls.hpp>
#include <ofxgrip/core/TextImage.hpp>

#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace ofxgrip::aegrip;

namespace {

class Title final : public Effect {
	struct Text {
		std::shared_ptr<const ImageBuffer> image;
	};

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Title (AEGrip)";
		descriptor.matchName = "BELI Title N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.readsTransparentPixels = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		text_ = params.arbitrary<TextValue>(1, "Text").defaultValue(TextValue{"Title"}).control(static_cast<int>(kTextRow.width), static_cast<int>(kTextRow.height));
		center_ = params.point(2, "Center").defaultValue(Point2D{50, 50});
		size_ = params.floatSlider(3, "Size").range(1, 2000).defaultValue(120);
		color_ = params.color(4, "Color").defaultValue({1, 1, 1});
		opacity_ = params.floatSlider(5, "Opacity").range(0, 100).defaultValue(100).display(SliderDisplay::Percent);
		fade_ = params.button(6, "").label("Fade In and Out");
		noFade_ = params.button(7, "").label("Remove Fade");
	}
	Error paramChanged(ParamChange& change) const override
	{
		if (change.is(fade_)) {
			// The fade takes the first and the last tenth of the layer.
			const Rational rate = change.frameRate();
			const double last = std::round(change.duration().frames(rate)) - 1;
			std::vector<std::pair<HostTime, double>> keys;
			for (const auto& [place, value] : {std::pair{0.0, 0.0}, {0.1, 100.0}, {0.9, 100.0}, {1.0, 0.0}}) {
				keys.emplace_back(HostTime::ofFrame(std::llround(last * place), rate).value_or(HostTime()), value);
			}
			return change.setKeys(opacity_, keys);
		}
		if (change.is(noFade_)) {
			if (Error error = change.setKeys(opacity_, {})) {
				return error;
			}
			return change.set(opacity_, 100);
		}
		return Error::none();
	}
	std::unique_ptr<EffectControl> createControl(ParameterId id, UiParameters& params) const override
	{
		return id == text_.id ? makeTextControl(params, "Text", false, access(params, text_)) : nullptr;
	}
	Error preRender(PreRender& pre) const override
	{
		pre.request(kInput, pre.requested());
		pre.resultFrom(kInput);
		const RGB color = pre.value(color_);
		const TextStyle style{.size = pre.value(size_) * pre.info().downsample.y, .color = {color.r, color.g, color.b, pre.value(opacity_) / 100}};
		std::optional<ImageBuffer> image = textImage(pre.value(text_).text, style, 0);
		pre.keep(Text{image ? std::make_shared<const ImageBuffer>(std::move(*image)) : nullptr});
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		const std::shared_ptr<const ImageBuffer>& image = frame.kept<Text>().image;
		if (image == nullptr) {
			return frame.copy(kInput);
		}
		// The picture counts up from its lower left corner, and the frame down.
		const ImageView text = image->view();
		const RectI& bounds = text.desc.bounds;
		const Point2D center = frame.value(center_);
		const int left = static_cast<int>(std::lround(center.x - bounds.width() / 2.0));
		// A half goes up, as it does where a host counts its rows from the bottom.
		const int top = static_cast<int>(std::ceil(center.y - bounds.height() / 2.0 - 0.5));
		return frame.forEachPixel(kInput, [&](const PixelF& in, int x, int y) {
			const int column = x - left;
			const int row = bounds.height() - 1 - (y - top);
			if (column < 0 || column >= bounds.width() || row < 0 || row >= bounds.height()) {
				return in;
			}
			const std::uint8_t* pixel = text.pixel(bounds.x1 + column, bounds.y1 + row);
			const auto read = [&](std::size_t c) { return readComponent(pixel, text.desc.depth, c); };
			const PixelF under = in.premultiplied();
			const float rest = 1 - read(3);
			return PixelF{read(0) + under.r * rest, read(1) + under.g * rest, read(2) + under.b * rest, read(3) + under.a * rest}.straight();
		});
	}

private:
	ArbitraryParam<TextValue> text_;
	PointParam center_;
	FloatSliderParam size_;
	ColorParam color_;
	FloatSliderParam opacity_;
	ButtonParam fade_;
	ButtonParam noFade_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Title, "com.belisoful.ofxgrip.examples.aegrip.title.adapter")
