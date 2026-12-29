// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Bounce: a square that falls and bounces in front of the layer.
//
// Shows `PhysicsBake`. A step of a simulation needs every step before it, and a host renders frames in
// any order. The effect keeps the steps it has simulated, and the feature saves them in the project.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/features/SimulationBake.hpp>
#include <ofxgrip/adapters/aegrip/features/Space.hpp>
#include <ofxgrip/adapters/aegrip/SystemServices.hpp>

#include "Falling.hpp"

#include <algorithm>
#include <memory>
#include <vector>

using namespace ofxgrip::aegrip;

namespace {

class Bounce final : public Effect {
	static constexpr ParameterId kSceneId = 100;

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Bounce (AEGrip)";
		descriptor.matchName = "BELI Bounce N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.variesOverTime = true;
		descriptor.rendersOnGpu = true;
		bakes_ = &descriptor.add<PhysicsBake>(std::make_shared<SystemPaths>("org.belisoful.aegrip.examples.bounce"));
		space_ = &descriptor.add<Space>(SpaceOptions{.firstId = kSceneId});
	}
	void declareParams(ParamDeclarations& params) override
	{
		// One simulation serves every frame, so its settings have one value for the whole layer.
		gravity_ = params.floatSlider(1, "Gravity").range(0, 100).slider(0, 10).defaultValue(2).notAnimated().notifies();
		bounce_ = params.floatSlider(2, "Bounce").range(0, 1).defaultValue(0.8).notAnimated().notifies();
		color_ = params.color(3, "Color").defaultValue(RGB{1, 0.5, 0});
		space_->declare(params);
	}
	Error preRender(PreRender& pre) const override { return space_->request(pre, kInput); }
	Error render(const RenderFrame& frame) const override
	{
		return space_->render(frame, kInput, [&](const SceneSnapshot&, std::vector<ParticleSprite>& out) {
			const RenderInfo& info = frame.info();
			const examples::Falling falling{static_cast<float>(frame.value(gravity_)), static_cast<float>(frame.value(bounce_)), static_cast<float>(info.frameRate.value())};
			const std::shared_ptr<SimulationBake> steps = bakes_->bake(frame.snapshot().instanceId());
			const float height = falling.heightAt(std::max<long>(0, static_cast<long>(info.frame())), steps->store());
			const RGB color = frame.value(color_);
			out.push_back({{0, height, 0.1f}, examples::Falling::kSize, 0, {static_cast<float>(color.r), static_cast<float>(color.g), static_cast<float>(color.b), 1}});
			return Error::none();
		});
	}

private:
	PhysicsBake* bakes_{nullptr};
	Space* space_{nullptr};
	FloatSliderParam gravity_;
	FloatSliderParam bounce_;
	ColorParam color_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Bounce, "com.belisoful.ofxgrip.examples.aegrip.bounce.adapter")
