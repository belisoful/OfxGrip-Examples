// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Shifter: moves a copy of the picture and blends it with the picture.
//
// Shows a point the user drags in the viewer, and OfxGrip's own render stages: one draws the picture
// through a matrix, between pixels, and one blends two images. They run where the host put the frame, so
// the effect renders on the CPU, Metal, OpenCL, and CUDA without a kernel of its own.
#include <ofxgrip/core/Overlay.hpp>
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/effect/RenderStage.hpp>

#include <algorithm>
#include <memory>

using namespace ofxgrip;

namespace {

class Shifter final : public FilterEffect {
public:
	std::optional<RectD> regionOfDefinition(const RegionArgs& args, const RenderSnapshot&) override { return clip(kClipSource).regionOfDefinition(args.time); }
	std::optional<ClipRegions> regionsOfInterest(const RegionArgs& args, const RenderSnapshot& snapshot) override
	{
		const std::optional<RectD> source = clip(kClipSource).regionOfDefinition(args.time);
		if (!source) {
			return std::nullopt;
		}
		// The area itself, and the area the copy comes from with the pixels a filter reads.
		const Point2D to = offset_.in(snapshot);
		const Point2D shift{to.x - (source->x1 + source->x2) / 2, to.y - (source->y1 + source->y2) / 2};
		const double reach = resampleReach(ResampleFilter::Bilinear);
		const RectD& area = args.regionOfInterest;
		const RectD moved = grownByPixels({area.x1 - shift.x, area.y1 - shift.y, area.x2 - shift.x, area.y2 - shift.y}, {reach, reach}, args.renderScale, snapshot.info().pixelAspect);
		return ClipRegions{{kClipSource, {std::min(area.x1, moved.x1), std::min(area.y1, moved.y1), std::max(area.x2, moved.x2), std::max(area.y2, moved.y2)}}};
	}
	std::optional<Identical> identity(const IsIdentityArgs&, const RenderSnapshot& snapshot) override
	{
		return opacity_.in(snapshot) == 0 ? std::optional<Identical>(Identical{}) : std::nullopt;
	}
	std::unique_ptr<OverlayControl> createOverlay(OverlayParameters& parameters) override
	{
		auto control = std::make_unique<OverlayControl>(parameters);
		control->addPart(std::make_unique<PointHandlePart>(1, offset_.id));
		return control;
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Shifter (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Blends in a moved copy of the image";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		effect.metalRender = renderStageRunsOn(GpuApi::Metal);
		effect.openCLRender = renderStageRunsOn(GpuApi::OpenCL);
		effect.cudaRender = renderStageRunsOn(GpuApi::Cuda);
		effect.overlay = true;
	}
	void declare(ContextDescriptor& context) override
	{
		offset_ = context.params().addDouble2D("offset").label("Offset").hint("Where the center of the copy goes").doubleType(DoubleType::XYAbsolute).defaultCoordinates(CoordinateSystem::Normalised).defaultValue({0.1, 0.9});
		opacity_ = context.params().addPercent("opacity").label("Opacity").defaultValue(0.5);
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		KernelImage still = stageImage(&source);
		const RectI& whole = still.desc().regionOfDefinition;
		const Point2D to = offset_.in(frame.snapshot);
		const Point2D shift{to.x * frame.args.renderScale.x / still.desc().pixelAspect - (whole.x1 + whole.x2) / 2.0, to.y * frame.args.renderScale.y - (whole.y1 + whole.y2) / 2.0};
		// Transparent pixels have no part in a mean of premultiplied colors.
		if (Error e = premultiplyStageImage(frame, still)) {
			return e;
		}
		ResampleStage move;
		move.image = still;
		move.sourceFromDestination = Transform2D::translation({-shift.x, -shift.y});
		move.filter = ResampleFilter::Bilinear;
		if (Error e = runRenderStage(frame, std::move(move))) {
			return e;
		}
		PixelStage blend;
		blend.operation = PixelOperation::Blend;
		blend.image = stageOutput(frame);
		blend.original = still;
		blend.mix = static_cast<float>(opacity_.in(frame.snapshot));
		blend.destination = blend.image;
		blend.window = frame.args.renderWindow;
		if (Error e = runRenderStage(frame, std::move(blend))) {
			return e;
		}
		if (stageOutput(frame).desc().premultiplication != Premultiplication::Unpremultiplied) {
			return Error::none();
		}
		PixelStage divide;
		divide.operation = PixelOperation::Unpremultiply;
		return runRenderStage(frame, std::move(divide));
	}

private:
	Double2DParam offset_;
	DoubleParam opacity_;
};

void registerEffects()
{
	registerEffect<Shifter>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.shifter.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
