// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxTemporalBlur as a native OpenFX effect. The kernel declares the slider and the frames it reads.
#include <ofxgrip/ofx/archetypes/KernelImageEffect.hpp>
#include <ofxgrip/ofx/components/ColorSpaceMenu.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

using namespace ofxgrip;

OFXGRIP_DECLARE_KERNEL(TemporalKernel);

namespace {

class FxTemporalBlur final : public KernelImageEffect {
public:
	FxTemporalBlur() : KernelImageEffect(programs()) {}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "FxTemporalBlur (Native)";
		effect.grouping = "OfxGrip Examples/FxGrip";
		effect.description = "Blends three frames";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		effect.colourManagement = true;
	}
	void declare(ContextDescriptor& context) override { context.add<ColorSpaceMenu>(); }

private:
	static const KernelPrograms& programs()
	{
		static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(TemporalKernel))});
		return kernels;
	}
};

void registerEffects()
{
	registerEffect<FxTemporalBlur>({.identifier = "com.belisoful.ofxgrip.examples.fxtemporalblur.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
