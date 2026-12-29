// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Move: moves, turns, scales, and skews its layer.
//
// Shows `requestTransformed` and `drawTransformed`, which take a matrix. They name the part of the layer to
// read and draw it on the CPU or the GPU. The parameters have the form of Adobe's own Transform effect: the
// anchor point of the layer goes to the position. After Effects draws a handle for each point itself, and
// the overlay adds a dial for the rotation.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameStage.hpp>
#include <ofxgrip/adapters/aegrip/EffectControl.hpp>

#include <memory>

using namespace ofxgrip::aegrip;

namespace {

class Move final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Move (AEGrip)";
		descriptor.matchName = "BELI Move N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.expandsOutput = true;
		descriptor.rendersOnGpu = true;
		descriptor.drawsOverlay = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		anchor_ = params.point(1, "Anchor Point").defaultValue(Point2D{50, 50});
		position_ = params.point(2, "Position").defaultValue(Point2D{50, 50});
		rotation_ = params.angle(3, "Rotation");
		scaleX_ = params.floatSlider(4, "Scale Width").range(-10000, 10000).slider(0, 200).defaultValue(100).display(SliderDisplay::Percent);
		scaleY_ = params.floatSlider(5, "Scale Height").range(-10000, 10000).slider(0, 200).defaultValue(100).display(SliderDisplay::Percent);
		uniform_ = params.checkbox(6, "Uniform Scale").defaultValue(true);
		skewX_ = params.floatSlider(7, "Skew X").range(-100, 100).slider(-1, 1);
		skewY_ = params.floatSlider(8, "Skew Y").range(-100, 100).slider(-1, 1);
		filter_ = params.popup(9, "Filter", {{"nearest", "Nearest"}, {"bilinear", "Bilinear"}, {"cubic", "Cubic"}}).defaultEntry("cubic");
	}
	Error preRender(PreRender& pre) const override { return requestTransformed(pre, kInput, matrix(pre), filter(pre)); }
	Error render(const RenderFrame& frame) const override { return drawTransformed(frame, kInput, matrix(frame), filter(frame)); }
	std::unique_ptr<EffectControl> createOverlay(UiParameters& params) const override
	{
		auto control = std::make_unique<EffectControl>(params);
		control->addPart(std::make_unique<AngleDialPart>(1, position_.id, rotation_.id));
		return control;
	}

private:
	/*! `from` is a `PreRender` or a `RenderFrame`. Both read a parameter the same way. */
	template <typename From>
	Transform2D matrix(const From& from) const
	{
		const RenderInfo& info = from.info();
		// A turned layer keeps its shape in square pixels at full resolution.
		const Point2D unit{info.downsample.x / info.pixelAspect, info.downsample.y};
		const Point2D anchor = from.value(anchor_);
		const Point2D position = from.value(position_);
		const double x = from.value(scaleX_) / 100;
		const double y = from.value(uniform_) ? x : from.value(scaleY_) / 100;
		// The y axis points down. A positive rotation turns clockwise there, as on Adobe's dial.
		const Transform2D around = Transform2D::rotation(from.value(rotation_)) * Transform2D::skew({-from.value(skewX_), -from.value(skewY_)}) * Transform2D::scaling({x, y});
		return Transform2D::translation(position) * around.inScale(unit) * Transform2D::translation({-anchor.x, -anchor.y});
	}
	template <typename From>
	ResampleFilter filter(const From& from) const
	{
		const std::string& key = from.entry(filter_);
		return key == "nearest" ? ResampleFilter::Nearest : key == "bilinear" ? ResampleFilter::Bilinear : ResampleFilter::Cubic;
	}

	PointParam anchor_;
	PointParam position_;
	AngleParam rotation_;
	FloatSliderParam scaleX_;
	FloatSliderParam scaleY_;
	CheckboxParam uniform_;
	FloatSliderParam skewX_;
	FloatSliderParam skewY_;
	PopupParam filter_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Move, "com.belisoful.ofxgrip.examples.aegrip.move.adapter")
