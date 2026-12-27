// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Fx3DBox as a native OpenFX effect: a generator that draws a box in 3D.
#include "Box.hpp"

#include <ofxgrip/ofx/archetypes/KernelImageEffect.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

using namespace ofxgrip;

OFXGRIP_DECLARE_KERNEL(BoxKernel);

namespace {

class Fx3DBox final : public KernelImageGenerator {
public:
	Fx3DBox() : KernelImageGenerator(programs()) {}

protected:
	bool userPicksExtent() const override { return false; }
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Fx3DBox (Native)";
		effect.grouping = "OfxGrip Examples/FxGrip";
		effect.description = "Draws a box in 3D";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	}
	void declare(ContextDescriptor& context) override { context.add<SceneCapture>(0u); }
	void computeValues(const KernelProgram& program, const RenderSnapshot& snapshot, KernelValueMap& values) const override { box::setBoxValues(values, program.metadata, snapshot); }

private:
	static const KernelPrograms& programs()
	{
		static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(BoxKernel))});
		return kernels;
	}
};

void registerEffects()
{
	registerEffect<Fx3DBox>({.identifier = "com.belisoful.ofxgrip.examples.fx3dbox.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
