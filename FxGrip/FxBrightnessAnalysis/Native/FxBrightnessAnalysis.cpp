// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxBrightnessAnalysis as a native OpenFX effect. The Analysis block runs the pass and saves its
// records with the project.
#include "FrameBrightness.hpp"

#include <ofxgrip/ofx/archetypes/KernelImageEffect.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/features/Analysis.hpp>

using namespace ofxgrip;

OFXGRIP_DECLARE_KERNEL(EqualizeKernel);

namespace {

class FxBrightnessAnalysis final : public KernelImageEffect {
public:
	FxBrightnessAnalysis() : KernelImageEffect(programs()) {}

	Error changed(const InstanceChangedArgs& change) override { return !change.isClip && change.name == kStartAnalysis ? startAnalysis() : Error::none(); }

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "FxBrightnessAnalysis (Native)";
		effect.grouping = "OfxGrip Examples/FxGrip";
		effect.description = "Gives every frame the same brightness";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	}
	void declare(ContextDescriptor& context) override { analysis_ = &context.add<Analysis>(); }
	void computeValues(const KernelProgram& program, const RenderSnapshot& snapshot, KernelValueMap& values) const override
	{
		setKernelValue(values, program.metadata, "gain", Value(brightnessGain(analysis_->recordAt(snapshot.info().time), snapshot.number(kBrightness, 0.5))));
		setKernelValue(values, program.metadata, "weights", Value(brightnessWeights()));
	}

private:
	enum : ParameterId {
		kBrightness = 2,
	};
	bool isOn(const char* name) const
	{
		Value value;
		return params().read(params().handle(name).id, std::nullopt, value).ok() && value.toBool(false);
	}
	Error startAnalysis()
	{
		const ClipTiming timing = clip(kClipSource).timing();
		AnalysisRequest request;
		request.clip = isOn(kUseImageWell) ? kImageWell : std::string(kClipSource);
		request.first = timing.first;
		request.last = timing.last;
		request.backward = isOn(kBackwards);
		return analysis_->run(*this, request, [](const ImageView& frame, Time, long, Bytes& record, bool& store) {
			record = brightnessRecord(frame);
			store = true;
			return Error::none();
		}).error;
	}
	static const KernelPrograms& programs()
	{
		static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(EqualizeKernel))});
		return kernels;
	}

	Analysis* analysis_{nullptr};
};

void registerEffects()
{
	registerEffect<FxBrightnessAnalysis>({.identifier = "com.belisoful.ofxgrip.examples.fxbrightnessanalysis.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
