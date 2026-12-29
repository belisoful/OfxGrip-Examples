// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// ColorGrid: nine colors tint nine parts of the frame.
//
// Shows parameters declared in a loop. Each cell is a color parameter, so the host shows its own color
// picker, and saves, copies, and animates each color. The AEGrip form keeps the nine in one value of its
// own type and draws a control for it, which OpenFX does not need here.
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

#include <algorithm>
#include <array>
#include <string>

using namespace ofxgrip;

namespace {

constexpr int kAcross = 3;
constexpr int kDown = 3;
/*! Row by row from the top left. */
constexpr std::array<const char*, kAcross * kDown> kPlaces{"Top Left", "Top", "Top Right", "Left", "Middle", "Right", "Bottom Left", "Bottom", "Bottom Right"};

class ColorGrid final : public FilterEffect {
protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "ColorGrid (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Tints nine parts of the frame";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	}
	void declare(ContextDescriptor& context) override
	{
		const GroupParam group = context.params().addGroup("grid").label("Color Grid");
		for (std::size_t i = 0; i < cells_.size(); ++i) {
			const double part = static_cast<double>(i) / static_cast<double>(cells_.size() - 1);
			const RGB color{part, 1 - part, i % 2 == 0 ? 1.0 : 0.0};
			cells_[i] = context.params().addRGB("cell" + std::to_string(i + 1)).label(kPlaces[i]).defaultValue(color).parent(group);
		}
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		std::array<RGB, kAcross * kDown> colors;
		for (std::size_t i = 0; i < colors.size(); ++i) {
			colors[i] = cells_[i].in(frame.snapshot);
		}
		const RectI& whole = source.view.desc.regionOfDefinition;
		return forEachPixel(frame, source, [&](PixelF in, int x, int y) {
			const int column = std::clamp((x - whole.x1) * kAcross / std::max(whole.width(), 1), 0, kAcross - 1);
			const int row = std::clamp((whole.y2 - 1 - y) * kDown / std::max(whole.height(), 1), 0, kDown - 1);
			const RGB& cell = colors[static_cast<std::size_t>(row * kAcross + column)];
			return PixelF{(in.r + static_cast<float>(cell.r)) / 2, (in.g + static_cast<float>(cell.g)) / 2, (in.b + static_cast<float>(cell.b)) / 2, in.a};
		});
	}

private:
	std::array<RGBParam, kAcross * kDown> cells_;
};

void registerEffects()
{
	registerEffect<ColorGrid>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.colorgrid.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
