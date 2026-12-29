// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Checks the direct ports of AEGrip's own feature examples (`AEGrip/OfxGrip/*/Native`), against the version on
// the FxGrip adapter in `Features` where both draw the same.
#include "PortSupport.hpp"

#include <ofxgrip/core/Curve.hpp>
#include <ofxgrip/core/Histogram.hpp>
#include <ofxgrip/core/InstanceChannel.hpp>
#include <ofxgrip/core/ObjectTrackerData.hpp>
#include <ofxgrip/core/Path.hpp>
#include <ofxgrip/core/TextImage.hpp>

#include <filesystem>

using namespace ports;

namespace {

constexpr int kSide = 64;

Project square(int side = kSide)
{
	Project p;
	p.width = side;
	p.height = side;
	p.lastFrame = 20;
	return p;
}

std::shared_ptr<ImageBuffer> flat(Color color, int side = kSide)
{
	return paint(side, side, BitDepth::Float, [color](int, int) { return color; });
}

std::shared_ptr<ImageBuffer> ramp()
{
	return paint(kSide, kSide, BitDepth::Float, [](int x, int y) { return Color{static_cast<float>(x) / 63, static_cast<float>(y) / 63, static_cast<float>((x + y) % 9) / 8, 1}; });
}

RenderRequest at(Time time, GpuApi api = GpuApi::None)
{
	RenderRequest request;
	request.time = time;
	request.gpu = api;
	return request;
}

void expectColor(const RenderResult& result, int x, int y, Color expected, float tolerance = 1e-5f)
{
	ASSERT_TRUE(result.ok());
	for (std::size_t c = 0; c < 4; ++c) {
		EXPECT_NEAR(value(result.image, x, y, c), expected[c], tolerance) << "at " << x << "," << y << " channel " << c;
	}
}

}  // namespace

