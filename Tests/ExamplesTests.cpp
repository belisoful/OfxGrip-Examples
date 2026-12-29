// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Loads each example's bundle in OfxGrip's mini host and checks what it renders.
#include <ofxgrip/minihost/BundleLoader.hpp>
#include <ofxgrip/minihost/MiniHost.hpp>
#include <ofxgrip/ofx/api/NukeExtensions.hpp>

#include "ofxImageEffect.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <memory>
#include <numbers>
#include <string>
#include <thread>

using namespace ofxgrip;
using namespace ofxgrip::minihost;

namespace {

using Color = std::array<float, 4>;
constexpr int kWidth = 64;
constexpr int kHeight = 32;

std::shared_ptr<ImageBuffer> paint(const std::function<Color(int, int)>& color, Components components = Components::RGBA)
{
	ImageDesc desc;
	desc.bounds = {0, 0, kWidth, kHeight};
	desc.regionOfDefinition = desc.bounds;
	desc.depth = BitDepth::Float;
	desc.components = components;
	desc.premultiplication = Premultiplication::Premultiplied;
	auto image = std::make_shared<ImageBuffer>(desc);
	for (int y = 0; y < kHeight; ++y) {
		for (int x = 0; x < kWidth; ++x) {
			const Color c = color(x, y);
			for (std::size_t i = 0; i < componentCount(components); ++i) {
				writeComponent(image->view().pixel(x, y), BitDepth::Float, i, c[i]);
			}
		}
	}
	return image;
}

std::shared_ptr<ImageBuffer> flat(Color color, Components components = Components::RGBA)
{
	return paint([color](int, int) { return color; }, components);
}

float value(const ImageBuffer& image, int x, int y, std::size_t channel)
{
	return readComponent(image.view().pixel(x, y), image.desc().depth, channel);
}

void expectColor(const RenderResult& result, int x, int y, Color expected, float tolerance = 1e-5f)
{
	ASSERT_TRUE(result.ok());
	for (std::size_t c = 0; c < 4; ++c) {
		EXPECT_NEAR(value(result.image, x, y, c), expected[c], tolerance) << "at " << x << "," << y << " channel " << c;
	}
}

/*! One effect of a bundle, open in a host. */
class Example {
public:
	Example(const char* bundle, const char* context, int plugin = 0, HostOptions options = HostOptions::spec(), double firstFrame = 0)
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
		Project project;
		project.width = kWidth;
		project.height = kHeight;
		project.firstFrame = firstFrame;
		project.lastFrame = firstFrame + 48;
		instance_ = host_->createInstance(context, project);
		EXPECT_NE(instance_, nullptr);
	}
	~Example()
	{
		instance_.reset();
		host_->unload();
	}
	Instance* operator->() const { return instance_.get(); }
	/*! Checks the CPU's frame, and the frame of each GPU the effect renders on. */
	void onEveryApi(const std::function<void(const RenderResult&)>& check, RenderRequest request = {}) const
	{
		for (const GpuApi api : {GpuApi::None, GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
			request.gpu = api;
			const RenderResult result = instance_->render(request);
			ASSERT_TRUE(result.ok()) << toString(api);
			if (result.gpu == api) {
				SCOPED_TRACE(std::string(toString(api)));
				check(result);
			}
		}
	}

private:
	Bundle bundle_;
	std::unique_ptr<MiniHost> host_;
	std::unique_ptr<Instance> instance_;
};

void setFolder(const char* name, const std::string& path)
{
#if defined(_WIN32)
	_putenv_s(name, path.c_str());
#else
	setenv(name, path.c_str(), 1);
#endif
}

RenderRequest at(Time time)
{
	RenderRequest request;
	request.time = time;
	return request;
}

}  // namespace

TEST(Exposure, AStopDoublesTheLight)
{
	const Example effect(BUNDLE_EXPOSURE, kOfxImageEffectContextFilter);
	effect->setInput("Source", flat({0.1f, 0.2f, 0.3f, 0.5f}));
	EXPECT_TRUE(effect->render({}).wasIdentity);
	effect->setParam("stops", {1});
	expectColor(effect->render({}), 5, 5, {0.2f, 0.4f, 0.6f, 0.5f});
	effect->setParam("mix", {0.5});
	expectColor(effect->render({}), 5, 5, {0.15f, 0.3f, 0.45f, 0.5f});
}

TEST(Ramp, BlendsFromTheBottomToTheTop)
{
	const Example effect(BUNDLE_RAMP, kOfxImageEffectContextGenerator);
	effect->setParam("top", {1, 0.5, 0, 1});
	const RenderResult result = effect->render({});
	const float t = 0.5f / kHeight;
	expectColor(result, 5, 0, {t, t / 2, 0, 1});
	expectColor(result, 60, kHeight - 1, {1 - t, (1 - t) / 2, 0, 1});
}

