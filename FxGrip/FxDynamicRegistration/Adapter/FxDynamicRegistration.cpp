// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxDynamicRegistration on the FxGrip adapter: one bundle that builds the list of its effects when the
// host loads it.
#include "BrightnessPresets.hpp"

#include <ofxgrip/adapters/fxgrip/KernelEffect.hpp>
#include <ofxgrip/adapters/fxgrip/Plugin.hpp>

OFXGRIP_DECLARE_KERNEL(PresetKernel);
OFXGRIP_DECLARE_KERNEL(SimpleScaleKernel);

namespace {

using namespace ofxgrip;
using namespace ofxgrip::fxgrip;

enum : ParameterId {
	kBrightness = 1,
	kPresets = 2,
	kScale = 1,
};

EffectManifest manifest(const std::string& id, const std::string& uuid, const std::string& name, const std::string& description)
{
	EffectManifest m;
	m.identity.ofxId = "com.belisoful.ofxgrip.examples.fxdynamicregistration.adapter." + id;
	m.identity.uuid = uuid;
	m.identity.name = name + " (Adapter)";
	m.identity.grouping = "OfxGrip Examples/FxGrip";
	m.identity.description = description;
	m.version = Version{1, 0, 0};
	m.capabilities.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	return m;
}

/*! A brightness filter with a menu that animates it over the clip. */
class Brightness final : public KernelEffect {
public:
	Error onCreate() override
	{
		setChangeAction("managePreset", [this](ParameterId, Time time) { return applyPreset(time); });
		return KernelEffect::onCreate();
	}

private:
	Error applyPreset(Time time)
	{
		ParameterService& params = services().parameters();
		Value entry;
		if (Error e = params.get(kPresets, time, entry)) {
			return e;
		}
		const ClipTiming clip = services().time().clipTiming(kClipSource);
		const std::span<const double> preset = brightnessPreset(entry.toInt(0));
		const EditScope undo = edit("Change Preset");
		if (Error e = params.deleteAllKeyframes(kBrightness)) {
			return e;
		}
		if (preset.empty()) {
			return params.setCurrent(kBrightness, Value(1.0));
		}
		for (std::size_t i = 0; i < preset.size(); ++i) {
			const Time at = clip.first + (clip.last - clip.first) * static_cast<double>(i) / static_cast<double>(preset.size() - 1);
			if (Error e = params.set(kBrightness, at, Value(preset[i]))) {
				return e;
			}
		}
		return Error::none();
	}
};

/*! Scales the image about its center. */
class SimpleScale final : public KernelEffect {
public:
	void onKernelValues(const KernelProgram& kernel, const RenderSnapshot& snapshot, KernelValueMap& values) override
	{
		setKernelValue(values, kernel.metadata, "center", Value(center(snapshot.info().time)));
	}
	Error onRegionOfDefinition(const RegionArgs& args, const RenderSnapshot& snapshot, RectD& regionOfDefinition, bool& handled) override
	{
		if (const std::optional<RectD> source = nativeEffect().clip(kClipSource).regionOfDefinition(args.time)) {
			handled = true;
			regionOfDefinition = *scaling(args.time, snapshot).bounds(*source);
		}
		return Error::none();
	}
	Error onRegionsOfInterest(const RegionArgs& args, const RenderSnapshot& snapshot, std::map<std::string, RectD>& regions, bool& handled) override
	{
		handled = true;
		// A pixel of the output reads its neighbors in the source.
		RectD region = *scaling(args.time, snapshot).inverse()->bounds(args.regionOfInterest);
		region.x1 -= 1 / args.renderScale.x;
		region.y1 -= 1 / args.renderScale.y;
		region.x2 += 1 / args.renderScale.x;
		region.y2 += 1 / args.renderScale.y;
		regions[std::string(kClipSource)] = region;
		return Error::none();
	}

private:
	Point2D center(Time time)
	{
		const RectD source = nativeEffect().clip(kClipSource).regionOfDefinition(time).value_or(RectD{});
		return {(source.x1 + source.x2) / 2, (source.y1 + source.y2) / 2};
	}
	Transform2D scaling(Time time, const RenderSnapshot& snapshot)
	{
		const double scale = snapshot.number(kScale, 1);
		return Transform2D::scaling({scale, scale}).about(center(time));
	}
};

template <typename E>
std::unique_ptr<EffectFactory> factory(EffectManifest m, KernelRecord kernel)
{
	return std::make_unique<KernelEffectFactoryFor<E>>(std::move(m), std::vector<KernelRecord>{std::move(kernel)});
}

void registerPlugins()
{
	std::vector<std::unique_ptr<EffectFactory>> effects;
	effects.push_back(factory<Brightness>(manifest("brightness", "5B0B1E52-64C1-4C39-9B62-7C4C7F0A2D06", "Dynamic Registration Brightness", "A brightness filter with animated presets"), kernelRecordFor(OFXGRIP_KERNEL(PresetKernel))));
	effects.push_back(factory<SimpleScale>(manifest("scale", "5B0B1E52-64C1-4C39-9B62-7C4C7F0A2D07", "Simple Scale", "Scales the image about its center"), kernelRecordFor(OFXGRIP_KERNEL(SimpleScaleKernel))));
	for (std::unique_ptr<EffectFactory>& effect : effects) {
		PluginRegistry::instance().registerFactory(std::move(effect));
	}
}

}  // namespace

OFXGRIP_BUNDLE(registerPlugins)
