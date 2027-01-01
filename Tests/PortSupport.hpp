// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Opens a port's bundle in OfxGrip's mini host, and compares two ports of one example.
#pragma once

#include <ofxgrip/gpu/OpenCLBackend.hpp>
#include <ofxgrip/minihost/BundleLoader.hpp>
#include <ofxgrip/minihost/CudaDevice.hpp>
#include <ofxgrip/minihost/MiniHost.hpp>

#include "ofxImageEffect.h"
#include "ofxParam.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace ports {

using namespace ofxgrip;
using namespace ofxgrip::minihost;

using Color = std::array<float, 4>;

inline std::shared_ptr<ImageBuffer> paint(int width, int height, BitDepth depth, const std::function<Color(int, int)>& color, Point2D scale = {1, 1})
{
	ImageDesc desc;
	desc.bounds = {0, 0, width, height};
	desc.regionOfDefinition = desc.bounds;
	desc.depth = depth;
	desc.renderScale = scale;
	desc.premultiplication = Premultiplication::Premultiplied;
	auto image = std::make_shared<ImageBuffer>(desc);
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			const Color c = color(x, y);
			for (std::size_t i = 0; i < 4; ++i) {
				writeComponent(image->view().pixel(x, y), depth, i, c[i]);
			}
		}
	}
	return image;
}

/*! An input for a request, in its depth and at its resolution. */
inline std::shared_ptr<ImageBuffer> paint(int width, int height, const RenderRequest& request, const std::function<Color(int, int)>& color)
{
	return paint(width, height, request.depth, color, request.renderScale);
}

/*! A picture whose pixels all differ, with some transparent. */
inline Color testColor(int x, int y, int width, int height)
{
	const float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(width);
	const float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(height);
	const float alpha = x < width / 4 ? 0.25f + v * 0.5f : 1.0f;
	return {u * alpha, v * alpha, (1 - u) * (1 - v) * alpha, alpha};
}

inline float value(const ImageBuffer& image, int x, int y, std::size_t channel)
{
	return readComponent(image.view().pixel(x, y), image.desc().depth, channel);
}

/*! One effect of a bundle, open in a host. */
class Port {
public:
	Port(const char* bundle, const char* context, const Project& project, HostOptions options = HostOptions::spec(), int plugin = 0)
	{
		options.metalRenderSupported = true;
		options.openCLRenderSupported = true;
		options.cudaRenderSupported = true;
		const Error e = bundle_.open(bundle);
		EXPECT_TRUE(e.ok()) << e.describe();
		host_ = std::make_unique<MiniHost>(options);
		bundle_.setHost(host_->ofxHost());
		EXPECT_EQ(host_->load(bundle_.plugin(plugin), bundle), kOfxStatOK);
		EXPECT_EQ(host_->describe(), kOfxStatOK);
		EXPECT_EQ(host_->contextProblems(), std::vector<std::string>{});
		context_ = context;
		instance_ = host_->createInstance(context, project);
		EXPECT_NE(instance_, nullptr);
	}
	~Port()
	{
		instance_.reset();
		host_->unload();
	}
	Port(const Port&) = delete;
	Port& operator=(const Port&) = delete;
	Instance* operator->() const { return instance_.get(); }
	MiniHost& host() const { return *host_; }
	/*! The controls the user sees, one line each: the name, the type, and what the host was told of
	    the range and the default. */
	std::vector<std::string> controls() const
	{
		std::vector<std::string> lines;
		for (const auto& param : host_->contextParams(context_)->params()) {
			if (param->props().getInt(kOfxParamPropSecret, 0) != 0) {
				continue;
			}
			std::string line = param->name() + " " + param->type() + " \"" + param->props().getString(kOfxPropLabel) + "\" in \"" + param->props().getString(kOfxParamPropParent) + "\"";
			for (const char* name : {kOfxParamPropDefault, kOfxParamPropMin, kOfxParamPropMax, kOfxParamPropDisplayMin, kOfxParamPropDisplayMax, kOfxParamPropIncrement}) {
				line += " |";
				if (param->isString()) {
					line += " " + param->props().getString(name);
					continue;
				}
				for (const double number : param->props().getDoubles(name)) {
					line += " " + std::to_string(number);
				}
			}
			for (const std::string& option : param->props().getStrings(kOfxParamPropChoiceOption)) {
				line += " [" + option + "]";
			}
			lines.push_back(line);
		}
		return lines;
	}

private:
	Bundle bundle_;
	std::unique_ptr<MiniHost> host_;
	std::string context_;
	std::unique_ptr<Instance> instance_;
};

