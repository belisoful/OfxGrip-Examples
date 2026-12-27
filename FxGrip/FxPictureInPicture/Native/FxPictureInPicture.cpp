// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxPictureInPicture as a native OpenFX effect. The kernel declares the image, its place, and its scale.
#include <ofxgrip/ofx/archetypes/KernelImageEffect.hpp>
#include <ofxgrip/ofx/components/ColorSpaceMenu.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

using namespace ofxgrip;

OFXGRIP_DECLARE_KERNEL(OverlayKernel);

namespace {

class FxPictureInPicture final : public KernelImageEffect {
public:
	FxPictureInPicture() : KernelImageEffect(programs()) {}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "FxPictureInPicture (Native)";
		effect.grouping = "OfxGrip Examples/FxGrip";
		effect.description = "Places a second image over the clip";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		effect.colourManagement = true;
	}
	void declare(ContextDescriptor& context) override { context.add<ColorSpaceMenu>(); }

private:
	static const KernelPrograms& programs()
	{
		static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(OverlayKernel))});
		return kernels;
	}
};

void registerEffects()
{
	registerEffect<FxPictureInPicture>({.identifier = "com.belisoful.ofxgrip.examples.fxpictureinpicture.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
