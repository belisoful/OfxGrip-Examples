// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Snow: particles that fall in front of the layer, in three dimensions.
//
// Shows the `Space` feature. It adds a camera and lights, draws the layer as a plane at the origin, and
// draws the particles on the CPU or the GPU. In After Effects the composition's own camera and lights take
// their place. The snow is the same for a frame in any render order, because it follows from the setup and
// the time alone.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/features/Space.hpp>

#include "Snowfall.hpp"

#include <vector>

using namespace ofxgrip::aegrip;

namespace {

class Snow final : public Effect {
	static constexpr ParameterId kSceneId = 100;

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Snow (AEGrip)";
		descriptor.matchName = "BELI Snow N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.rendersOnGpu = true;
		descriptor.variesOverTime = true;
		space_ = &descriptor.add<Space>(SpaceOptions{.firstId = kSceneId});
	}
	void declareParams(ParamDeclarations& params) override
	{
		flakes_ = params.floatSlider(1, "Flakes per Second").range(0, 2000).slider(0, 400).defaultValue(60);
		size_ = params.floatSlider(2, "Size").range(0, 1).slider(0, 0.1).precision(3).defaultValue(0.02);
		speed_ = params.floatSlider(3, "Speed").range(0, 10).slider(0, 2).defaultValue(0.4);
		seed_ = params.integerSlider(4, "Seed").range(0, 30000).slider(0, 100);
		space_->declare(params);
	}
	Error preRender(PreRender& pre) const override { return space_->request(pre, kInput); }
	Error render(const RenderFrame& frame) const override
	{
		return space_->render(frame, kInput, [&](const SceneSnapshot&, std::vector<ParticleSprite>& out) {
			const ParticleSetup snow = examples::snowfall(frame.value(flakes_), frame.value(size_), frame.value(speed_), frame.value(seed_));
			space_->stage(frame)->emitter().appendSpritesAt(snow, frame.info().time.seconds(), examples::snowCloud(), out);
			return Error::none();
		});
	}

private:
	Space* space_{nullptr};
	FloatSliderParam flakes_;
	FloatSliderParam size_;
	FloatSliderParam speed_;
	IntegerSliderParam seed_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Snow, "com.belisoful.ofxgrip.examples.aegrip.snow.adapter")
