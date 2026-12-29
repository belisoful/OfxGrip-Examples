// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Invert ProcAmp: inverts the colors, then changes their brightness, contrast, hue, and saturation.
//
// Shows one kernel for the CPU and each GPU: `KernelImageEffect` picks the build for the frame the host
// hands over. The kernel takes what the parameters come to (`computeValues`), and `Unpremultiply` gives
// it straight color on every one of them.
#include <ofxgrip/ofx/archetypes/KernelImageEffect.hpp>
#include <ofxgrip/ofx/components/Unpremultiply.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/ext/Resolve.hpp>

#include <cmath>
#include <numbers>

using namespace ofxgrip;

OFXGRIP_DECLARE_KERNEL(ProcAmpKernel);

namespace {

class InvertProcAmp final : public KernelImageEffect {
public:
	InvertProcAmp() : KernelImageEffect(programs()) {}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Invert ProcAmp (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.description = "Inverts the colors and adjusts them";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		resolve::declareNoSpatialAwareness(effect);
	}
	void declare(ContextDescriptor& context) override
	{
		ParamSetDescriptor& params = context.params();
		brightness_ = params.addDouble("brightness").label("Brightness").range(-100, 100);
		contrast_ = params.addDouble("contrast").label("Contrast").defaultValue(100).range(0, 200);
		hue_ = params.addDouble("hue").label("Hue").doubleType(DoubleType::Angle);
		saturation_ = params.addDouble("saturation").label("Saturation").defaultValue(100).range(0, 200);
		context.add<Unpremultiply>(UnpremultiplyOptions{.parameter = false});
	}
	void computeValues(const KernelProgram& program, const RenderSnapshot& snapshot, KernelValueMap& values) const override
	{
		const double hue = hue_.in(snapshot) * std::numbers::pi / 180;
		const double saturation = saturation_.in(snapshot) / 100;
		setKernelValue(values, program.metadata, "brightness", Value(brightness_.in(snapshot) / 100));
		setKernelValue(values, program.metadata, "contrast", Value(contrast_.in(snapshot) / 100));
		setKernelValue(values, program.metadata, "hueCosine", Value(std::cos(hue) * saturation));
		setKernelValue(values, program.metadata, "hueSine", Value(std::sin(hue) * saturation));
	}

private:
	static const KernelPrograms& programs()
	{
		static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(ProcAmpKernel))});
		return kernels;
	}

	DoubleParam brightness_;
	DoubleParam contrast_;
	DoubleParam hue_;
	DoubleParam saturation_;
};

void registerEffects()
{
	registerEffect<InvertProcAmp>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.invertprocamp.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
