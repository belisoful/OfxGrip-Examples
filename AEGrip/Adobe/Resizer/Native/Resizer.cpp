// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Resizer: adds a border around the picture.
//
// Shows an output larger than the source (`regionOfDefinition`), a parameter that starts off in projects
// saved before it came (`Versioning`), and a light of the effect's own (`SceneCapture`). OpenFX has no
// lights of a composition, so the first light is a group of parameters.
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/features/SceneCapture.hpp>
#include <ofxgrip/ofx/features/Versioning.hpp>

#include <cmath>

using namespace ofxgrip;

namespace {

class Resizer final : public FilterEffect {
public:
	std::optional<RectD> regionOfDefinition(const RegionArgs& args, const RenderSnapshot& snapshot) override
	{
		const std::optional<RectD> source = clip(kClipSource).regionOfDefinition(args.time);
		if (!source) {
			return std::nullopt;
		}
		return grownByPixels(*source, borderAt(args.renderScale, snapshot), args.renderScale, snapshot.info().pixelAspect);
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Resizer (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Adds a border around the image";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	}
	void declare(ContextDescriptor& context) override
	{
		ParamSetDescriptor& controls = context.params();
		amount_ = controls.addInteger("border").label("Border").hint("In pixels").defaultValue(50).range(0, 100);
		color_ = controls.addRGB("color").label("Color").defaultValue({0.5, 1, 1});
		scales_ = controls.addBoolean("scales").label("Scale with Resolution").defaultValue(true);
		lit_ = controls.addBoolean("lit").label("Color of the First Light");
		context.add<SceneCapture>(SceneCaptureOptions{.camera = false, .lights = 1});
		// Version 1 had no scaling, and its projects keep their look.
		context.add<Versioning>(StoredVersion{2, Version{1, 0, 0}}, std::vector<SchemaRenames>{{.fromSchemaVersion = 1, .values = {{"scales", Value(false)}}}});
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		RGB color = color_.in(frame.snapshot);
		if (lit_.in(frame.snapshot)) {
			if (const std::optional<SceneSnapshot> scene = sceneFrom(frame.snapshot); scene && !scene->lights.empty()) {
				color = scene->lights.front().color;
			}
		}
		const PixelF border{static_cast<float>(color.r), static_cast<float>(color.g), static_cast<float>(color.b), 1};
		const RectI& inside = source.view.desc.regionOfDefinition;
		return forEachPixel(frame, [&](int x, int y) {
			return x >= inside.x1 && x < inside.x2 && y >= inside.y1 && y < inside.y2 ? readPixel(source.view, x, y) : border;
		});
	}

private:
	/*! The border in pixels. */
	Point2D borderAt(Point2D renderScale, const RenderSnapshot& snapshot) const
	{
		const int amount = amount_.in(snapshot);
		const Point2D scale = scales_.in(snapshot, true) ? renderScale : Point2D{1, 1};
		return {std::trunc(amount * scale.x), std::trunc(amount * scale.y)};
	}

	IntegerParam amount_;
	RGBParam color_;
	BooleanParam scales_;
	BooleanParam lit_;
};

void registerEffects()
{
	registerEffect<Resizer>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.resizer.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
