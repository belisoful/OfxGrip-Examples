// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxTimeCodeGenerator as native OpenFX effects: a generator, a filter, and a filter with an image well
// that show a time code. The effect draws the text and hands the image to the kernel.
#include "TimeCodeText.hpp"

#include <ofxgrip/ofx/archetypes/KernelImageEffect.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>

using namespace ofxgrip;

OFXGRIP_DECLARE_KERNEL(TimeCodeKernel);
OFXGRIP_DECLARE_KERNEL(TimeCodeWellKernel);

namespace {

const KernelPrograms& timeCodeKernel()
{
	static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(TimeCodeKernel))});
	return kernels;
}

const KernelPrograms& timeCodeWellKernel()
{
	static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(TimeCodeWellKernel))});
	return kernels;
}

void configureShared(EffectDescriptor& effect, const char* label)
{
	effect.label = label;
	effect.grouping = "OfxGrip Examples/FxGrip";
	effect.description = "Shows a time code";
	effect.frameVarying = true;
	effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
}

void setText(KernelImageMap& images, const KernelProgram& program, const std::string& timeCode, const RenderSnapshot& snapshot)
{
	if (const std::optional<ImageBuffer> image = timeCodeImage(timeCode, snapshot)) {
		setKernelImage(images, program.metadata, "text", *image);
	}
}

/*! Its image is the box of the time code. */
class TimeCodeGenerator final : public KernelImageGenerator {
public:
	TimeCodeGenerator() : KernelImageGenerator(timeCodeKernel()) {}
	std::optional<RectD> regionOfDefinition(const RegionArgs&, const RenderSnapshot& snapshot) override { return timeCodeBox(timelineTimeCode(snapshot.info()), snapshot); }

protected:
	bool userPicksExtent() const override { return false; }
	void configure(EffectDescriptor& effect) override { configureShared(effect, "Time Code Generator (Native)"); }
	void computeImages(const KernelProgram& program, const RenderSnapshot& snapshot, KernelImageMap& images) const override { setText(images, program, timelineTimeCode(snapshot.info()), snapshot); }
};

class TimeCode : public KernelImageEffect {
public:
	explicit TimeCode(const KernelPrograms& kernels = timeCodeKernel()) : KernelImageEffect(kernels) {}
	/*! The output keeps the size of the source, wherever the text is. */
	std::optional<RectD> regionOfDefinition(const RegionArgs&, const RenderSnapshot&) override { return std::nullopt; }

protected:
	virtual const char* frameRateLabel() const { return "Frame Rate"; }
	void configure(EffectDescriptor& effect) override { configureShared(effect, "Time Code Filter (Native)"); }
	void declare(ContextDescriptor& context) override
	{
		ChoiceBuilder menu = context.params().addChoice("frameRate").label(frameRateLabel()).id(kFrameRate);
		for (const std::string_view name : standardFrameRateNames()) {
			menu.option(std::string(name));
		}
		menu.defaultIndex(static_cast<int>(StandardFrameRate::Fps29_97));
	}
	void computeImages(const KernelProgram& program, const RenderSnapshot& snapshot, KernelImageMap& images) const override { setText(images, program, footageTimeCode(snapshot), snapshot); }
};

class TimeCodeImageWell final : public TimeCode {
public:
	TimeCodeImageWell() : TimeCode(timeCodeWellKernel()) {}
	std::optional<ClipRegions> regionsOfInterest(const RegionArgs& args, const RenderSnapshot&) override
	{
		const std::optional<RectD> well = clip("well").regionOfDefinition(args.time);
		return well ? std::optional<ClipRegions>(ClipRegions{{"well", *well}}) : std::nullopt;
	}

protected:
	const char* frameRateLabel() const override { return "Image Well Frame Rate"; }
	void configure(EffectDescriptor& effect) override { configureShared(effect, "Time Code Image Well (Native)"); }
	void computeValues(const KernelProgram& program, const RenderSnapshot& snapshot, KernelValueMap& values) const override
	{
		const Time time = snapshot.info().time;
		setWellValues(values, program.metadata, clip(kClipSource).regionOfDefinition(time), clip("well").regionOfDefinition(time));
	}
};

void registerEffects()
{
	const std::string id = "com.belisoful.ofxgrip.examples.fxtimecodegenerator.native.";
	registerEffect<TimeCodeGenerator>({.identifier = id + "generator"});
	registerEffect<TimeCode>({.identifier = id + "filter"});
	registerEffect<TimeCodeImageWell>({.identifier = id + "imagewell"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
