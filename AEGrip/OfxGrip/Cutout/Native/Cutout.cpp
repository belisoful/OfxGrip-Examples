// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Cutout: keeps the part of its source inside a path the user draws in the viewer.
//
// Shows a path in a custom parameter with `PathPart` as its overlay. After Effects lends the effect its own
// masks. OpenFX has none, so the overlay takes their place: a click on the outline adds a point, a double
// click makes a corner smooth, and the Delete key removes the selected point.
#include "Outline.hpp"

#include <ofxgrip/core/OverlayPath.hpp>
#include <ofxgrip/core/Path.hpp>
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

using namespace ofxgrip;

namespace {

class Cutout final : public FilterEffect {
public:
	std::unique_ptr<OverlayControl> createOverlay(OverlayParameters& parameters) override
	{
		auto control = std::make_unique<OverlayControl>(parameters);
		control->addPart(std::make_unique<PathPart>(1, path_.id, kPathPartAll));
		return control;
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Cutout (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.overlay = true;
	}
	void declare(ContextDescriptor& context) override
	{
		const std::vector<Point2D> corners{{100, 100}, {500, 100}, {500, 400}, {100, 400}};
		path_ = context.params().addPath("path").label("Path").defaultValue(PathData::fromLocations(corners, true));
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const PathData path = path_.in(frame.snapshot);
		std::vector<Point2D> points = path.withClosed(true).flattened();
		for (Point2D& point : points) {
			point = {point.x * frame.args.renderScale.x, point.y * frame.args.renderScale.y};
		}
		return forEachPixel(frame, [&](int x, int y) {
			const float cover = path.empty() ? 1 : outline::coverage(points, x, y);
			PixelF pixel = readPixel(source.view, x, y);
			return PixelF{pixel.r * cover, pixel.g * cover, pixel.b * cover, pixel.a * cover};
		});
	}

private:
	PathParam path_;
};

void registerEffects()
{
	registerEffect<Cutout>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.cutout.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
