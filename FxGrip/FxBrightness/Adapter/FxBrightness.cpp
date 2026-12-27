// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxBrightness on the FxGrip adapter. The kernel declares the slider and draws the frame, as the
// `.metal` file does in the FxGrip version.
#include <ofxgrip/adapters/fxgrip/KernelEffect.hpp>
#include <ofxgrip/adapters/fxgrip/Plugin.hpp>

OFXGRIP_DECLARE_KERNEL(BrightnessKernel);

namespace {

using namespace ofxgrip;
using namespace ofxgrip::fxgrip;

EffectManifest manifest()
{
	EffectManifest m;
	m.identity.ofxId = "com.belisoful.ofxgrip.examples.fxbrightness.adapter";
	m.identity.uuid = "7D0C3C5B-0C5E-4E53-9F38-6A6C2B7F1A01";
	m.identity.name = "FxBrightness (Adapter)";
	m.identity.grouping = "OfxGrip Examples/FxGrip";
	m.identity.description = "Sets the brightness\nof your footage.";
	m.version = Version{1, 0, 0};
	m.capabilities.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	// The kernel multiplies linear light, as Final Cut Pro's version does.
	m.capabilities.colorManagement = true;
	return m;
}

class FxBrightness final : public KernelEffect {};

void registerPlugins()
{
	PluginRegistry::instance().registerFactory(std::make_unique<KernelEffectFactoryFor<FxBrightness>>(manifest(), std::vector<KernelRecord>{kernelRecordFor(OFXGRIP_KERNEL(BrightnessKernel))}));
}

}  // namespace

OFXGRIP_BUNDLE(registerPlugins)
