// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Renders the ports of Resolve's samples, and compares them with what each sample computes.
#include "PortSupport.hpp"

using namespace ports;

namespace {

constexpr int kWidth = 40;
constexpr int kHeight = 24;
constexpr Color kColor{0.4f, 0.2f, 0.6f, 0.8f};
const std::vector<BitDepth> kFloat{BitDepth::Float};

Project project()
{
	Project p;
	p.width = kWidth;
	p.height = kHeight;
	p.lastFrame = 48;
	return p;
}

std::shared_ptr<ImageBuffer> flat(const Color& color)
{
	return paint(kWidth, kHeight, BitDepth::Float, [&](int, int) { return color; });
}

/*! The largest distance of a render's pixels from one color. */
float distance(const RenderResult& result, const Color& wanted)
{
	float most = result.ok() ? 0 : INFINITY;
	for (int y = 0; result.ok() && y < result.image.desc().bounds.y2; ++y) {
		for (int x = 0; x < result.image.desc().bounds.x2; ++x) {
			for (std::size_t c = 0; c < 4; ++c) {
				most = std::max(most, std::abs(value(result.image, x, y, c) - wanted[c]));
			}
		}
	}
	return most;
}

/*! Renders frame 10 on the CPU, Metal, OpenCL, and CUDA, where the port serves them. */
void onEveryApi(Instance& instance, const std::function<void(const RenderResult&)>& check, Time time = 10)
{
	ApiCount count;
	for (const GpuApi api : {GpuApi::None, GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
		RenderRequest request;
		request.gpu = api;
		request.time = time;
		SCOPED_TRACE(std::string(toString(api)));
		const RenderResult result = instance.render(request);
		count.add(result);
		expectCuda(request, result);
		check(result);
	}
}

}  // namespace

TEST(ResolveGain, ScalesTheColorAndEachChannel)
{
	const Port port(BUNDLE_RESOLVEGAIN, kOfxImageEffectContextFilter, project());
	port->setInput("Source", flat(kColor));
	port->setParam("scale", {2});
	port->setParam("scaleG", {0.5});
	port->setParam("scaleA", {0.25});
	onEveryApi(*port.operator->(), [](const RenderResult& r) { EXPECT_LE(distance(r, {0.8f, 0.2f, 1.2f, 0.2f}), 1e-5f); });
	port->setParam("scaleComponents", {0});
	onEveryApi(*port.operator->(), [](const RenderResult& r) { EXPECT_LE(distance(r, {0.8f, 0.4f, 1.2f, 0.8f}), 1e-5f); });
}

TEST(ResolveGain, IsTheSourceWhileEveryScaleIsOne)
{
	const Port port(BUNDLE_RESOLVEGAIN, kOfxImageEffectContextFilter, project());
	port->setInput("Source", flat(kColor));
	std::string clip;
	Time time = 0;
	EXPECT_TRUE(port->isIdentity(0, {1, 1}, {}, clip, time));
	EXPECT_EQ(clip, "Source");
	port->setParam("scaleA", {0.5});
	EXPECT_FALSE(port->isIdentity(0, {1, 1}, {}, clip, time));
	port->setParam("scaleComponents", {0});
	EXPECT_TRUE(port->isIdentity(0, {1, 1}, {}, clip, time));
}

TEST(ResolveGain, TheCheckboxEnablesTheChannels)
{
	const Port port(BUNDLE_RESOLVEGAIN, kOfxImageEffectContextFilter, project());
	const auto enabled = [&] { return port->param("scaleR")->props().getInt(kOfxParamPropEnabled, 1) != 0; };
	EXPECT_TRUE(enabled());
	port->setParam("scaleComponents", {0});
	port->instanceChanged("scaleComponents");
	EXPECT_FALSE(enabled());
}

TEST(ResolveGain, DrawsOverTheViewer)
{
	const Port port(BUNDLE_RESOLVEGAIN, kOfxImageEffectContextFilter, project());
	ASSERT_TRUE(port->hasOverlay());
	EXPECT_EQ(port->overlayDraw(), kOfxStatOK);
	std::vector<std::string> shapes;
	for (const DrawCall& call : port->drawCalls()) {
		if (call.op == "lines" || call.op == "ellipse" || call.op == "text") {
			shapes.push_back(call.op);
		}
	}
	EXPECT_EQ(shapes, (std::vector<std::string>{"lines", "ellipse", "text"}));
}

TEST(ResolveDissolveTransition, TheSpeedReachesTheSecondClipEarly)
{
	const Port port(BUNDLE_RESOLVEDISSOLVETRANSITION, kOfxImageEffectContextTransition, project());
	port->setInput("SourceFrom", flat({1, 0, 0, 1}));
	port->setInput("SourceTo", flat({0, 1, 0, 1}));
	port->setParam("Transition", {0.25});
	onEveryApi(*port.operator->(), [](const RenderResult& r) { EXPECT_LE(distance(r, {0.75f, 0.25f, 0, 1}), 1e-5f); });
	port->setParam("dissolveSpeed", {3});
	onEveryApi(*port.operator->(), [](const RenderResult& r) { EXPECT_LE(distance(r, {0.25f, 0.75f, 0, 1}), 1e-5f); });
	port->setParam("dissolveSpeed", {4});
	std::string clip;
	Time time = 0;
	EXPECT_TRUE(port->isIdentity(0, {1, 1}, {}, clip, time));
	EXPECT_EQ(clip, "SourceTo");
}

namespace {

/*! The frame at a time is as red as its number of hundredths. */
void playNumbers(const Port& port)
{
	port->setInput("Source", flat({0.1f, 0, 0, 1}));
	for (int frame = 0; frame <= 20; ++frame) {
		port->setInputAt("Source", frame, flat({static_cast<float>(frame) / 100, 0, 0, 1}));
	}
}

/*! What the samples compute at frame 10. */
Color blended(double blend, int interval)
{
	const double before = blend * blend * (1 - blend);
	const double now = blend * (1 - blend);
	const double after = 1 - blend;
	return {static_cast<float>((before * (10 - interval) + now * 10 + after * (10 + interval)) / 100), 0, 0, static_cast<float>(before + now + after)};
}

}  // namespace

TEST(ResolveTemporalBlur, BlendsThreeFramesAndNamesThem)
{
	const Port port(BUNDLE_RESOLVETEMPORALBLUR, kOfxImageEffectContextFilter, project());
	playNumbers(port);
	for (const int interval : {0, 2, 5}) {
		port->setParam("interval", {static_cast<double>(interval)});
		std::map<std::string, std::vector<FrameRange>> frames;
		EXPECT_EQ(port->framesNeeded(10, frames), kOfxStatOK);
		double low = 10;
		double high = 10;
		for (const FrameRange& range : frames["Source"]) {
			low = std::min(low, range.first);
			high = std::max(high, range.last);
		}
		EXPECT_EQ(low, 10 - interval);
		EXPECT_EQ(high, 10 + interval);
		for (const double blend : {0.0, 0.5, 0.9}) {
			port->setParam("blend", {blend});
			SCOPED_TRACE(std::to_string(interval) + " " + std::to_string(blend));
			onEveryApi(*port.operator->(), [&](const RenderResult& r) { EXPECT_LE(distance(r, blended(blend, interval)), 1e-5f); });
		}
	}
}

TEST(ResolveRandomFrameAccess, ReadsFramesItDidNotName)
{
	const Port port(BUNDLE_RESOLVERANDOMFRAMEACCESS, kOfxImageEffectContextFilter, project());
	playNumbers(port);
	std::map<std::string, std::vector<FrameRange>> frames;
	EXPECT_EQ(port->framesNeeded(10, frames), kOfxStatReplyDefault);
	onEveryApi(*port.operator->(), [](const RenderResult& r) { EXPECT_LE(distance(r, blended(0.5, 2)), 1e-5f); });
}
