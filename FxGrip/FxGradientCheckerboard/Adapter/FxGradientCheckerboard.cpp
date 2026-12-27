// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxGradientCheckerboard on the FxGrip adapter: a generator whose kernel samples a gradient.
#include "GradientWindow.hpp"

#include <ofxgrip/adapters/fxgrip/KernelEffect.hpp>
#include <ofxgrip/adapters/fxgrip/Plugin.hpp>
#include <ofxgrip/adapters/fxgrip/WindowExtension.hpp>

OFXGRIP_DECLARE_KERNEL(CheckerKernel);

namespace {

using namespace ofxgrip;
using namespace ofxgrip::fxgrip;
using namespace gradient_checkerboard;

EffectManifest manifest()
{
	EffectManifest m;
	m.identity.ofxId = "com.belisoful.ofxgrip.examples.fxgradientcheckerboard.adapter";
	m.identity.uuid = "5B0B1E52-64C1-4C39-9B62-7C4C7F0A2D05";
	m.identity.name = "FxGradientCheckerboard (Adapter)";
	m.identity.grouping = "OfxGrip Examples/FxGrip";
	m.identity.description = "Draws a checkerboard in two colors, or in a color and a gradient";
	m.identity.kind = EffectKind::Generator;
	// Resolve's Color page takes a generator only with this context.
	m.identity.extraContexts = {EffectKind::General};
	m.version = Version{1, 0, 0};
	m.capabilities.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	m.capabilities.colorManagement = true;
	return m;
}

class FxGradientCheckerboard final : public KernelEffect {
public:
	void loadExtensions(ExtensionSystem& system) override
	{
		KernelEffect::loadExtensions(system);
		window_ = static_cast<WindowExtension*>(system.load(std::make_unique<WindowExtension>()));
	}
	Error onCreate() override
	{
		gradient_.write = [this](const std::string& text) {
			// The window writes outside any action, so it holds an edit open. The edit is one undo step.
			const EditScope undo = edit("Edit Gradient");
			return param(kGradient)->setCurrent(Value(text));
		};
		setClickAction("editGradient", [this](ParameterId, Time) { return gradient_.show(*window_, param(kGradient)->current().toText()); });
		return KernelEffect::onCreate();
	}
	Error onInstanceChanged(const ChangeEvent& change) override
	{
		gradient_.update(param(kGradient)->current().toText());
		return KernelEffect::onInstanceChanged(change);
	}

private:
	WindowExtension* window_{nullptr};
	GradientWindow gradient_;
};

void registerPlugins()
{
	PluginRegistry::instance().registerFactory(std::make_unique<KernelEffectFactoryFor<FxGradientCheckerboard>>(manifest(), std::vector<KernelRecord>{kernelRecordFor(OFXGRIP_KERNEL(CheckerKernel))}));
}

}  // namespace

OFXGRIP_BUNDLE(registerPlugins)
