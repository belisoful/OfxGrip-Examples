// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// PathMaster: fills a closed path with a color and lays the picture over it.
//
// Shows a path parameter (`addPath`) and its editor: with `PathPart` the user draws the path in the viewer
// corner by corner, and moves, adds, and removes points. A project keeps the path and its keyframes. OpenFX
// draws no mask, so the effect works out the soft edge (`pathCoverage`). The project also keeps how often the user changed the color (`InstanceValue`).
#include <ofxgrip/core/Codec.hpp>
#include <ofxgrip/core/Overlay.hpp>
#include <ofxgrip/core/OverlayPath.hpp>
#include <ofxgrip/core/Path.hpp>
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/InstanceValue.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

using namespace ofxgrip;

namespace {

/*! How often the user changed the color. */
struct Changes {
	std::uint32_t count{0};
	void write(ByteWriter& out) const { out.u32(count); }
	bool read(ByteReader& in) { return in.u32(count); }
};

class PathMaster final : public FilterEffect {
public:
	Error changed(const InstanceChangedArgs& change) override
	{
		if (change.reason != ChangeReason::UserEdited) {
			return Error::none();
		}
		return change.name == start_.name ? startPath(change.time) : change.name == color_.name ? countChange() : Error::none();
	}
	std::unique_ptr<OverlayControl> createOverlay(OverlayParameters& parameters) override
	{
		auto control = std::make_unique<OverlayControl>(parameters);
		control->addPart(std::make_unique<PathPart>(1, path_.id, kPathPartAll | static_cast<std::uint8_t>(PathPartOption::Drawing)));
		return control;
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "PathMaster (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Fills a path with a color under the image";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		effect.overlay = true;
	}
	void declare(ContextDescriptor& context) override
	{
		ParamSetDescriptor& params = context.params();
		path_ = params.addPath("path").label("Path");
		start_ = params.addPushButton("newPath").label("New Path").hint("Draws a rectangle in the viewer to start from");
		color_ = params.addRGB("color").label("Color").defaultValue({1, 0, 0});
		featherX_ = params.addDouble("featherX").label("X Feather").defaultValue(100).range(0, 100);
		featherY_ = params.addDouble("featherY").label("Y Feather").defaultValue(100).range(0, 100);
		inverts_ = params.addBoolean("invert").label("Invert");
		opacity_ = params.addPercent("opacity").label("Opacity").defaultValue(1);
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const RGB color = color_.in(frame.snapshot);
		const auto fill = [&](const PixelF& under, float cover) {
			// Half the color over the picture, and the color alone where the picture is transparent.
			const float alpha = under.a + cover * (1 - under.a);
			const auto half = [&](float top, double matte) {
				const auto bottom = static_cast<float>(matte);
				const float over = alpha > 0 ? (top * under.a + bottom * cover * (1 - under.a)) / alpha : 0;
				return (over + bottom) / 2;
			};
			return PixelF{half(under.r, color.r), half(under.g, color.g), half(under.b, color.b), alpha};
		};
		const PathData path = path_.in(frame.snapshot);
		if (path.empty() || !path.closed()) {
			return forEachPixel(frame, [&](int x, int y) { return fill(readPixel(source.view, x, y), 0); });
		}
		const Point2D scale{frame.args.renderScale.x / frame.output.desc.pixelAspect, frame.args.renderScale.y};
		std::vector<Point2D> outline = path.flattened();
		for (Point2D& point : outline) {
			point = {point.x * scale.x, point.y * scale.y};
		}
		const Point2D feather{featherX_.in(frame.snapshot) * scale.x, featherY_.in(frame.snapshot) * scale.y};
		const bool inverts = inverts_.in(frame.snapshot);
		const auto opacity = static_cast<float>(opacity_.in(frame.snapshot));
		return forEachPixel(frame, [&](int x, int y) {
			const float inside = pathCoverage(outline, {x + 0.5, y + 0.5}, feather);
			return fill(readPixel(source.view, x, y), (inverts ? 1 - inside : inside) * opacity);
		});
	}

private:
	/*! Puts a rectangle in the middle of the picture. */
	Error startPath(Time time)
	{
		const std::optional<RectD> region = clip(kClipSource).regionOfDefinition(time);
		const Point2D size = host().time().projectSize();
		const RectD r = region.value_or(RectD{0, 0, size.x, size.y});
		const double x = r.width() / 4;
		const double y = r.height() / 4;
		const std::array<Point2D, 4> corners{{{r.x1 + x, r.y1 + y}, {r.x2 - x, r.y1 + y}, {r.x2 - x, r.y2 - y}, {r.x1 + x, r.y2 - y}}};
		return params().set(path_, PathData::fromLocations(corners, true));
	}
	/*! Counts the changes of the color. */
	Error countChange()
	{
		Changes changes = changes_.get(host());
		++changes.count;
		return changes_.set(host(), changes);
	}

	const InstanceValue<Changes> changes_{"colorChanges"};
	PathParam path_;
	ButtonParam start_;
	RGBParam color_;
	DoubleParam featherX_;
	DoubleParam featherY_;
	BooleanParam inverts_;
	DoubleParam opacity_;
};

void registerEffects()
{
	registerEffect<PathMaster>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.pathmaster.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
