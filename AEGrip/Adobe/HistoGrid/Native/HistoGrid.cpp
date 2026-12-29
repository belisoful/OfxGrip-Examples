// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// HistoGrid: gives each cell of a grid the mean color of its pixels.
//
// Shows an effect that needs its whole source for each pixel: it asks for all of it
// (`regionsOfInterest`) and takes no tiles. A button measures the current frame outside of a render
// (`ClipInstance::image`), and shows the result in the plug-in's window.
#include "CellGrid.hpp"

#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/features/EffectWindow.hpp>

#include <algorithm>
#include <memory>

using namespace ofxgrip;
using namespace cell_grid;

namespace {

class HistoGrid final : public FilterEffect {
public:
	Error changed(const InstanceChangedArgs& change) override { return change.name == measure_.name ? showColors() : Error::none(); }
	std::optional<ClipRegions> regionsOfInterest(const RegionArgs& args, const RenderSnapshot&) override
	{
		const std::optional<RectD> whole = clip(kClipSource).regionOfDefinition(args.time);
		return whole ? std::optional<ClipRegions>(ClipRegions{{kClipSource, *whole}}) : std::nullopt;
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "HistoGrid (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Gives each cell of a grid the mean color of its pixels";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		effect.tiles = false;
	}
	void declare(ContextDescriptor& context) override
	{
		measure_ = context.params().addPushButton("measure").label("Measure This Frame...");
		window_ = &context.add<EffectWindow>();
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const RectI& whole = source.view.desc.regionOfDefinition;
		const CellGrid grid = measure(source.view, whole);
		// The column of the pixel to the right, as the AEGrip form has it.
		const auto cellOf = [](int at, int cells, int size) { return std::clamp(((at + 1) * cells - 1) / std::max(size, 1), 0, cells - 1); };
		return forEachPixel(frame, [&](int x, int y) {
			const RGB& color = grid.cell(cellOf(x - whole.x1, kAcross, whole.width()), cellOf(whole.y2 - 1 - y, kDown, whole.height()));
			return PixelF{static_cast<float>(color.r), static_cast<float>(color.g), static_cast<float>(color.b), readPixel(source.view, x, y).a};
		});
	}

private:
	Error showColors()
	{
		HostFrame frame;
		if (Error e = clip(kClipSource).image(host().time().currentTime(), frame)) {
			return e;
		}
		const CellGrid grid = measure(frame.view, frame.view.desc.regionOfDefinition);
		constexpr WindowSize size{kSide, kSide};
		if (view_ == nullptr) {
			view_ = std::make_shared<GridView>();
			window_->setContentView(makeContentView(view_, size));
		}
		view_->setGrid(grid);
		return window_->present(size);
	}

	ButtonParam measure_;
	EffectWindow* window_{nullptr};
	std::shared_ptr<GridView> view_;
};

void registerEffects()
{
	registerEffect<HistoGrid>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.histogrid.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
