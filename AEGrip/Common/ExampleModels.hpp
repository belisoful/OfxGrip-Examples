// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Small functions in the place of a model, so that the examples need no weights. A product sets
// `InferKitBackend` or a backend of its own, and its effects stay as they are.
//
// A model reads and writes premultiplied 32-bit float RGBA, y up.
#pragma once

#include "Pixels.hpp"

#include <ofxgrip/core/Image.hpp>
#include <ofxgrip/core/Inference.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace models {

inline std::shared_ptr<ofxgrip::ImageBuffer> makeImage(int width, int height)
{
	ofxgrip::ImageDesc desc;
	desc.bounds = {0, 0, width, height};
	desc.regionOfDefinition = desc.bounds;
	desc.depth = ofxgrip::BitDepth::Float;
	desc.components = ofxgrip::Components::RGBA;
	return std::make_shared<ofxgrip::ImageBuffer>(desc);
}

/*! A backend that is one function. */
class FunctionBackend final : public ofxgrip::InferenceBackend {
public:
	using Function = ofxgrip::Error (*)(const ofxgrip::InferenceRequest& request, ofxgrip::InferenceResult& result);
	FunctionBackend(std::string name, Function function) : name_(std::move(name)), function_(function) {}
	bool isReady() const noexcept override { return true; }
	std::string identifier() const override { return name_; }
	ofxgrip::Error run(const ofxgrip::InferenceRequest& request, ofxgrip::InferenceResult& result) override { return function_(request, result); }

private:
	std::string name_;
	Function function_;
};

inline double inputNumber(const ofxgrip::InferenceRequest& request, const char* key, double fallback)
{
	const auto found = request.inputs.find(key);
	return found != request.inputs.end() ? found->second.value.toDouble(fallback) : fallback;
}

// ---- Soft Focus ------------------------------------------------------------------------------------

/*! Averages each pixel of `image` with the ones around it, along the rows and then the columns. The
    parameter `radius` counts pixels. */
inline ofxgrip::Error soften(const ofxgrip::InferenceRequest& request, ofxgrip::InferenceResult& result)
{
	using namespace ofxgrip;
	const auto image = request.inputs.find("image");
	if (image == request.inputs.end() || !image->second.isImage()) {
		return Error::make(ErrorCode::NotFound, "Soft Focus needs an image");
	}
	const auto asked = request.parameters.find("radius");
	const int radius = std::max(static_cast<int>(std::lround(asked != request.parameters.end() ? asked->second.toDouble(0) : 0)), 0);
	ImageView from = image->second.image->view();
	const RectI bounds = from.desc.bounds;
	std::shared_ptr<ImageBuffer> kept;
	for (const bool rows : {true, false}) {
		ImageDesc desc = from.desc;
		desc.depth = BitDepth::Float;
		auto out = std::make_shared<ImageBuffer>(desc);
		for (int y = bounds.y1; y < bounds.y2; ++y) {
			for (int x = bounds.x1; x < bounds.x2; ++x) {
				examples::Pixel sum{};
				for (int d = -radius; d <= radius; ++d) {
					const int sx = rows ? std::clamp(x + d, bounds.x1, bounds.x2 - 1) : x;
					const int sy = rows ? y : std::clamp(y + d, bounds.y1, bounds.y2 - 1);
					const examples::Pixel in = examples::read(from, sx, sy);
					for (std::size_t c = 0; c < sum.size(); ++c) {
						sum[c] += in[c] / static_cast<float>(2 * radius + 1);
					}
				}
				examples::write(out->view(), x, y, sum);
			}
		}
		kept = out;
		from = kept->view();
	}
	result.outputs["image"] = InferenceItem(InferenceImage(std::move(kept)));
	return Error::none();
}

// ---- Clouds ----------------------------------------------------------------------------------------

/*! A value from 0 to 1 that depends on a lattice point and a seed alone. */
inline double lattice(int x, int y, std::uint32_t seed)
{
	std::uint32_t h = seed * 374761393u + static_cast<std::uint32_t>(x) * 668265263u + static_cast<std::uint32_t>(y) * 2246822519u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return static_cast<double>(h ^ (h >> 16)) / 4294967295.0;
}

inline double smoothNoise(double x, double y, std::uint32_t seed)
{
	const int ix = static_cast<int>(std::floor(x));
	const int iy = static_cast<int>(std::floor(y));
	const auto ease = [](double t) { return t * t * (3 - 2 * t); };
	const double tx = ease(x - ix);
	const double ty = ease(y - iy);
	const double low = std::lerp(lattice(ix, iy, seed), lattice(ix + 1, iy, seed), tx);
	const double high = std::lerp(lattice(ix, iy + 1, seed), lattice(ix + 1, iy + 1, seed), tx);
	return std::lerp(low, high, ty);
}