TEST(Wipe, TheEdgeCrossesTheFrame)
{
	const Example effect(BUNDLE_WIPE, kOfxImageEffectContextTransition);
	effect->setInput("SourceFrom", flat({1, 0, 0, 1}));
	effect->setInput("SourceTo", flat({0, 0, 1, 1}));
	effect->setParam("Transition", {0.5});
	expectColor(effect->render({}), 2, 5, {0, 0, 1, 1});
	expectColor(effect->render({}), 61, 5, {1, 0, 0, 1});
	effect->setParam("angle", {180});
	expectColor(effect->render({}), 2, 5, {1, 0, 0, 1});
	expectColor(effect->render({}), 61, 5, {0, 0, 1, 1});
	effect->setParam("angle", {90});
	expectColor(effect->render({}), 5, 1, {0, 0, 1, 1});
	expectColor(effect->render({}), 5, 30, {1, 0, 0, 1});
}

TEST(Speed, BlendsTheFramesAroundTheSourceTime)
{
	for (const bool retimer : {true, false}) {
		const Example effect(BUNDLE_SPEED, retimer ? kOfxImageEffectContextRetimer : kOfxImageEffectContextFilter);
		for (int frame = 0; frame <= 10; ++frame) {
			effect->setInputAt("Source", frame, flat({static_cast<float>(frame), 0, 0, 1}));
		}
		effect->setInput("Source", flat({100, 0, 0, 1}));
		if (retimer) {
			effect->setParam("SourceTime", {2.5});
		} else {
			effect->setParam("speed", {0.5});
		}
		expectColor(effect->render(at(5)), 5, 5, {2.5f, 0, 0, 1});
	}
}

TEST(Move, MovesTheImage)
{
	const Example effect(BUNDLE_MOVE, kOfxImageEffectContextFilter);
	effect->setInput("Source", paint([](int x, int y) { return Color{static_cast<float>(x) / 64, static_cast<float>(y) / 64, 0, 1}; }));
	effect->setParam("translate", {4, -2});
	effect.onEveryApi([](const RenderResult& r) { expectColor(r, 20, 10, {16 / 64.0f, 12 / 64.0f, 0, 1}, 1e-3f); });
}

TEST(Vignette, DarkensTheCornersOnly)
{
	const Example effect(BUNDLE_VIGNETTE, kOfxImageEffectContextFilter);
	effect->setInput("Source", flat({0.8f, 0.4f, 0.2f, 1}));
	effect->setParam("amount", {1});
	effect->setParam("softness", {0.4});
	RenderRequest tiled;
	tiled.tileSize = 16;
	effect.onEveryApi(
		[](const RenderResult& r) {
			expectColor(r, 32, 16, {0.8f, 0.4f, 0.2f, 1}, 1e-4f);
			for (const int x : {0, kWidth - 1}) {
				for (const int y : {0, kHeight - 1}) {
					expectColor(r, x, y, {0, 0, 0, 1}, 1e-4f);
				}
			}
		},
		tiled);
}

TEST(Models, SoftFocusBlurs)
{
	const Example effect(BUNDLE_MODELS, kOfxImageEffectContextFilter, 0);
	effect->setInput("Source", paint([](int x, int) { return x < 32 ? Color{0, 0, 0, 1} : Color{1, 1, 1, 1}; }));
	effect->setParam("radius", {2});
	const RenderResult result = effect->render({});
	expectColor(result, 20, 10, {0, 0, 0, 1});
	expectColor(result, 31, 10, {0.4f, 0.4f, 0.4f, 1});
	expectColor(result, 40, 10, {1, 1, 1, 1});
}

TEST(Models, CloudsFollowTheSeed)
{
	const Example effect(BUNDLE_MODELS, kOfxImageEffectContextGenerator, 1);
	const RenderResult first = effect->render({});
	const RenderResult again = effect->render(at(7));
	effect->setParam("seed", {5});
	const RenderResult other = effect->render({});
	ASSERT_TRUE(first.ok() && again.ok() && other.ok());
	float same = 0;
	float different = 0;
	for (int x = 0; x < kWidth; ++x) {
		same += std::abs(value(first.image, x, 10, 0) - value(again.image, x, 10, 0));
		different += std::abs(value(first.image, x, 10, 0) - value(other.image, x, 10, 0));
	}
	EXPECT_EQ(same, 0);
	EXPECT_GT(different, 1);
}

TEST(Models, LightLeakShowsItsClipOnceItIsMade)
{
	const Example effect(BUNDLE_MODELS, kOfxImageEffectContextFilter, 2);
	effect->setInput("Source", flat({0, 0, 0, 1}));
	expectColor(effect->render({}), 1, 10, {0, 0, 0, 1});
	effect->instanceChanged("make");
	for (int i = 0; i < 2000; ++i) {
		const RenderResult result = effect->render({});
		ASSERT_TRUE(result.ok());
		if (value(result.image, 1, 10, 0) > 0.9f) {
			break;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(2));
	}
	EXPECT_GT(value(effect->render({}).image, 1, 10, 0), 0.9f);
	EXPECT_LT(value(effect->render(at(47)).image, 1, 10, 0), 0.1f);
	EXPECT_GT(value(effect->render(at(47)).image, 62, 10, 0), 0.9f);
}

