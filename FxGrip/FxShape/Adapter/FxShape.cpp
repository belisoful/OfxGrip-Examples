// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxShape on the FxGrip adapter. The kernel declares where it draws, so the output grows to hold the
// shapes.
#include "ShapeOverlay.hpp"

#include <ofxgrip/adapters/fxgrip/KernelEffect.hpp>
#include <ofxgrip/adapters/fxgrip/Plugin.hpp>

OFXGRIP_DECLARE_KERNEL(ShapeKernel);

namespace {

using namespace ofxgrip;
using namespace ofxgrip::fxgrip;

EffectManifest manifest()
{
	EffectManifest m;
	m.identity.ofxId = "com.belisoful.ofxgrip.examples.fxshape.adapter";
	m.identity.uuid = "5B0B1E52-64C1-4C39-9B62-7C4C7F0A2D04";
	m.identity.name = "FxShape (Adapter)";
	m.identity.grouping = "OfxGrip Examples/FxGrip";
	m.identity.description = "Draws a rectangle and a circle that move in the viewer";
	m.version = Version{1, 0, 0};
	m.capabilities.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
	m.capabilities.colorManagement = true;
	m.properties["overlay"] = Value(true);
	return m;
}

class FxShape final : public KernelEffect {
public:
	std::unique_ptr<OverlayControl> createOverlay(OverlayParameters& parameters) override { return shapeOverlay(parameters); }
};

void registerPlugins()
{
	PluginRegistry::instance().registerFactory(std::make_unique<KernelEffectFactoryFor<FxShape>>(manifest(), std::vector<KernelRecord>{kernelRecordFor(OFXGRIP_KERNEL(ShapeKernel))}));
}

}  // namespace

OFXGRIP_BUNDLE(registerPlugins)
