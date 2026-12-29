// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Fx3DBox: draws a box in 3D.
//
// Shows a kernel of the effect's own in the scene of the `Space` feature. The feature declares a camera and
// reads it, or reads the composition's camera in After Effects. The effect gives the kernel its rays.
#include "Box.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>
#include <ofxgrip/adapters/aegrip/features/Space.hpp>

OFXGRIP_DECLARE_KERNEL(BoxKernel);

using namespace ofxgrip::aegrip;

namespace {

class Fx3DBox final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Fx3DBox (AEGrip)";
		descriptor.matchName = "BELI Fx3DBox N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Draws a box in 3D";
		descriptor.readsTransparentPixels = true;
		descriptor.rendersOnGpu = true;
		space_ = &descriptor.add<Space>(SpaceOptions{.firstId = 1, .lightCount = 0, .drawsLayer = false});
	}
	void declareParams(ParamDeclarations& params) override { space_->declare(params); }
	Error preRender(PreRender& pre) const override { return space_->request(pre, std::nullopt); }
	Error render(const RenderFrame& frame) const override
	{
		const RenderInfo& info = frame.info();
		return kernel_.run(frame, {.inputs = box::boxValues(Space::scene(frame.snapshot()), info.layerWidth / info.downsample.x * info.pixelAspect, info.layerHeight / info.downsample.y), .sources = {}});
	}

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(BoxKernel), KernelAlpha::Premultiplied};
	Space* space_{nullptr};
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Fx3DBox, "com.belisoful.ofxgrip.examples.aegrip.fx3dbox.adapter")
