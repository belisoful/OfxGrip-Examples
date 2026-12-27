// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxBrightness as a native OpenFX effect. The kernel declares the slider and draws the frame.
#include <ofxgrip/ofx/archetypes/KernelImageEffect.hpp>
#include <ofxgrip/ofx/components/ColorSpaceMenu.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

using namespace ofxgrip;

OFXGRIP_DECLARE_KERNEL(BrightnessKernel);

namespace {

class FxBrightness final : public KernelImageEffect {
public:
	FxBrightness() : KernelImageEffect(programs()) {}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "FxBrightness (Native)";
		effect.grouping = "OfxGrip Examples/FxGrip";
		effect.description = "Sets the brightness\nof your footage.";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		// The kernel multiplies linear light, as Final Cut Pro's version does.
		effect.colourManagement = true;
	}
	void declare(ContextDescriptor& context) override { context.add<ColorSpaceMenu>(); }

private:
	static const KernelPrograms& programs()
	{
		static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(BrightnessKernel))});
		return kernels;
	}
};

void registerEffects()
{
	registerEffect<FxBrightness>({.identifier = "com.belisoful.ofxgrip.examples.fxbrightness.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