/*! Makes gray clouds from the inputs `seed` and `detail`. */
inline ofxgrip::Error makeClouds(const ofxgrip::InferenceRequest& request, ofxgrip::InferenceResult& result)
{
	constexpr int kWidth = 256;
	constexpr int kHeight = 144;
	const auto seed = static_cast<std::uint32_t>(inputNumber(request, "seed", 0));
	const double detail = inputNumber(request, "detail", 6);
	auto out = makeImage(kWidth, kHeight);
	for (int y = 0; y < kHeight; ++y) {
		for (int x = 0; x < kWidth; ++x) {
			double value = 0;
			double weight = 0.5;
			double scale = detail / kHeight;
			for (std::uint32_t octave = 0; octave < 4; ++octave) {
				value += smoothNoise(x * scale, y * scale, seed + octave) * weight;
				weight /= 2;
				scale *= 2;
			}
			const float gray = static_cast<float>(value);
			examples::write(out->view(), x, y, {gray, gray, gray, 1});
		}
	}
	result.outputs["image"] = ofxgrip::InferenceItem(ofxgrip::InferenceImage(std::move(out)));
	return ofxgrip::Error::none();
}

// ---- Light Leak ------------------------------------------------------------------------------------

/*! The clip file: `kLeakFrames` images of 32-bit float RGBA, one after the other. */
inline constexpr int kLeakWidth = 64;
inline constexpr int kLeakHeight = 36;
inline constexpr int kLeakFrames = 48;
inline constexpr std::streamsize kLeakFrameBytes = static_cast<std::streamsize>(sizeof(float)) * 4 * kLeakWidth * kLeakHeight;

/*! Writes a warm glow that crosses the frame to the file the input `path` names. */
inline ofxgrip::Error makeLeak(const ofxgrip::InferenceRequest& request, ofxgrip::InferenceResult& result)
{
	using namespace ofxgrip;
	const auto path = request.inputs.find("path");
	if (path == request.inputs.end() || !path->second.value.is<std::string>()) {
		return Error::make(ErrorCode::NotFound, "Light Leak needs a path");
	}
	const std::string name = path->second.value.as<std::string>();
	std::ofstream file(std::filesystem::path(name), std::ios::binary | std::ios::trunc);
	for (int frame = 0; frame < kLeakFrames; ++frame) {
		const double center = static_cast<double>(frame) / (kLeakFrames - 1);
		std::vector<float> pixels;
		pixels.reserve(std::size_t{4} * kLeakWidth * kLeakHeight);
		for (int y = 0; y < kLeakHeight; ++y) {
			for (int x = 0; x < kLeakWidth; ++x) {
				const double d = (x + 0.5) / kLeakWidth - center;
				const float glow = static_cast<float>(std::exp(-d * d * 24));
				pixels.insert(pixels.end(), {glow, glow * 0.45f, glow * 0.1f, 1});
			}
		}
		file.write(reinterpret_cast<const char*>(pixels.data()), kLeakFrameBytes);
	}
	file.close();
	if (!file) {
		return Error::make(ErrorCode::Render, "The clip could not be written").with("path", name);
	}
	result.outputs["video"] = InferenceItem(Value(name));
	return Error::none();
}

/*! Reads the frame of a clip for a frame number. The clip repeats. */
inline ofxgrip::Error readLeak(const std::filesystem::path& path, long long number, std::shared_ptr<ofxgrip::ImageBuffer>& out)
{
	const long long index = ((number % kLeakFrames) + kLeakFrames) % kLeakFrames;
	std::vector<float> pixels(std::size_t{4} * kLeakWidth * kLeakHeight);
	std::ifstream file(path, std::ios::binary);
	file.seekg(index * kLeakFrameBytes);
	if (!file.read(reinterpret_cast<char*>(pixels.data()), kLeakFrameBytes)) {
		return ofxgrip::Error::make(ofxgrip::ErrorCode::Render, "The clip has no such frame").with("path", path.string());
	}
	out = makeImage(kLeakWidth, kLeakHeight);
	std::size_t at = 0;
	for (int y = 0; y < kLeakHeight; ++y) {
		for (int x = 0; x < kLeakWidth; ++x, at += 4) {
			examples::write(out->view(), x, y, {pixels[at], pixels[at + 1], pixels[at + 2], pixels[at + 3]});
		}
	}
	return ofxgrip::Error::none();
}

/*! The light over a place of the frame, given as parts of its width and height. */
inline examples::Pixel leakAt(const ofxgrip::ImageView& leak, double u, double v)
{
	return examples::read(leak, std::clamp(static_cast<int>(u * kLeakWidth), 0, kLeakWidth - 1), std::clamp(static_cast<int>(v * kLeakHeight), 0, kLeakHeight - 1));
}

}  // namespace models
