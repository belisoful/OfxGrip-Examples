// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
/*!
	@file  Box.hpp
	@brief The box of Fx3DBox and its camera, as the kernel reads them.

	Final Cut Pro places a layer in a 3D space of its own, and gives the plug-in the matrices. OpenFX has
	no such space. The effect gets OfxGrip's camera parameters in its place. Both ports share this file.
*/
#pragma once

#include <ofxgrip/core/KernelValues.hpp>
#include <ofxgrip/core/Scene.hpp>
#include <ofxgrip/ofx/features/SceneCapture.hpp>

#include <optional>

namespace box {

using namespace ofxgrip;

/*! The box is 500 project pixels wide and high and 250 deep. Its front goes through the origin. */
inline constexpr double kSide = 500;

/*! The camera's world counts in heights of the project. */
inline void setBoxValues(KernelValueMap& values, const KernelMetadata& metadata, const RenderSnapshot& snapshot)
{
	const RenderInfo& info = snapshot.info();
	const double height = info.projectSize.y > 0 ? info.projectSize.y : 1;
	const SceneSnapshot scene = sceneFrom(snapshot).value_or(SceneSnapshot{});
	const std::optional<CameraRays> rays = cameraRays(scene.camera, static_cast<float>(info.projectSize.x / height));
	if (!rays) {
		return;
	}
	const auto set = [&](const char* key, Float3 v, double w) { setKernelValue(values, metadata, key, Value(RGBA{v.x, v.y, v.z, w})); };
	set("eye", rays->eye, scene.camera.nearPlane);
	set("rayPerX", rays->perX, 0);
	set("rayPerY", rays->perY, 0);
	set("rayBase", rays->base, scene.camera.farPlane);
	const auto half = static_cast<float>(kSide / 2 / height);
	set("low", {-half, -half, -half}, 0);
	set("high", {half, half, 0}, 0);
}

}  // namespace box
