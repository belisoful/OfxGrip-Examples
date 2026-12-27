// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxShape as a native OpenFX effect. The kernel declares where it draws, so the output grows to hold
// the shapes.
#include "ShapeOverlay.hpp"

#include <ofxgrip/ofx/archetypes/KernelImageEffect.hpp>
#include <ofxgrip/ofx/components/ColorSpaceMenu.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

using namespace ofxgrip;

OFXGRIP_DECLARE_KERNEL(ShapeKernel);

namespace {

class FxShape final : public KernelImageEffect {
public:
	FxShape() : KernelImageEffect(programs()) {}
	std::unique_ptr<OverlayControl> createOverlay(OverlayParameters& parameters) override { return shapeOverlay(parameters); }

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "FxShape (Native)";
		effect.grouping = "OfxGrip Examples/FxGrip";
		effect.description = "Draws a rectangle and a circle that move in the viewer";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		effect.colourManagement = true;
		effect.overlay = true;
	}
	void declare(ContextDescriptor& context) override { context.add<ColorSpaceMenu>(); }

private:
	static const KernelPrograms& programs()
	{
		static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(ShapeKernel))});
		return kernels;
	}
};

void registerEffects()
{
	registerEffect<FxShape>({.identifier = "com.belisoful.ofxgrip.examples.fxshape.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
