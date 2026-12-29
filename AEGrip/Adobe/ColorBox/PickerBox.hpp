// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// The box of Color Box: a drag picks a color. The native form shows it in the plug-in's window, and a
// test drives it without one.
#pragma once

#include <ofxgrip/core/ViewContent.hpp>

#include <algorithm>
#include <cmath>
#include <functional>

namespace color_box {

using namespace ofxgrip;

inline constexpr double kSide = 150;

/*! The color at a place of the box, from its top left. Red grows to the right, blue downward, and green
    with both. */
inline RGB colorAt(double x, double y) { return {x, std::fmod(x + y, 1.0), y}; }

/*! The box in the color it shows, with a mark at the place of its red and blue. */
class PickerBox final : public ViewContent {
public:
	/*! A drag starts, moves, and ends. The start and the end enclose one undo step. */
	std::function<void()> onBegin;
	std::function<void(const RGB&)> onEdit;
	std::function<void()> onEnd;

	/*! Shows a color without reporting an edit. */
	void setColor(const RGB& color)
	{
		if (color != color_) {
			color_ = color;
			redraw();
		}
	}
	void draw(DrawKit& kit) override
	{
		kit.setColor({static_cast<float>(color_.r), static_cast<float>(color_.g), static_cast<float>(color_.b), 1});
		kit.rectangle({0, 0}, {size().width, size().height});
		const Point2D at{std::clamp(color_.r, 0.0, 1.0) * size().width, (1 - std::clamp(color_.b, 0.0, 1.0)) * size().height};
		kit.setColor({1, 1, 1, 1});
		kit.setLineWidth(1);
		kit.ellipse({at.x - 4, at.y - 4}, {at.x + 4, at.y + 4});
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
		setColor(colorAt(std::clamp(mouse.position.x / size().width, 0.0, 1.0), std::clamp(1 - mouse.position.y / size().height, 0.0, 1.0)));
		if (onEdit) {
			onEdit(color_);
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
	RGB color_;
};

}  // namespace color_box
