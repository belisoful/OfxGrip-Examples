// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
/*!
	@file  HueSaturation.hpp
	@brief The hue and saturation of FxSimpleColorCorrector, and the color wheel that edits them.

	Both ports share this file.
*/
#pragma once

#include <ofxgrip/core/Image.hpp>
#include <ofxgrip/core/ValueDictionary.hpp>
#include <ofxgrip/core/ViewContent.hpp>
#include <ofxgrip/ofx/effect/ImageEffect.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>
#include <optional>
#include <string>
#include <vector>

namespace color_corrector {

using namespace ofxgrip;

enum : ParameterId {
	kHueSaturation = 1,
	kValue = 2,
	kShowWindow = 3,
	kNextInstance = 4,
	kPreviousInstance = 5,
	kCloseWindow = 6,
};

inline constexpr double kTurn = 2 * std::numbers::pi;
inline constexpr double kWheelSize = 200;

/*! The value of the custom parameter. A dictionary holds the two numbers, so a host that animates
    custom parameters gets a blend between two keyframes with no code here. */
struct HueSaturation {
	double hue{kTurn / 12};  /*!< In radians. */
	double saturation{0.5};
	bool operator==(const HueSaturation&) const = default;

	std::string toText() const
	{
		ValueDictionary dictionary;
		dictionary.set("Hue", Value(hue));
		dictionary.set("Saturation", Value(saturation));
		return dictionary.toText();
	}
	/*! Text without the numbers, which a new effect has, gives the default. */
	static HueSaturation fromText(std::string_view text)
	{
		ValueDictionary dictionary;
		HueSaturation result;
		if (ValueDictionary::fromText(text, dictionary).ok()) {
			result.hue = dictionary.numberAt("Hue").value_or(result.hue);
			result.saturation = dictionary.numberAt("Saturation").value_or(result.saturation);
		}
		return result;
	}
	static HueSaturation fromValue(const Value& value) { return fromText(value.is<std::string>() ? value.as<std::string>() : std::string()); }

	RGBA color(double value) const
	{
		const auto channel = [&](double offset) {
			const double sixth = std::fmod(hue / kTurn * 6 + offset, 6.0);
			return value * (1 - saturation * std::clamp(2 - std::abs(sixth - 3), 0.0, 1.0));
		};
		return {channel(0), channel(4), channel(2), 1};
	}
};

/*! The hue runs around the wheel and the saturation grows from its center. */
class HueSaturationWheel final : public ViewContent {
public:
	/*! A drag starts, moves, and ends. The start and the end enclose one undo step. */
	std::function<void()> onBegin;
	std::function<void(const HueSaturation&)> onEdit;
	std::function<void()> onEnd;

	const HueSaturation& value() const noexcept { return value_; }
	/*! Shows a value without reporting an edit. */
	void setValue(const HueSaturation& value)
	{
		if (value != value_) {
			value_ = value;
			redraw();
		}
	}
	Point2D knob() const noexcept { return {radius() * (1 + value_.saturation * std::cos(value_.hue)), radius() * (1 + value_.saturation * std::sin(value_.hue))}; }

	void draw(DrawKit& kit) override
	{
		static const ImageBuffer wheel = wheelImage(static_cast<int>(kWheelSize) * 2);
		kit.image(wheel.view(), {0, 0}, {2 * radius(), 2 * radius()});
		const Point2D at = knob();
		std::vector<Point2D> disc;
		for (int i = 0; i < 24; ++i) {
			disc.push_back({at.x + kKnobRadius * std::cos(kTurn * i / 24), at.y + kKnobRadius * std::sin(kTurn * i / 24)});
		}
		kit.setColor({1, 1, 1, 1});
		kit.polygon(disc);
		kit.setColor({0, 0, 0, 1});
		kit.setLineWidth(1);
		kit.ellipse({at.x - kKnobRadius + 1, at.y - kKnobRadius + 1}, {at.x + kKnobRadius - 1, at.y + kKnobRadius - 1});
	}
	void mouseDown(const ViewMouse& mouse) override
	{
		if (onBegin) {
			onBegin();
		}
		mouseDragged(mouse);
	}
	void mouseDragged(const ViewMouse& mouse) override
	{
		const Point2D from{mouse.position.x / radius() - 1, mouse.position.y / radius() - 1};
		const double angle = std::atan2(from.y, from.x);
		setValue({angle < 0 ? angle + kTurn : angle, std::min(std::hypot(from.x, from.y), 1.0)});
		if (onEdit) {
			onEdit(value_);
		}
	}
	void mouseUp(const ViewMouse& mouse) override
	{
		mouseDragged(mouse);
		if (onEnd) {
			onEnd();
		}
	}

private:
	static constexpr double kKnobRadius = 5;
	double radius() const noexcept { return std::max(std::min(size().width, size().height), 1.0) / 2; }

	static ImageBuffer wheelImage(int side)
	{
		ImageDesc desc;
		desc.bounds = desc.regionOfDefinition = {0, 0, side, side};
		desc.depth = BitDepth::UInt8;
		desc.premultiplication = Premultiplication::Premultiplied;
		ImageBuffer image(desc);
		const double middle = side / 2.0;
		for (int y = 0; y < side; ++y) {
			for (int x = 0; x < side; ++x) {
				const double dx = x + 0.5 - middle;
				const double dy = y + 0.5 - middle;
				const double distance = std::hypot(dx, dy);
				const double angle = std::atan2(dy, dx);
				const RGBA color = HueSaturation{angle < 0 ? angle + kTurn : angle, std::min(distance / middle, 1.0)}.color(1);
				const double alpha = std::clamp(middle - distance, 0.0, 1.0);
				const double channels[] = {color.r * alpha, color.g * alpha, color.b * alpha, alpha};
				for (std::size_t c = 0; c < 4; ++c) {
					writeComponent(image.view().pixel(x, y), desc.depth, c, static_cast<float>(channels[c]));
				}
			}
		}
		return image;
	}

	HueSaturation value_;
};

/*! The start of the nearest instance after this one, or before it. OpenFX tells an effect no place on a
    timeline. A host may state a range of its own for each instance, and the start of that range stands
    for the place. Where every instance states one range, there is no other instance to go to. */
inline std::optional<Time> startOfNeighbor(ImageEffect& effect, const std::vector<ImageEffect*>& instances, bool next)
{
	const Time own = effect.host().time().timeBounds().first;
	std::optional<Time> nearest;
	for (ImageEffect* other : instances) {
		const Time start = other->host().time().timeBounds().first;
		if (next ? start > own && (!nearest || start < *nearest) : start < own && (!nearest || start > *nearest)) {
			nearest = start;
		}
	}
	return nearest;
}

}  // namespace color_corrector