TEST(AegripGradeNative, DrawsTheFramesOfTheVersionOnTheFxGripAdapter)
{
	const Port direct(BUNDLE_AEGRADENATIVE, kOfxImageEffectContextFilter, square());
	const Port adapter(BUNDLE_GRADE, kOfxImageEffectContextFilter, square());
	HistogramLevels levels;
	levels.channel(HistogramChannel::RGB) = {.blackIn = 0.1, .blackOut = 0.05, .whiteIn = 0.9, .whiteOut = 0.95, .gamma = 1.5};
	levels.channel(HistogramChannel::Red).whiteIn = 0.5;
	CurveSet curves;
	curves.setCurve("green", CurveData(std::vector<Point2D>{{0, 0.3}, {1, 0.7}}, CurveRole::Remap, CurveDomain::Linear));
	for (const Port* port : {&direct, &adapter}) {
		(*port)->setInput("Source", ramp());
		(*port)->setStringParam("levels", levels.toText());
		(*port)->setStringParam("curves", curves.toText());
	}
	ApiCount count;
	for (const GpuApi api : {GpuApi::None, GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
		SCOPED_TRACE(std::string(toString(api)));
		const RenderRequest request = at(0, api);
		const RenderResult result = direct->render(request);
		ASSERT_TRUE(result.ok());
		expectCuda(request, result);
		count.add(result);
		EXPECT_EQ(difference(adapter->render(request), result), 0);
	}
}

TEST(AegripGradeNative, ALookSetsTheCurvesAndTheMenuShowsItsTitle)
{
	const Port effect(BUNDLE_AEGRADENATIVE, kOfxImageEffectContextFilter, square());
	effect->setInput("Source", flat({0.5f, 0.25f, 0.75f, 1}));
	expectColor(effect->render({}), 5, 5, {0.5f, 0.25f, 0.75f, 1}, 2e-3f);
	effect->setParam("looks", {2});
	ASSERT_EQ(effect->instanceChanged("looks"), kOfxStatOK);
	expectColor(effect->render({}), 5, 5, {0.5f, 0.35f, 0.65f, 1}, 2e-3f);
	EXPECT_EQ(effect->param("looks")->numericValueAt(0).at(0), 0);
	effect->setParam("looks", {1});
	ASSERT_EQ(effect->instanceChanged("looks"), kOfxStatOK);
	expectColor(effect->render({}), 5, 5, {0.5f, 0.25f, 0.75f, 1}, 2e-3f);
}

TEST(AegripTitleNative, DrawsAndFadesAsTheVersionOnTheFxGripAdapter)
{
	if (!textRenderingAvailable()) {
		GTEST_SKIP() << "This system has no text renderer";
	}
	const Port direct(BUNDLE_AETITLENATIVE, kOfxImageEffectContextFilter, square());
	const Port adapter(BUNDLE_TITLE, kOfxImageEffectContextFilter, square());
	for (const Port* port : {&direct, &adapter}) {
		(*port)->setInput("Source", ramp());
		(*port)->setParam("size", {30});
		(*port)->setStringParam("text", "Hi");
		ASSERT_EQ((*port)->instanceChanged("fade"), kOfxStatOK);
		EXPECT_EQ((*port)->param("opacity")->keyTimes(), (std::vector<Time>{0, 2, 18, 20}));
	}
	EXPECT_GT(difference(direct->render(at(0)), direct->render(at(10))), 0.2f) << "the text fades in";
	for (const Time time : {0, 1, 10, 20}) {
		EXPECT_EQ(difference(direct->render(at(time)), adapter->render(at(time))), 0) << time;
	}
	ASSERT_EQ(direct->instanceChanged("noFade"), kOfxStatOK);
	EXPECT_EQ(direct->param("opacity")->keyCount(), 0);
	EXPECT_EQ(difference(direct->render(at(0)), direct->render(at(10))), 0);
}

TEST(AegripCutoutNative, KeepsTheInsideOfThePathTheUserDrags)
{
	const Port effect(BUNDLE_AECUTOUTNATIVE, kOfxImageEffectContextFilter, square());
	const Color white{1, 1, 1, 1};
	effect->setInput("Source", flat(white));
	effect->setStringParam("path", PathData::fromLocations(std::vector<Point2D>{{16, 16}, {48, 16}, {48, 48}, {16, 48}}, true).toText());
	expectColor(effect->render({}), 32, 32, white);
	expectColor(effect->render({}), 8, 8, {0, 0, 0, 0});
	ASSERT_TRUE(effect->hasOverlay());
	effect->overlayPenDown({16, 16});
	effect->overlayPenMotion({2, 2});
	effect->overlayPenUp({2, 2});
	expectColor(effect->render({}), 8, 8, white);
	// Without a path the source stays whole.
	effect->setStringParam("path", PathData().toText());
	expectColor(effect->render({}), 60, 60, white);
}

TEST(AegripRemoteNative, ACompanionSetsTheTint)
{
	const Port effect(BUNDLE_AEREMOTENATIVE, kOfxImageEffectContextFilter, square());
	effect->setInput("Source", flat({1, 1, 1, 1}));
	const std::string identifier = "com.belisoful.ofxgrip.examples.aegrip.remote.native";
	std::string instance;
	std::filesystem::path root;
	for (const auto& entry : std::filesystem::recursive_directory_iterator(EXAMPLES_TEST_ROOT "/support")) {
		if (entry.is_directory() && entry.path().filename() == "Instances") {
			for (const ChannelInstanceRecord& record : ChannelMailbox(entry.path().parent_path()).instanceRecords(identifier)) {
				if (record.processId == currentProcessId()) {
					instance = record.instanceId;
					root = entry.path().parent_path();
				}
			}
		}
	}
	ASSERT_FALSE(instance.empty());
	const PlistDict payload{{"tint", PlistValue(PlistArray{PlistValue(1.0), PlistValue(0.5), PlistValue(0.25)})}};
	ASSERT_TRUE(ChannelMailbox(root).enqueue(PlistValue(payload), identifier, instance, currentProcessId(), "test", "Red").ok());
	expectColor(effect->render({}), 5, 5, {1, 1, 1, 1});
	effect->setParam(kChannelNudgeParameterKey, {1});
	ASSERT_EQ(effect->instanceChanged(kChannelNudgeParameterKey), kOfxStatOK);
	expectColor(effect->render({}), 5, 5, {1, 0.5f, 0.25f, 1});
	ASSERT_EQ(effect->instanceChanged("ask"), kOfxStatOK);
	ASSERT_FALSE(effect->messages().empty());
	EXPECT_NE(effect->messages().back().find("Companion link: "), std::string::npos);
}

TEST(AegripFollowNative, TheLightIsOnTheRegionUntilATrack)
{
	const Port effect(BUNDLE_AEFOLLOWNATIVE, kOfxImageEffectContextFilter, square());
	effect->setInput("Source", flat({1, 1, 1, 1}));
	effect->setParam("lowerLeft", {10, 10});
	effect->setParam("upperRight", {30, 30});
	expectColor(effect->render({}), 20, 20, {1, 1, 1, 1});
	expectColor(effect->render({}), 40, 40, {0.25f, 0.25f, 0.25f, 1});
	// The samples move it, and its size stays the region's.
	ObjectTrackerData data;
	data.setSample(0, {{0.5, 0.5, 0.75, 0.75}, 0, 1});
	effect->setStringParam("tracker", data.toText());
	expectColor(effect->render({}), 40, 40, {1, 1, 1, 1});
	expectColor(effect->render({}), 20, 20, {0.25f, 0.25f, 0.25f, 1});
}

#if !defined(__APPLE__)
TEST(AegripFollowNative, TrackTellsTheUserThatThisSystemHasNoTracker)
{
	const Port effect(BUNDLE_AEFOLLOWNATIVE, kOfxImageEffectContextFilter, square());
	effect->setInput("Source", flat({1, 1, 1, 1}));
	EXPECT_EQ(effect->instanceChanged("track"), kOfxStatErrUnsupported);
	ASSERT_FALSE(effect->messages().empty());
	EXPECT_NE(effect->messages().back().find("no object tracker"), std::string::npos);
}
#endif

#if defined(__APPLE__)
TEST(AegripFollowNative, TheLightStaysOnTheObject)
{
	constexpr int kFrame = 256;
	constexpr int kObject = 48;
	Project project = square(kFrame);
	project.lastFrame = 6;
	const Port effect(BUNDLE_AEFOLLOWNATIVE, kOfxImageEffectContextFilter, project);
	for (int time = 0; time <= 6; ++time) {
		effect->setInputAt("Source", time, paint(kFrame, kFrame, BitDepth::Float, [time](int x, int y) {
			const int left = 80 + 4 * time;
			const int bottom = 100 + 2 * time;
			const bool in = x >= left && x < left + kObject && y >= bottom && y < bottom + kObject;
			const float shade = in ? (((x - left) / 12 + (y - bottom) / 12) % 2 == 0 ? 0.95f : 0.6f) : 0.2f;
			return Color{shade, shade, shade, 1};
		}));
	}
	effect->setInput("Source", flat({0.2f, 0.2f, 0.2f, 1}, kFrame));
	effect->setParam("lowerLeft", {80, 100});
	effect->setParam("upperRight", {80 + kObject, 100 + kObject});
	ASSERT_EQ(effect->instanceChanged("track"), kOfxStatOK);
	ObjectTrackerData data;
	ASSERT_TRUE(ObjectTrackerData::fromText(effect->param("tracker")->stringValueAt(0), data).ok());
	const std::optional<RectD> last = data.boxAt(6);
	ASSERT_TRUE(last.has_value());
	EXPECT_NEAR((last->x1 + last->x2) / 2 * kFrame, 80 + 24 + kObject / 2.0, 8);
	EXPECT_NEAR((last->y1 + last->y2) / 2 * kFrame, 100 + 12 + kObject / 2.0, 8);
	const RenderResult frame = effect->render(at(6));
	expectColor(frame, 10, 10, {0.05f, 0.05f, 0.05f, 1});
	EXPECT_GT(value(frame.image, 104 + kObject / 2, 112 + kObject / 2, 0), 0.5f);
}
#endif
