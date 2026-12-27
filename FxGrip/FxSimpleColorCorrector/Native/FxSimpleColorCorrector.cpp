// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxSimpleColorCorrector as a native OpenFX effect: multiplies the image by a color picked on a wheel in
// the plug-in's window.
#include "HueSaturation.hpp"

#include <ofxgrip/ofx/archetypes/KernelImageEffect.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/features/EffectWindow.hpp>
#include <ofxgrip/ofx/features/InstanceTracker.hpp>
#include <ofxgrip/ofx/features/Localization.hpp>

using namespace ofxgrip;
using namespace color_corrector;

OFXGRIP_DECLARE_KERNEL(ColorKernel);

namespace {

class FxSimpleColorCorrector final : public KernelImageEffect {
public:
	FxSimpleColorCorrector() : KernelImageEffect(programs()) {}

	Error changed(const InstanceChangedArgs& change) override
	{
		if (wheel_ != nullptr) {
			wheel_->setValue(current());
		}
		if (change.isClip) {
			return Error::none();
		}
		if (change.name == "showWindow") {
			return showWindow();
		}
		if (change.name == "closeWindow") {
			window_->close();
		} else if (change.name == "nextInstance") {
			return goToInstance(true);
		} else if (change.name == "previousInstance") {
			return goToInstance(false);
		}
		return Error::none();
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "FxSimpleColorCorrector (Native)";
		effect.grouping = "OfxGrip Examples/FxGrip";
		effect.description = "FxSimpleColorCorrector::Description";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		Localization::localize(effect);
	}
	void declare(ContextDescriptor& context) override
	{
		context.add<Localization>();
		window_ = &context.add<EffectWindow>();
		tracker_ = &context.add<InstanceTracker>();
	}
	void computeValues(const KernelProgram& program, const RenderSnapshot& snapshot, KernelValueMap& values) const override
	{
		setKernelValue(values, program.metadata, "color", Value(HueSaturation::fromText(snapshot.string(kHueSaturation)).color(snapshot.number(kValue, 1))));
	}

private:
	static const KernelPrograms& programs()
	{
		static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(ColorKernel))});
		return kernels;
	}
	HueSaturation current() const
	{
		Value value;
		static_cast<void>(params().read(kHueSaturation, std::nullopt, value));
		return HueSaturation::fromValue(value);
	}
	Error showWindow()
	{
		if (wheel_ == nullptr) {
			wheel_ = std::make_shared<HueSaturationWheel>();
			wheel_->onBegin = [this] { undo_.emplace(params(), "Update Color Wheel"); };
			wheel_->onEdit = [this](const HueSaturation& value) { static_cast<void>(params().write(kHueSaturation, std::nullopt, Value(value.toText()))); };
			wheel_->onEnd = [this] { undo_.reset(); };
			window_->setContentView(makeContentView(wheel_, {kWheelSize, kWheelSize}));
		}
		wheel_->setValue(current());
		return window_->present({kWheelSize, kWheelSize});
	}
	Error goToInstance(bool next)
	{
		const std::optional<Time> start = startOfNeighbor(*this, tracker_->siblings(), next);
		return start ? host().time().movePlayhead(*start) : Error::none();
	}

	EffectWindow* window_{nullptr};
	InstanceTracker* tracker_{nullptr};
	std::shared_ptr<HueSaturationWheel> wheel_;
	std::optional<ParamSet::Edit> undo_;
};

void registerEffects()
{
	registerEffect<FxSimpleColorCorrector>({.identifier = "com.belisoful.ofxgrip.examples.fxsimplecolorcorrector.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
