// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxDynamicRegistration as native OpenFX effects: one bundle that builds the list of its effects when
// the host loads it. Simple Scale gives the base class a matrix, and draws with no kernel of its own.
#include "BrightnessPresets.hpp"

#include <ofxgrip/ofx/archetypes/KernelImageEffect.hpp>
#include <ofxgrip/ofx/archetypes/TransformEffect.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/effect/RenderStage.hpp>

using namespace ofxgrip;

OFXGRIP_DECLARE_KERNEL(PresetKernel);

namespace {

void configureShared(EffectDescriptor& effect, const std::string& name, const std::string& description)
{
	effect.label = name + " (Native)";
	effect.grouping = "OfxGrip Examples/FxGrip";
	effect.description = description;
	effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
}

/*! A brightness filter with a menu that animates it over the clip. */
class Brightness final : public KernelImageEffect {
public:
	Brightness() : KernelImageEffect(programs()) {}

	Error changed(const InstanceChangedArgs& change) override
	{
		if (change.isClip || change.name != "Presets" || change.reason == ChangeReason::TimeChanged) {
			return Error::none();
		}
		const ParamHandle brightness = params().handle("brightness");
		const ClipTiming clip = this->clip(kClipSource).timing();
		Value entry;
		if (Error e = params().read(params().handle("Presets").id, change.time, entry)) {
			return e;
		}
		const std::span<const double> preset = brightnessPreset(entry.toInt(0));
		const ParamSet::Edit undo(params(), "Change Preset");
		if (Error e = params().deleteAllKeys(brightness)) {
			return e;
		}
		if (preset.empty()) {
			return params().write(brightness.id, std::nullopt, Value(1.0));
		}
		for (std::size_t i = 0; i < preset.size(); ++i) {
			const Time at = clip.first + (clip.last - clip.first) * static_cast<double>(i) / static_cast<double>(preset.size() - 1);
			if (Error e = params().write(brightness.id, at, Value(preset[i]))) {
				return e;
			}
		}
		return Error::none();
	}

protected:
	void configure(EffectDescriptor& effect) override { configureShared(effect, "Dynamic Registration Brightness", "A brightness filter with animated presets"); }

private:
	static const KernelPrograms& programs()
	{
		static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(PresetKernel))});
		return kernels;
	}
};

/*! Scales the image about its center. */
class SimpleScale final : public TransformEffect {
public:
	Transform2D transform(const RenderSnapshot& snapshot) const override
	{
		const RectD source = clip(kClipSource).regionOfDefinition(snapshot.info().time).value_or(RectD{});
		const double scale = scale_.in(snapshot, 1);
		return Transform2D::scaling({scale, scale}).about({(source.x1 + source.x2) / 2, (source.y1 + source.y2) / 2});
	}
	ResampleFilter resampleFilter(const RenderSnapshot&) const override { return ResampleFilter::Bilinear; }

protected:
	void configure(EffectDescriptor& effect) override
	{
		configureShared(effect, "Simple Scale", "Scales the image about its center");
		effect.metalRender = renderStageRunsOn(GpuApi::Metal);
		effect.openCLRender = renderStageRunsOn(GpuApi::OpenCL);
		effect.cudaRender = renderStageRunsOn(GpuApi::Cuda);
	}
	void declare(ContextDescriptor& context) override
	{
		scale_ = context.params().addDouble("scale").label("Scale").defaultValue(1.5).range(0.001, 100).displayRange(0.001, 10).increment(0.1).doubleType(DoubleType::Scale);
	}

private:
	DoubleParam scale_;
};

void registerEffects()
{
	const std::string id = "com.belisoful.ofxgrip.examples.fxdynamicregistration.native.";
	const struct {
		const char* name;
		int (*add)(EffectRegistration);
	} effects[] = {{"brightness", registerEffect<Brightness>}, {"scale", registerEffect<SimpleScale>}};
	for (const auto& effect : effects) {
		effect.add({.identifier = id + effect.name});
	}
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
