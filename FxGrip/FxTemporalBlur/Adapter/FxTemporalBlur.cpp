// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxTemporalBlur on the FxGrip adapter. The kernel declares the slider and the frames it reads.
#include <ofxgrip/adapters/fxgrip/KernelEffect.hpp>
#include <ofxgrip/adapters/fxgrip/Plugin.hpp>

OFXGRIP_DECLARE_KERNEL(TemporalKernel);

namespace {

using namespace ofxgrip;
using namespace ofxgrip::fxgrip;

EffectManifest manifest()
{
	EffectManifest m;
	m.identity.ofxId = "com.belisoful.ofxgrip.examples.fxtemporalblur.adapter";
	m.identity.uuid = "0E2B6F0D-1B7B-4B0B-8F0F-52C7E1D5A902";
	m.identity.name = "FxTemporalBlur (Adapter)";
	m.identity.grouping = "OfxGrip Examples/FxGrip";
	m.identity.description = "Blends three frames";
	m.version = Version{1, 0, 0};
	m.capabilities.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	m.capabilities.colorManagement = true;
	return m;
}

class FxTemporalBlur final : public KernelEffect {};

void registerPlugins()
{
	PluginRegistry::instance().registerFactory(std::make_unique<KernelEffectFactoryFor<FxTemporalBlur>>(manifest(), std::vector<KernelRecord>{kernelRecordFor(OFXGRIP_KERNEL(TemporalKernel))}));
}

}  // namespace

OFXGRIP_BUNDLE(registerPlugins)
