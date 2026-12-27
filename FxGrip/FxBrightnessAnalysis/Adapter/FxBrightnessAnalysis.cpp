// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxBrightnessAnalysis on the FxGrip adapter: a button measures every frame, and the render reads the
// record of its own frame.
#include "FrameBrightness.hpp"

#include <ofxgrip/adapters/fxgrip/KernelEffect.hpp>
#include <ofxgrip/adapters/fxgrip/Plugin.hpp>

OFXGRIP_DECLARE_KERNEL(EqualizeKernel);

namespace {

using namespace ofxgrip;
using namespace ofxgrip::fxgrip;

EffectManifest manifest()
{
	EffectManifest m;
	m.identity.ofxId = "com.belisoful.ofxgrip.examples.fxbrightnessanalysis.adapter";
	m.identity.uuid = "5B0B1E52-64C1-4C39-9B62-7C4C7F0A2D08";
	m.identity.name = "FxBrightnessAnalysis (Adapter)";
	m.identity.grouping = "OfxGrip Examples/FxGrip";
	m.identity.description = "Gives every frame the same brightness";
	m.version = Version{1, 0, 0};
	m.capabilities.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	m.properties["analysis"] = Value(true);
	return m;
}

class FxBrightnessAnalysis final : public KernelEffect {
public:
	Error onCreate() override
	{
		setClickAction("clickStartAnalysis", [this](ParameterId, Time) { return startAnalysis(); });
		return KernelEffect::onCreate();
	}
	Error onAnalyzeFrame(const ImageView& frame, Time, long, Bytes& record, bool& store) override
	{
		record = brightnessRecord(frame);
		store = true;
		return Error::none();
	}
	void onKernelValues(const KernelProgram& kernel, const RenderSnapshot& snapshot, KernelValueMap& values) override
	{
		setKernelValue(values, kernel.metadata, "gain", Value(brightnessGain(analysisRecordAt(snapshot.info().time), snapshot.number(kBrightness, 0.5))));
		setKernelValue(values, kernel.metadata, "weights", Value(brightnessWeights()));
	}

private:
	enum : ParameterId {
		kBrightness = 2,
	};
	bool isOn(const char* key)
	{
		Value value;
		ParameterService& params = services().parameters();
		return params.getCurrent(params.idForKey(key), value).ok() && value.toBool(false);
	}
	Error startAnalysis()
	{
		const ClipTiming timing = services().time().clipTiming(kClipSource);
		AnalysisRequest request;
		request.clip = isOn(kUseImageWell) ? kImageWell : std::string(kClipSource);
		request.first = timing.first;
		request.last = timing.last;
		request.backward = isOn(kBackwards);
		return runAnalysis(request).error;
	}
};

void registerPlugins()
{
	PluginRegistry::instance().registerFactory(std::make_unique<KernelEffectFactoryFor<FxBrightnessAnalysis>>(manifest(), std::vector<KernelRecord>{kernelRecordFor(OFXGRIP_KERNEL(EqualizeKernel))}));
}

}  // namespace

OFXGRIP_BUNDLE(registerPlugins)
