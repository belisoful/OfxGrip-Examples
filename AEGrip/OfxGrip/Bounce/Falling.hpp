// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
/*! @brief The simulation of Bounce. Both ports share it. */
#pragma once

#include <ofxgrip/core/SimulationStore.hpp>

#include <bit>
#include <cstdint>
#include <optional>
#include <string>

namespace examples {

/*! What the steps follow from. */
struct Falling {
	static constexpr float kFloor = -0.4f;
	static constexpr float kSize = 0.2f;

	float gravity{2};
	float bounce{0.8f};
	float framesPerSecond{24};

	/*! The square's height at a frame. The store keeps every step on the way. */
	float heightAt(long step, ofxgrip::SimulationStore& store) const
	{
		using namespace ofxgrip;
		// The speed travels in a transform beside the place.
		constexpr const char* kPlace = "place";
		constexpr const char* kSpeed = "speed";
		// The exact values name the simulation, so a step of an earlier one never shows.
		std::string simulation;
		for (const float value : {gravity, bounce, framesPerSecond}) {
			simulation += std::to_string(std::bit_cast<std::uint32_t>(value)) + " ";
		}
		store.invalidateIfSignatureChanged(simulation);

		long known = step;
		std::optional<BodyTransforms> found = store.transformsAt(known, simulation);
		while (!found && known > 0) {
			found = store.transformsAt(--known, simulation);
		}
		float height = 0.5f;
		float speed = 0;
		if (found && found->contains(kPlace) && found->contains(kSpeed)) {
			height = found->at(kPlace).translationPart().y;
			speed = found->at(kSpeed).translationPart().y;
		}
		for (long at = known + 1; at <= step; ++at) {
			speed -= gravity / framesPerSecond;
			height += speed / framesPerSecond;
			if (height - kSize / 2 < kFloor && speed < 0) {
				height = kFloor + kSize / 2;
				speed *= -bounce;
			}
			store.setTransforms(at, {{kPlace, Float4x4::translation({0, height, 0})}, {kSpeed, Float4x4::translation({0, speed, 0})}}, simulation);
		}
		return height;
	}
};

}  // namespace examples