TEST(Snow, TellsTheHostThatItMoves)
{
	const Example effect(BUNDLE_SNOW, kOfxImageEffectContextFilter);
	ASSERT_EQ(effect->clipPreferences(), kOfxStatOK);
	EXPECT_TRUE(effect->frameVarying());
}

TEST(Snow, FallsTheSameInAClipThatStartsLate)
{
	const auto picture = [](double firstFrame) {
		const Example effect(BUNDLE_SNOW, kOfxImageEffectContextFilter, 0, HostOptions::spec(), firstFrame);
		effect->setInput("Source", flat({0, 0, 0.25f, 1}));
		effect->setParam("size", {0.08});
		return effect->render(at(firstFrame + 10)).image;
	};
	const ImageBuffer early = picture(0);
	const ImageBuffer late = picture(24.0 * 3600);
	double sum = 0;
	float most = 0;
	for (int y = 0; y < kHeight; ++y) {
		for (int x = 0; x < kWidth; ++x) {
			sum += value(early, x, y, 0);
			most = std::max(most, std::fabs(value(early, x, y, 0) - value(late, x, y, 0)));
		}
	}
	EXPECT_GT(sum, 1);
	EXPECT_LT(most, 0.05f);
}

TEST(Snow, FallsInFrontOfTheSource)
{
	const Example effect(BUNDLE_SNOW, kOfxImageEffectContextFilter);
	effect->setInput("Source", flat({0, 0, 0.25f, 1}));
	const auto lit = [](const RenderResult& r) {
		int count = 0;
		for (int y = 0; y < kHeight; ++y) {
			for (int x = 0; x < kWidth; ++x) {
				count += value(r.image, x, y, 0) > 0.05f ? 1 : 0;
			}
		}
		return count;
	};
	effect->setParam("flakes", {0});
	effect.onEveryApi([&](const RenderResult& r) { EXPECT_EQ(lit(r), 0); });
	effect->setParam("flakes", {200});
	effect->setParam("size", {0.08});
	effect.onEveryApi([&](const RenderResult& r) { EXPECT_GT(lit(r), 50); });

	// A large flake fades from its center, so few of its pixels are full.
	effect->setParam("flakes", {1});
	effect->setParam("size", {0.8});
	effect.onEveryApi([&](const RenderResult& r) {
		int full = 0;
		for (int y = 0; y < kHeight; ++y) {
			for (int x = 0; x < kWidth; ++x) {
				full += value(r.image, x, y, 0) > 0.95f ? 1 : 0;
			}
		}
		EXPECT_GT(lit(r), 100);
		EXPECT_LT(full, lit(r) / 3);
	});
}

TEST(VectorScale, ScalesTheVectorsAndNotTheColor)
{
	const Example effect(BUNDLE_VECTORSCALE, kOfxImageEffectContextFilter, 0, HostOptions::nuke());
	effect->setInput("Source", flat({0.1f, 0.2f, 0.3f, 1}));
	effect->setPlane("Source", nuke::kPlaneForwardMotion, flat({30, -40, 0, 0}, Components::XY));
	effect->setParam("scale", {2, 0.5});
	RenderRequest request;
	request.planes = {nuke::kPlaneForwardMotion};
	const RenderResult result = effect->render(request);
	ASSERT_TRUE(result.ok());
	const ImageBuffer& motion = result.planes.at(nuke::kPlaneForwardMotion);
	EXPECT_FLOAT_EQ(value(motion, 5, 5, 0), 60);
	EXPECT_FLOAT_EQ(value(motion, 5, 5, 1), -20);

	effect->setParam("scale", {1, 1});
	effect->setParam("showMotion", {1});
	request.planes = {nuke::kPlaneColour};
	expectColor(effect->render(request), 5, 5, {0.5f, 0.5f, 0.5f, 1});
}

TEST(VectorScale, LeavesTheColorOnAHostWithoutPlanes)
{
	const Example effect(BUNDLE_VECTORSCALE, kOfxImageEffectContextFilter);
	effect->setInput("Source", flat({0.1f, 0.2f, 0.3f, 1}));
	effect->setParam("showMotion", {1});
	expectColor(effect->render({}), 5, 5, {0.1f, 0.2f, 0.3f, 1});
}

int main(int argc, char** argv)
{
	// The effects keep their logs and caches in the build folder during the tests.
	const std::string root = EXAMPLES_TEST_ROOT;
	setFolder("OFXGRIP_LOG_DIR", root + "/logs");
	setFolder("OFXGRIP_SUPPORT_DIR", root + "/support");
	setFolder("OFXGRIP_CACHE_DIR", root + "/cache");
	::testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}
