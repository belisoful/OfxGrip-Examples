// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxShape: draws a rectangle and a circle over the layer.
//
// Shows an output that is larger than its layer, and an overlay. `preRender` states the rectangle that holds
// the shapes and the layer. The handles in the composition window move the shapes.
#include "ShapeOverlay.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>
#include <ofxgrip/adapters/aegrip/EffectControl.hpp>

#include <algorithm>
#include <cmath>
#include <memory>

OFXGRIP_DECLARE_KERNEL(ShapeKernel);

using namespace ofxgrip::aegrip;

namespace {

class FxShape final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "FxShape (AEGrip)";
		descriptor.matchName = "BELI FxShape N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Draws a rectangle and a circle that move in the viewer";
		descriptor.expandsOutput = true;
		descriptor.readsTransparentPixels = true;
		descriptor.rendersOnGpu = true;
		descriptor.drawsOverlay = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		lowerLeft_ = params.point(kLowerLeft, "Lower Left").defaultValue(Point2D{25, 75});
		upperRight_ = params.point(kUpperRight, "Upper Right").defaultValue(Point2D{50, 50});
		center_ = params.point(kCircleCenter, "Circle Center").defaultValue(Point2D{75, 25});
		radius_ = params.floatSlider(kCircleRadius, "Circle Radius").range(0, 4000).slider(0, 1000).defaultValue(50);
	}
	Error preRender(PreRender& pre) const override
	{
		const Point2D a = pre.value(lowerLeft_);
		const Point2D b = pre.value(upperRight_);
		const Point2D c = pre.value(center_);
		// Points are in the pixels of the render, and lengths are at full resolution.
		const double radius = pre.value(radius_) * pre.info().downsample.x;
		const PixelRect shapes = around({a.x, a.y}, {b.x, b.y}).unite(around({c.x - radius, c.y - radius}, {c.x + radius, c.y + radius}));
		const LayerExtent layer = pre.request(kInput, pre.requested());
		const PixelRect largest = layer.largest.unite(shapes);
		pre.setResult(largest.intersect(pre.requested()), largest);
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		return kernel_.run(frame, {{"lowerLeft", Value(frame.value(lowerLeft_))}, {"upperRight", Value(frame.value(upperRight_))}, {"circleCenter", Value(frame.value(center_))}, {"circleRadius", Value(frame.value(radius_))}});
	}
	std::unique_ptr<EffectControl> createOverlay(UiParameters& params) const override
	{
		auto control = std::make_unique<EffectControl>(params);
		addShapes(*control);
		return control;
	}

private:
	/*! The pixels between two corners, with one more on each side for the soft edge. */
	static PixelRect around(Point2D a, Point2D b)
	{
		const auto side = [](double at) { return static_cast<int>(std::clamp<double>(at, -PixelRect::kFar, PixelRect::kFar)); };
		return {side(std::floor(std::min(a.x, b.x)) - 1), side(std::floor(std::min(a.y, b.y)) - 1), side(std::ceil(std::max(a.x, b.x)) + 1), side(std::ceil(std::max(a.y, b.y)) + 1)};
	}

	FrameKernel kernel_{OFXGRIP_KERNEL(ShapeKernel), KernelAlpha::Premultiplied};
	PointParam lowerLeft_;
	PointParam upperRight_;
	PointParam center_;
	FloatSliderParam radius_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(FxShape, "com.belisoful.ofxgrip.examples.aegrip.fxshape.adapter")
