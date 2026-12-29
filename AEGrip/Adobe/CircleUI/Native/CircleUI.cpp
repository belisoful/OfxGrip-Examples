// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Circle UI: fills an ellipse with green, and the user drags the ellipse in the viewer.
//
// Shows an overlay made of ready parts. `PointHandlePart` moves the center, and stands down where the host
// draws a handle. `EllipsePart` draws the ellipse, and two handles drag its radii. The parts count in
// canonical coordinates, so they fit the picture at every zoom and render scale.
#include <ofxgrip/core/Overlay.hpp>
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

#include <memory>

using namespace ofxgrip;

namespace {

class CircleUI final : public FilterEffect {
public:
	std::optional<Identical> identity(const IsIdentityArgs&, const RenderSnapshot& snapshot) override
	{
		return radiusX_.in(snapshot) <= 0 || radiusY_.in(snapshot) <= 0 ? std::optional<Identical>(Identical{}) : std::nullopt;
	}
	std::unique_ptr<OverlayControl> createOverlay(OverlayParameters& parameters) override
	{
		auto control = std::make_unique<OverlayControl>(parameters);
		control->addPart(std::make_unique<PointHandlePart>(1, center_.id));
		control->addPart(std::make_unique<EllipsePart>(2, center_.id, radiusX_.id, radiusY_.id));
		control->addPart(std::make_unique<EllipseRadiusHandlePart>(3, center_.id, radiusX_.id, false));
		control->addPart(std::make_unique<EllipseRadiusHandlePart>(4, center_.id, radiusY_.id, true));
		return control;
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Circle UI (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Fills an ellipse that moves in the viewer";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		effect.overlay = true;
	}
	void declare(ContextDescriptor& context) override
	{
		ParamSetDescriptor& params = context.params();
		radiusX_ = params.addDouble("radiusX").label("X Radius").defaultValue(50).range(0, 4000).displayRange(0, 250);
		radiusY_ = params.addDouble("radiusY").label("Y Radius").defaultValue(50).range(0, 4000).displayRange(0, 250);
		center_ = params.addDouble2D("center").label("Center").doubleType(DoubleType::XYAbsolute).defaultCoordinates(CoordinateSystem::Normalised).defaultValue({0.5, 0.5});
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const Point2D center = center_.in(frame.snapshot);
		const Point2D radius{radiusX_.in(frame.snapshot), radiusY_.in(frame.snapshot)};
		// The size of a pixel in canonical coordinates, where a circle is round.
		const Point2D pixel{frame.output.desc.pixelAspect / frame.args.renderScale.x, 1 / frame.args.renderScale.y};
		return forEachPixel(frame, source, [&](PixelF in, int x, int y) {
			const double dx = ((x + 0.5) * pixel.x - center.x) / radius.x;
			const double dy = ((y + 0.5) * pixel.y - center.y) / radius.y;
			return dx * dx + dy * dy < 1 ? PixelF{0, 1, 0, in.a} : in;
		});
	}

private:
	Double2DParam center_;
	DoubleParam radiusX_;
	DoubleParam radiusY_;
};

void registerEffects()
{
	registerEffect<CircleUI>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.circleui.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
