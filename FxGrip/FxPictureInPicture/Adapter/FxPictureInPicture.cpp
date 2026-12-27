// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxPictureInPicture on the FxGrip adapter. The kernel declares the image, its place, and its scale.
#include <ofxgrip/adapters/fxgrip/KernelEffect.hpp>
#include <ofxgrip/adapters/fxgrip/Plugin.hpp>

OFXGRIP_DECLARE_KERNEL(OverlayKernel);

namespace {

using namespace ofxgrip;
using namespace ofxgrip::fxgrip;

EffectManifest manifest()
{
	EffectManifest m;
	m.identity.ofxId = "com.belisoful.ofxgrip.examples.fxpictureinpicture.adapter";
	m.identity.uuid = "5B0B1E52-64C1-4C39-9B62-7C4C7F0A2D03";
	m.identity.name = "FxPictureInPicture (Adapter)";
	m.identity.grouping = "OfxGrip Examples/FxGrip";
	m.identity.description = "Places a second image over the clip";
	m.version = Version{1, 0, 0};
	m.capabilities.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	m.capabilities.colorManagement = true;
	return m;
}

class FxPictureInPicture final : public KernelEffect {};

void registerPlugins()
{
	PluginRegistry::instance().registerFactory(std::make_unique<KernelEffectFactoryFor<FxPictureInPicture>>(manifest(), std::vector<KernelRecord>{kernelRecordFor(OFXGRIP_KERNEL(OverlayKernel))}));
}

}  // namespace

OFXGRIP_BUNDLE(registerPlugins)
