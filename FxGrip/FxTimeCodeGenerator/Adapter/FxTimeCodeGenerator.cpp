// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxTimeCodeGenerator on the FxGrip adapter: a generator, a filter, and a filter with an image well that
// show a time code. The effect draws the text and hands the image to the kernel.
#include "TimeCodeText.hpp"

#include <ofxgrip/adapters/fxgrip/KernelEffect.hpp>
#include <ofxgrip/adapters/fxgrip/Plugin.hpp>

OFXGRIP_DECLARE_KERNEL(TimeCodeKernel);
OFXGRIP_DECLARE_KERNEL(TimeCodeWellKernel);

namespace {

using namespace ofxgrip;
using namespace ofxgrip::fxgrip;

EffectManifest manifest(const std::string& id, const std::string& uuid, const std::string& name)
{
	EffectManifest m;
	m.identity.ofxId = "com.belisoful.ofxgrip.examples.fxtimecodegenerator.adapter." + id;
	m.identity.uuid = uuid;
	m.identity.name = name + " (Adapter)";
	m.identity.grouping = "OfxGrip Examples/FxGrip";
	m.identity.description = "Shows a time code";
	m.version = Version{1, 0, 0};
	m.capabilities.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	m.capabilities.frameVarying = true;
	return m;
}

ParameterSpec frameRateMenu(const char* label)
{
	std::vector<ChoiceOption> rates;
	for (const std::string_view name : standardFrameRateNames()) {
		rates.push_back({std::string(name), std::string(name)});
	}
	return ParameterSpec::menuParam(kFrameRate, "frameRate", label, std::move(rates), static_cast<int>(StandardFrameRate::Fps29_97));
}

class TimeCode : public KernelEffect {
public:
	virtual std::string timeCode(const RenderSnapshot& snapshot) const { return footageTimeCode(snapshot); }
	void onKernelImages(const KernelProgram& kernel, const RenderSnapshot& snapshot, KernelImageMap& images) override
	{
		if (const std::optional<ImageBuffer> image = timeCodeImage(timeCode(snapshot), snapshot)) {
			setKernelImage(images, kernel.metadata, "text", *image);
		}
	}
	/*! The output keeps the size of the source, wherever the text is. */
	Error onRegionOfDefinition(const RegionArgs&, const RenderSnapshot&, RectD&, bool&) override { return Error::none(); }
};

class TimeCodeGenerator final : public TimeCode {
public:
	std::string timeCode(const RenderSnapshot& snapshot) const override { return timelineTimeCode(snapshot.info()); }
	Error onRegionOfDefinition(const RegionArgs&, const RenderSnapshot& snapshot, RectD& regionOfDefinition, bool& handled) override
	{
		if (const std::optional<RectD> box = timeCodeBox(timeCode(snapshot), snapshot)) {
			regionOfDefinition = *box;
			handled = true;
		}
		return Error::none();
	}
};

class TimeCodeImageWell final : public TimeCode {
public:
	void onKernelValues(const KernelProgram& kernel, const RenderSnapshot& snapshot, KernelValueMap& values) override
	{
		const Time time = snapshot.info().time;
		setWellValues(values, kernel.metadata, nativeEffect().clip(kClipSource).regionOfDefinition(time), nativeEffect().clip("well").regionOfDefinition(time));
	}
	Error onRegionsOfInterest(const RegionArgs& args, const RenderSnapshot&, std::map<std::string, RectD>& regions, bool& handled) override
	{
		if (const std::optional<RectD> well = nativeEffect().clip("well").regionOfDefinition(args.time)) {
			regions["well"] = *well;
			handled = true;
		}
		return Error::none();
	}
};

template <typename E>
void add(EffectManifest m, KernelRecord kernel)
{
	PluginRegistry::instance().registerFactory(std::make_unique<KernelEffectFactoryFor<E>>(std::move(m), std::vector<KernelRecord>{std::move(kernel)}));
}

void registerPlugins()
{
	EffectManifest generator = manifest("generator", "5B0B1E52-64C1-4C39-9B62-7C4C7F0A2D09", "Time Code Generator");
	generator.identity.kind = EffectKind::Generator;
	// Resolve's Color page takes a generator only with this context.
	generator.identity.extraContexts = {EffectKind::General};
	add<TimeCodeGenerator>(std::move(generator), kernelRecordFor(OFXGRIP_KERNEL(TimeCodeKernel)));

	EffectManifest filter = manifest("filter", "5B0B1E52-64C1-4C39-9B62-7C4C7F0A2D0A", "Time Code Filter");
	filter.parameters.push_back(frameRateMenu("Frame Rate"));
	add<TimeCode>(std::move(filter), kernelRecordFor(OFXGRIP_KERNEL(TimeCodeKernel)));

	EffectManifest well = manifest("imagewell", "5B0B1E52-64C1-4C39-9B62-7C4C7F0A2D0B", "Time Code Image Well");
	well.parameters.push_back(frameRateMenu("Image Well Frame Rate"));
	add<TimeCodeImageWell>(std::move(well), kernelRecordFor(OFXGRIP_KERNEL(TimeCodeWellKernel)));
}

}  // namespace

OFXGRIP_BUNDLE(registerPlugins)
