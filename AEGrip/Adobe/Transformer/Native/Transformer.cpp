// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Transformer: blends the picture with a color and lays a second clip over it in the mode Difference.
//
// Shows a second clip of another size, which goes to the middle: `regionsOfInterest` asks for the part of
// it that the output shows. `Unpremultiply` works on both clips. Without a second clip the picture lies
// over itself, which is the default of the AEGrip form's layer.
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

#include <cmath>

using namespace ofxgrip;

namespace {

constexpr const char* kLayer = "Layer";

class Transformer final : public FilterEffect {
public:
	std::optional<RectD> regionOfDefinition(const RegionArgs& args, const RenderSnapshot&) override { return clip(kClipSource).regionOfDefinition(args.time); }
	std::optional<ClipRegions> regionsOfInterest(const RegionArgs& args, const RenderSnapshot& snapshot) override
	{
		const std::optional<RectD> source = clip(kClipSource).regionOfDefinition(args.time);
		const std::optional<RectD> layer = clip(kLayer).regionOfDefinition(args.time);
		if (!source || !layer) {
			return std::nullopt;
		}
		// The render moves the layer by whole pixels, up to one away from the exact middle.
		const Point2D shift{(source->x1 + source->x2 - layer->x1 - layer->x2) / 2, (source->y1 + source->y2 - layer->y1 - layer->y2) / 2};
		const RectD& r = args.regionOfInterest;
		return ClipRegions{{kClipSource, r}, {kLayer, grownByPixels({r.x1 - shift.x, r.y1 - shift.y, r.x2 - shift.x, r.y2 - shift.y}, {1, 1}, args.renderScale, snapshot.info().pixelAspect)}};
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Transformer (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Lays a second clip over a tinted image";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	}
	void declare(ContextDescriptor& context) override
	{
		context.addClip(kLayer).optional();
		ParamSetDescriptor& params = context.params();
		colorBlend_ = params.addPercent("colorBlend").label("Color Blend").defaultValue(0.5);
		color_ = params.addRGB("color").label("Color").defaultValue({0.5, 1, 1});
		const GroupParam group = params.addGroup("secondLayer").label("Second Layer").open(false);
		layerBlend_ = params.addPercent("layerBlend").label("Layer Blend").defaultValue(1).parent(group);
		context.add<Unpremultiply>(UnpremultiplyOptions{.clips = {kClipSource, kLayer}, .parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const InputImage* layer = frame.input(kLayer);
		const ImageView& other = layer != nullptr && layer->connected ? layer->view : source.view;
		const RectI& picture = source.view.desc.regionOfDefinition;
		const RectI& over = other.desc.regionOfDefinition;
		// Half a pixel goes to the right and to the bottom, as in the AEGrip form.
		const int left = picture.x1 + (picture.width() - over.width()) / 2 - over.x1;
		const int up = picture.y2 - (picture.height() - over.height()) / 2 - over.y2;
		const RGB color = color_.in(frame.snapshot);
		const auto colorBlend = static_cast<float>(colorBlend_.in(frame.snapshot));
		const auto layerBlend = static_cast<float>(layerBlend_.in(frame.snapshot));
		return forEachPixel(frame, source, [&](PixelF in, int x, int y) {
			const PixelF top = readPixel(other, x - left, y - up);
			const auto blend = [&](float a, double c, float b) {
				const float mixed = a + (static_cast<float>(c) - a) * colorBlend;
				return mixed + (std::abs(mixed - b) - mixed) * layerBlend * top.a;
			};
			return PixelF{blend(in.r, color.r, top.r), blend(in.g, color.g, top.g), blend(in.b, color.b, top.b), in.a};
		});
	}

private:
	DoubleParam colorBlend_;
	RGBParam color_;
	DoubleParam layerBlend_;
};

void registerEffects()
{
	registerEffect<Transformer>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.transformer.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
