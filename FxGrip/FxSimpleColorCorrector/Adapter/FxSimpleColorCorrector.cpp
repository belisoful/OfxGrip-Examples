// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxSimpleColorCorrector on the FxGrip adapter: multiplies the image by a color picked on a wheel in the
// plug-in's window.
#include "HueSaturation.hpp"

#include <ofxgrip/adapters/fxgrip/KernelEffect.hpp>
#include <ofxgrip/adapters/fxgrip/Plugin.hpp>
#include <ofxgrip/adapters/fxgrip/WindowExtension.hpp>

OFXGRIP_DECLARE_KERNEL(ColorKernel);

namespace {

using namespace ofxgrip;
using namespace ofxgrip::fxgrip;
using namespace color_corrector;

EffectManifest manifest()
{
	EffectManifest m;
	m.identity.ofxId = "com.belisoful.ofxgrip.examples.fxsimplecolorcorrector.adapter";
	m.identity.uuid = "5B0B1E52-64C1-4C39-9B62-7C4C7F0A2D0C";
	m.identity.name = "FxSimpleColorCorrector (Adapter)";
	m.identity.grouping = "OfxGrip Examples/FxGrip";
	m.identity.description = "FxSimpleColorCorrector::Description";
	m.version = Version{1, 0, 0};
	m.capabilities.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	m.properties["internationalize"] = Value(true);
	m.properties["trackInstances"] = Value(true);
	return m;
}

class FxSimpleColorCorrector final : public KernelEffect {
public:
	void loadExtensions(ExtensionSystem& system) override
	{
		KernelEffect::loadExtensions(system);
		window_ = static_cast<WindowExtension*>(system.load(std::make_unique<WindowExtension>()));
	}
	Error onCreate() override
	{
		setClickAction("clickShowWindow", [this](ParameterId, Time) { return showWindow(); });
		setClickAction("clickCloseWindow", [this](ParameterId, Time) { window_->close(); return Error::none(); });
		setClickAction("clickNextInstance", [this](ParameterId, Time) { return goToInstance(true); });
		setClickAction("clickPreviousInstance", [this](ParameterId, Time) { return goToInstance(false); });
		return KernelEffect::onCreate();
	}
	/*! An undo, a keyframe under the playhead, and a paste move the open wheel. */
	Error onInstanceChanged(const ChangeEvent& change) override
	{
		if (wheel_ != nullptr) {
			wheel_->setValue(HueSaturation::fromValue(param(kHueSaturation)->current()));
		}
		return KernelEffect::onInstanceChanged(change);
	}
	void onKernelValues(const KernelProgram& kernel, const RenderSnapshot& snapshot, KernelValueMap& values) override
	{
		setKernelValue(values, kernel.metadata, "color", Value(HueSaturation::fromText(snapshot.string(kHueSaturation)).color(snapshot.number(kValue, 1))));
	}

private:
	Error showWindow()
	{
		if (wheel_ == nullptr) {
			wheel_ = std::make_shared<HueSaturationWheel>();
			wheel_->onBegin = [this] { undo_.emplace(services(), "Update Color Wheel"); };
			wheel_->onEdit = [this](const HueSaturation& value) { static_cast<void>(param(kHueSaturation)->setCurrent(Value(value.toText()))); };
			wheel_->onEnd = [this] { undo_.reset(); };
			window_->setContentView(makeContentView(wheel_, {kWheelSize, kWheelSize}));
		}
		wheel_->setValue(HueSaturation::fromValue(param(kHueSaturation)->current()));
		return window_->present({kWheelSize, kWheelSize});
	}
	Error goToInstance(bool next)
	{
		const std::optional<Time> start = startOfNeighbor(nativeEffect(), instanceTracker()->siblings(), next);
		return start ? services().time().movePlayhead(*start) : Error::none();
	}

	WindowExtension* window_{nullptr};
	std::shared_ptr<HueSaturationWheel> wheel_;
	std::optional<EditScope> undo_;
};

void registerPlugins()
{
	PluginRegistry::instance().registerFactory(std::make_unique<KernelEffectFactoryFor<FxSimpleColorCorrector>>(manifest(), std::vector<KernelRecord>{kernelRecordFor(OFXGRIP_KERNEL(ColorKernel))}));
}

}  // namespace

OFXGRIP_BUNDLE(registerPlugins)