/*! The largest difference between two renders over the pixels of both. */
inline float difference(const RenderResult& a, const RenderResult& b)
{
	if (!a.ok() || !b.ok() || a.image.desc().bounds != b.image.desc().bounds) {
		return INFINITY;
	}
	float most = 0;
	const RectI bounds = a.image.desc().bounds;
	for (int y = bounds.y1; y < bounds.y2; ++y) {
		for (int x = bounds.x1; x < bounds.x2; ++x) {
			for (std::size_t c = 0; c < 4; ++c) {
				most = std::max(most, std::abs(value(a.image, x, y, c) - value(b.image, x, y, c)));
			}
		}
	}
	return most;
}

/*! Calls `check` for each API both ports render on, for each depth, whole and in tiles, at full and at half resolution. */
inline void onEveryPath(const std::vector<BitDepth>& depths, const std::function<void(const RenderRequest&)>& check)
{
	for (const GpuApi api : {GpuApi::None, GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
		for (const BitDepth depth : depths) {
			for (const int tile : {0, 16}) {
				for (const double scale : {1.0, 0.5}) {
					RenderRequest request;
					request.gpu = api;
					request.depth = depth;
					request.tileSize = tile;
					request.threads = tile == 0 ? 1 : 4;
					request.renderScale = {scale, scale};
					SCOPED_TRACE(std::string(toString(api)) + " " + std::string(toString(depth)) + " tile " + std::to_string(tile) + " scale " + std::to_string(scale));
					check(request);
				}
			}
		}
	}
}

/*! Counts the frames a test rendered on each API, and prints them. A request for an API the port or
    the machine lacks renders on the CPU. */
class ApiCount {
public:
	~ApiCount()
	{
		std::cout << "frames:";
		for (const auto& [api, frames] : frames_) {
			std::cout << " " << toString(api) << " " << frames;
		}
		std::cout << "\n";
	}
	void add(const RenderResult& result) { ++frames_[result.gpu]; }
	int on(GpuApi api) const { const auto it = frames_.find(api); return it == frames_.end() ? 0 : it->second; }

private:
	std::map<GpuApi, int> frames_;
};

/*! Expects a frame a test asked of CUDA to come from it, on a machine whose driver takes the
    kernels' PTX. Without this check a kernel with a missing or refused PTX would pass on the CPU.
    An effect without a kernel renders on the CPU there too. */
inline void expectCuda(const RenderRequest& request, const RenderResult& result, bool rendersOnGpu = true)
{
	static const bool card = cuda::CudaDriver::system() != nullptr && cuda::CudaDriver::system()->version() >= 12080 && CudaDevice::systemDefault() != nullptr;
	if (card && request.gpu == GpuApi::Cuda && !result.wasIdentity) {
		EXPECT_EQ(result.gpu, rendersOnGpu ? GpuApi::Cuda : GpuApi::None);
	}
}

/*! The font family a menu shows. The effects ask for Menlo, and start with another font where the system
    lacks it. */
inline std::string shownFont(Instance& instance, const char* menu)
{
	auto* param = instance.param(menu);
	return param->props().getStrings(kOfxParamPropChoiceOption).at(static_cast<std::size_t>(param->numericValueAt(0).at(0)));
}

/*! Picks a font family as the user does. */
inline void pickFont(Instance& instance, const char* menu, const std::string& family)
{
	const std::vector<std::string> families = instance.param(menu)->props().getStrings(kOfxParamPropChoiceOption);
	const auto found = std::find(families.begin(), families.end(), family);
	ASSERT_NE(found, families.end()) << family;
	instance.setParam(menu, {static_cast<double>(found - families.begin())});
	EXPECT_EQ(instance.instanceChanged(menu), kOfxStatOK);
}

#if defined(__APPLE__)
/*! Whether this Mac has an OpenCL device. A virtual one, such as GitHub's, has none. */
inline bool hasOpenCL()
{
	static const bool device = opencl::OpenCLContext::systemDefault() != nullptr;
	return device;
}
#endif

/*! Renders one request on both ports, and expects the same pixels from the same API. */
inline RenderResult sameOnBoth(const Port& adapter, const Port& native, const RenderRequest& request, ApiCount& count)
{
	const RenderResult a = adapter->render(request);
	RenderResult n = native->render(request);
	EXPECT_TRUE(a.ok());
	EXPECT_TRUE(n.ok());
	EXPECT_EQ(a.gpu, n.gpu);
	EXPECT_EQ(difference(a, n), 0);
	expectCuda(request, n);
	count.add(n);
	return n;
}

}  // namespace ports
