// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
/*! @brief The particles of Snow. Both ports share them. */
#pragma once

#include <ofxgrip/core/ParticleEmitter.hpp>

#include <cstdint>

namespace examples {

/*! The snow already falls at the first frame. */
inline ofxgrip::ParticleSetup snowfall(double flakesPerSecond, double size, double speed, int seed)
{
	ofxgrip::ParticleSetup setup;
	setup.startTime = -4;
	ofxgrip::ParticleConfiguration& snow = setup.configuration;
	snow.birthRate = static_cast<float>(flakesPerSecond);
	snow.lifeSpan = 4;
	snow.velocity = static_cast<float>(speed);
	snow.velocityVariation = snow.velocity * 0.2f;
	snow.emittingDirection = {0, -1, 0};
	snow.emitterExtent = {1.2f, 0, 0.4f};
	snow.size = static_cast<float>(size);
	snow.sizeVariation = snow.size * 0.5f;
	snow.seed = static_cast<std::uint32_t>(seed);
	return setup;
}

/*! Where the snow starts, above the picture and in front of it. */
inline ofxgrip::Float4x4 snowCloud() { return ofxgrip::Float4x4::translation({0, 0.7f, 0.5f}); }

}  // namespace examples
