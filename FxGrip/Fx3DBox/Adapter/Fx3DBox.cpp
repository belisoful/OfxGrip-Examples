// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Fx3DBox on the FxGrip adapter: a generator that draws a box in 3D.
#include "Box.hpp"

#include <ofxgrip/adapters/fxgrip/KernelEffect.hpp>
#include <ofxgrip/adapters/fxgrip/Plugin.hpp>
#include <ofxgrip/adapters/fxgrip/SceneExtension.hpp>

OFXGRIP_DECLARE_KERNEL(BoxKernel);

namespace {

using namespace ofxgrip;
using namespace ofxgrip::fxgrip;

EffectManifest manifest()
{
	EffectManifest m;
	m.identity.ofxId = "com.belisoful.ofxgrip.examples.fx3dbox.adapter";
	m.identity.uuid = "5B0B1E52-64C1-4C39-9B62-7C4C7F0A2D0D";
	m.identity.name = "Fx3DBox (Adapter)";
	m.identity.grouping = "OfxGrip Examples/FxGrip";
	m.identity.description = "Draws a box in 3D";
	m.identity.kind = EffectKind::Generator;
	// Resolve's Color page takes a generator only with this context.
	m.identity.extraContexts = {EffectKind::General};
	m.version = Version{1, 0, 0};
	m.capabilities.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	addSceneParameters(m, 1, 0);
	return m;
}

class Fx3DBox final : public KernelEffect {
public:
	void onKernelValues(const KernelProgram& kernel, const RenderSnapshot& snapshot, KernelValueMap& values) override { box::setBoxValues(values, kernel.metadata, snapshot); }
};

void registerPlugins()
{
	PluginRegistry::instance().registerFactory(std::make_unique<KernelEffectFactoryFor<Fx3DBox>>(manifest(), std::vector<KernelRecord>{kernelRecordFor(OFXGRIP_KERNEL(BoxKernel))}));
}

}  // namespace

OFXGRIP_BUNDLE(registerPlugins)
