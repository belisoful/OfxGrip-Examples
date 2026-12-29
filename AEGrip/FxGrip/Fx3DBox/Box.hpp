// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
/*!
	@file  Box.hpp
	@brief The box of Fx3DBox and its camera, as the kernel reads them. Both ports share this file.
*/
#pragma once

#include <ofxgrip/core/Scene.hpp>
#include <ofxgrip/core/Value.hpp>

#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace box {

/*! The box is 500 full-resolution pixels wide and high and 250 deep. Its front goes through the origin. */
inline constexpr double kSide = 500;

/*! The kernel's values, by key. The camera's world counts in heights of the layer. */
inline std::vector<std::pair<std::string_view, ofxgrip::Value>> boxValues(const ofxgrip::SceneSnapshot& scene, double width, double height)
{
	using namespace ofxgrip;
	const std::optional<CameraRays> rays = cameraRays(scene.camera, static_cast<float>(width / height));
	const auto four = [](Float3 v, double w) { return Value(RGBA{v.x, v.y, v.z, w}); };
	const CameraRays seen = rays.value_or(CameraRays{});
	const auto half = static_cast<float>(kSide / 2 / height);
	return {
		{"eye", four(seen.eye, scene.camera.nearPlane)},
		{"rayPerX", four(seen.perX, 0)},
		{"rayPerY", four(seen.perY, 0)},
		{"rayBase", four(seen.base, scene.camera.farPlane)},
		{"low", four({-half, -half, -half}, 0)},
		{"high", four({half, half, 0}, 0)},
	};
}

}  // namespace box
