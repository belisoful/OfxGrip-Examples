// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Cutout: keeps the part of its layer inside a mask.
//
// Shows a path parameter. The user draws a mask with the host's own pen tool and picks it in the parameter.
// The render gets the mask at the frame's time, in the frame's pixels. A mask whose mode is None cuts nothing
// by itself. Premiere Pro has no masks for an effect, so the layer stays whole there.
#include "Outline.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/core/Path.hpp>

using namespace ofxgrip::aegrip;

namespace {

class Cutout final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Cutout (AEGrip)";
		descriptor.matchName = "BELI Cutout N";
		descriptor.category = "OfxGrip Examples/AEGrip";
	}
	void declareParams(ParamDeclarations& params) override { path_ = params.path(1, "Path"); }
	Error render(const RenderFrame& frame) const override
	{
		const PathData& path = frame.path(path_);
		if (path.empty()) {
			return frame.copy(kInput);
		}
		const std::vector<Point2D> points = path.withClosed(true).flattened();
		return frame.forEachPixel(kInput, [&](PixelF pixel, int x, int y) {
			pixel.a *= outline::coverage(points, x, y);
			return pixel;
		});
	}

private:
	PathParam path_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Cutout, "com.belisoful.ofxgrip.examples.aegrip.cutout.adapter")
