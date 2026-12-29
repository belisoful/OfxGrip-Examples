// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Checks the examples of `Features`: what each feature does in a bundle, from the host's side.
#include "PortSupport.hpp"

#include <ofxgrip/adapters/fxgrip/Preset.hpp>
#include <ofxgrip/core/Curve.hpp>
#include <ofxgrip/core/Histogram.hpp>
#include <ofxgrip/core/InstanceChannel.hpp>
#include <ofxgrip/core/Path.hpp>
#include <ofxgrip/core/TextImage.hpp>
#include <ofxgrip/ofx/effect/InstanceStateCodec.hpp>
#include <ofxgrip/ofx/features/Versioning.hpp>

#include <filesystem>
#include <fstream>
#include <iterator>

using namespace ports;

namespace {

constexpr int kSide = 64;

Project square(int side = kSide)
{
	Project p;
	p.width = side;
	p.height = side;
	p.lastFrame = 48;
	return p;
}

std::shared_ptr<ImageBuffer> flat(Color color, int side = kSide)
{
	return paint(side, side, BitDepth::Float, [color](int, int) { return color; });
}

void expectColor(const RenderResult& result, int x, int y, Color expected, float tolerance = 1e-5f)
{
	ASSERT_TRUE(result.ok());
	for (std::size_t c = 0; c < 4; ++c) {
		EXPECT_NEAR(value(result.image, x, y, c), expected[c], tolerance) << "at " << x << "," << y << " channel " << c;
	}
}

RenderRequest at(Time time)
{
	RenderRequest request;
	request.time = time;
	return request;
}

/*! Picks the first row of a menu whose label holds a text, as a user does. */
void pick(const Port& port, const std::string& menu, const std::string& label)
{
	const std::vector<std::string> rows = port->param(menu)->props().getStrings(kOfxParamPropChoiceOption);
	const auto row = std::find_if(rows.begin(), rows.end(), [&](const std::string& text) { return text.find(label) != std::string::npos; });
	ASSERT_NE(row, rows.end()) << menu << " has no row " << label;
	port->setParam(menu, {static_cast<double>(row - rows.begin())});
	ASSERT_EQ(port->instanceChanged(menu), kOfxStatOK);
}

/*! Saves an instance and opens the project again. */
std::unique_ptr<Instance> reopened(const Port& port, const Project& project)
{
	port->prepareToSave();
	return port.host().createInstance(kOfxImageEffectContextFilter, project, {}, [&](minihost::ParamSet& set) { port->copySavedTo(set); });
}

float mostDifference(const ImageBuffer& image, Color color)
{
	float most = 0;
	for (int y = 0; y < kSide; ++y) {
		for (int x = 0; x < kSide; ++x) {
			for (std::size_t c = 0; c < 4; ++c) {
				most = std::max(most, std::abs(value(image, x, y, c) - color[c]));
			}
		}
	}
	return most;
}

std::string logOf(const std::string& identifier)
{
	std::ifstream file(std::string(EXAMPLES_TEST_ROOT "/logs/") + identifier + ".log");
	return {std::istreambuf_iterator<char>(file), {}};
}

}  // namespace

TEST(Product, AProjectOfVersionOneKeepsItsLook)
{
	const Port effect(BUNDLE_PRODUCT, kOfxImageEffectContextFilter, square());
	effect->setInput("Source", flat({0.4f, 0.1f, 0, 1}));
	effect->setParam("gain", {4});
	expectColor(effect->render({}), 5, 5, {1.6f, 0.4f, 0, 1});
	// What a project of version 1 holds: that version's record, and the gain under its old name.
	const std::string state = encodeInstanceState({{std::string(Versioning::kPersistenceKey), Versioning::encode({1, {1, 0, 0}})}});
	const auto old = effect.host().createInstance(kOfxImageEffectContextFilter, square(), {}, [&state](minihost::ParamSet& set) {
		set.find("ofxgrip_state")->setStringValue(state);
		set.find("brightness")->setNumericValue({4});
	});
	ASSERT_NE(old, nullptr);
	old->setInput("Source", flat({0.4f, 0.1f, 0, 1}));
	expectColor(old->render({}), 5, 5, {1, 0.4f, 0, 1});
}

TEST(Product, AFrameWithoutALicenseHasAMark)
{
	const Port effect(BUNDLE_PRODUCT, kOfxImageEffectContextFilter, square());
	const Color gray{0.25f, 0.25f, 0.25f, 1};
	effect->setInput("Source", flat(gray));
	EXPECT_EQ(mostDifference(effect->render({}).image, gray), 0) << "a trial has no mark";
	pick(effect, "ofxgrip_debug", "Unlicensed");
	EXPECT_GT(mostDifference(effect->render({}).image, gray), 0.05f);
	pick(effect, "ofxgrip_debug", "Licensed");
	EXPECT_EQ(mostDifference(effect->render({}).image, gray), 0);
}

TEST(Product, TheMenusShowTheCreditsAndTheHiddenControls)
{
	const Port effect(BUNDLE_PRODUCT, kOfxImageEffectContextFilter, square());
	pick(effect, "ofxgrip_about", "Credits");
	const std::vector<std::string> messages = effect->messages();
	EXPECT_TRUE(std::any_of(messages.begin(), messages.end(), [](const std::string& text) { return text.find("Made with OfxGrip.") != std::string::npos; }));
	EXPECT_EQ(effect->param("brightness")->props().getInt(kOfxParamPropSecret, 0), 1);
	pick(effect, "ofxgrip_debug", "Reveal");
	EXPECT_EQ(effect->param("brightness")->props().getInt(kOfxParamPropSecret, 1), 0);
}

TEST(Bounce, FramesInAnyOrderShowOneFall)
{
	const Project project = square();
	const Port inOrder(BUNDLE_BOUNCE, kOfxImageEffectContextFilter, project);
	const Port backwards(BUNDLE_BOUNCE, kOfxImageEffectContextFilter, project);
	std::vector<RenderResult> frames;
	for (int time = 0; time <= 40; time += 4) {
		frames.push_back(inOrder->render(at(time)));
	}
	for (int time = 40; time >= 0; time -= 4) {
		EXPECT_EQ(difference(frames[static_cast<std::size_t>(time / 4)], backwards->render(at(time))), 0) << time;
	}
	EXPECT_GT(difference(frames[0], frames[3]), 0.5f) << "the square moves";
}

TEST(Bounce, TellsTheHostThatItMoves)
{
	const Port effect(BUNDLE_BOUNCE, kOfxImageEffectContextFilter, square());
	ASSERT_EQ(effect->clipPreferences(), kOfxStatOK);
	EXPECT_TRUE(effect->frameVarying());
}

TEST(Bounce, EveryApiDrawsTheCpusFrame)
{
	const Port effect(BUNDLE_BOUNCE, kOfxImageEffectContextFilter, square());
	effect->setInput("Source", flat({0, 0, 0.5f, 1}));
	const RenderResult cpu = effect->render(at(10));
	ApiCount count;
	for (const GpuApi api : {GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
		RenderRequest request = at(10);
		request.gpu = api;
		SCOPED_TRACE(std::string(toString(api)));
		const RenderResult result = effect->render(request);
		ASSERT_TRUE(result.ok());
		expectCuda(request, result);
		count.add(result);
		EXPECT_LE(difference(cpu, result), 1e-3f);
	}
}

TEST(Bounce, TheProjectKeepsTheSteps)
{
	const Project project = square();
	const Port effect(BUNDLE_BOUNCE, kOfxImageEffectContextFilter, project);
	effect->prepareToSave();
	const std::size_t before = effect->param("ofxgrip_state")->stringValueAt(0).size();
	const RenderResult first = effect->render(at(30));
	const std::unique_ptr<Instance> again = reopened(effect, project);
	ASSERT_NE(again, nullptr);
	EXPECT_GT(again->param("ofxgrip_state")->stringValueAt(0).size(), before + 1000) << "thirty steps are in the project";
	EXPECT_EQ(difference(first, again->render(at(30))), 0);
	// Another setting makes other steps.
	again->setParam("gravity", {8});
	EXPECT_GT(difference(first, again->render(at(30))), 0.5f);
}

TEST(Trail, AveragesTheFramesOfTheShutterInTheChannelsThatAreOn)
{
	const Port effect(BUNDLE_TRAIL, kOfxImageEffectContextFilter, square());
	effect->setInput("Source", flat({0, 0, 0, 1}));
	for (int time = 0; time <= 20; ++time) {
		effect->setInputAt("Source", time, flat({static_cast<float>(time * time), static_cast<float>(time * time), 0, 1}));
	}
	// The shutter is open from 8 to 12. The samples at 8.5, 9.5, 10.5, and 11.5 read the frames 9 to 12.
	constexpr float red = (81 + 100 + 121 + 144) / 4.0f;
	expectColor(effect->render(at(10)), 5, 5, {red, red, 0, 1});
	std::string green;
	for (const std::string& name : effect->paramNames()) {
		if (effect->param(name)->props().getString(kOfxPropLabel) == "Green") {
			green = name;
		}
	}
	ASSERT_FALSE(green.empty());
	effect->setParam(green, {0});
	expectColor(effect->render(at(10)), 5, 5, {red, 100, 0, 1});
}

TEST(Grade, ThePresetAndTheLevelsChangeEveryApisFrame)
{
	const Port effect(BUNDLE_GRADE, kOfxImageEffectContextFilter, square());
	const auto check = [&](Color expected) {
		for (const GpuApi api : {GpuApi::None, GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
			RenderRequest request;
			request.gpu = api;
			SCOPED_TRACE(std::string(toString(api)));
			const RenderResult result = effect->render(request);
			expectCuda(request, result);
			expectColor(result, 5, 5, expected, 2e-3f);
		}
	};
	effect->setInput("Source", flat({0.5f, 0.25f, 0.75f, 1}));
	check({0.5f, 0.25f, 0.75f, 1});
	pick(effect, "presets", "Faded");
	check({0.5f, 0.35f, 0.65f, 1});
	pick(effect, "presets", "Warm");
	check({0.55f, 0.25f, 0.6f, 1});
	for (const char* name : {"Faded", "Contrast", "Warm"}) {
		EXPECT_TRUE(std::filesystem::is_regular_file(std::filesystem::path(BUNDLE_GRADE) / "Contents/Resources/Presets/look" / (std::string(name) + ".png"))) << name;
	}
	effect->setStringParam("curves", "");
	check({0.5f, 0.25f, 0.75f, 1});
	HistogramLevels levels;
	levels.channel(HistogramChannel::Red).whiteIn = 0.5;
	levels.channel(HistogramChannel::Green).gamma = 2;
	levels.channel(HistogramChannel::Blue).blackIn = 0.5;
	effect->setStringParam("levels", levels.toText());
	check({1, 0.5f, 0.5f, 1});
	// The RGB channel, the output levels, and the Alpha channel count too.
	levels = {};
	levels.channel(HistogramChannel::RGB) = {.blackIn = 0.25, .blackOut = 0.1, .whiteIn = 0.75, .whiteOut = 0.9, .gamma = 2};
	levels.channel(HistogramChannel::Red).whiteOut = 0.8;
	levels.channel(HistogramChannel::Alpha).whiteOut = 0.5;
	effect->setStringParam("levels", levels.toText());
	const RGBA expected = levels.apply({0.5, 0.25, 0.75, 1});
	check({static_cast<float>(expected.r), static_cast<float>(expected.g), static_cast<float>(expected.b), static_cast<float>(expected.a)});
}

TEST(Title, DrawsOnThePointAndFadesOverTheClip)
{
	Project project = square();
	project.firstFrame = 0;
	project.lastFrame = 20;
	const Port effect(BUNDLE_TITLE, kOfxImageEffectContextFilter, project);
	const Color grey{0.25f, 0.25f, 0.25f, 1};
	effect->setInput("Source", flat(grey));
	effect->setParam("size", {30});
	const auto brightest = [&](Time time, const RectI& in) {
		const RenderResult result = effect->render(at(time));
		EXPECT_TRUE(result.ok());
		float most = 0;
		for (int y = in.y1; y < in.y2; ++y) {
			for (int x = in.x1; x < in.x2; ++x) {
				most = std::max(most, value(result.image, x, y, 0));
			}
		}
		return most;
	};
	const RectI whole{0, 0, 64, 64};
	if (!textRenderingAvailable()) {
		GTEST_SKIP() << "This system has no text renderer";
	}
	effect->setStringParam("text", "H");
	EXPECT_GT(brightest(10, whole), 0.9f);
	// The point moves the text, so the far side shows the source.
	effect->setParam("center", {16, 16});
	EXPECT_GT(brightest(10, {0, 0, 32, 32}), 0.9f);
	EXPECT_EQ(brightest(10, {40, 40, 64, 64}), 0.25f);
	effect->instanceChanged("fade");
	EXPECT_EQ(effect->param("opacity")->keyTimes(), (std::vector<Time>{0, 2, 18, 20}));
	EXPECT_EQ(brightest(0, whole), 0.25f);
	EXPECT_GT(brightest(10, whole), 0.9f);
	EXPECT_EQ(brightest(20, whole), 0.25f);
	effect->instanceChanged("noFade");
	EXPECT_EQ(effect->param("opacity")->keyCount(), 0);
	EXPECT_GT(brightest(0, whole), 0.9f);
}

TEST(Cutout, KeepsTheInsideOfThePathTheUserDrags)
{
	const Port effect(BUNDLE_CUTOUT, kOfxImageEffectContextFilter, square());
	const Color white{1, 1, 1, 1};
	effect->setInput("Source", flat(white));
	const std::vector<Point2D> corners{{16, 16}, {48, 16}, {48, 48}, {16, 48}};
	effect->setStringParam("path", PathData::fromLocations(corners, true).toText());
	expectColor(effect->render({}), 32, 32, white);
	expectColor(effect->render({}), 8, 8, {0, 0, 0, 0});
	RenderRequest half;
	half.renderScale = {0.5, 0.5};
	effect->setInput("Source", paint(32, 32, BitDepth::Float, [white](int, int) { return white; }, {0.5, 0.5}));
	expectColor(effect->render(half), 16, 16, white);
	expectColor(effect->render(half), 4, 4, {0, 0, 0, 0});
	effect->setInput("Source", flat(white));
	// The lower left corner moves outward, and the pixel beside it comes in.
	ASSERT_TRUE(effect->hasOverlay());
	effect->overlayPenDown({16, 16});
	effect->overlayPenMotion({2, 2});
	effect->overlayPenUp({2, 2});
	PathData path;
	ASSERT_TRUE(PathData::fromText(effect->param("path")->stringValueAt(0), path).ok());
	ASSERT_EQ(path.vertices().size(), 4u);
	EXPECT_EQ(path.vertices()[0].location, (Point2D{2, 2}));
	expectColor(effect->render({}), 8, 8, white);
	// A press on the outline adds a corner.
	effect->overlayPenDown({48, 32});
	effect->overlayPenMotion({60, 32});
	effect->overlayPenUp({60, 32});
	ASSERT_TRUE(PathData::fromText(effect->param("path")->stringValueAt(0), path).ok());
	EXPECT_EQ(path.vertices().size(), 5u);
	expectColor(effect->render({}), 54, 32, white);
}

#if defined(__APPLE__)
TEST(Follow, TheLightStaysOnTheObject)
{
	constexpr int kFrame = 256;
	constexpr int kObject = 48;
	Project project = square(kFrame);
	project.lastFrame = 6;
	const Port effect(BUNDLE_FOLLOW, kOfxImageEffectContextFilter, project);
	const auto picture = [](int time) {
		return paint(kFrame, kFrame, BitDepth::Float, [time](int x, int y) {
			const int left = 80 + 4 * time;
			const int bottom = 100 + 2 * time;
			const bool in = x >= left && x < left + kObject && y >= bottom && y < bottom + kObject;
			const float shade = in ? (((x - left) / 12 + (y - bottom) / 12) % 2 == 0 ? 0.95f : 0.6f) : 0.2f;
			return Color{shade, shade, shade, 1};
		});
	};
	effect->setInput("Source", picture(0));
	for (int time = 0; time <= 6; ++time) {
		effect->setInputAt("Source", time, picture(time));
	}
	effect->setParam("lowerLeft", {80, 100});
	effect->setParam("upperRight", {80 + kObject, 100 + kObject});
	ASSERT_EQ(effect->instanceChanged("track"), kOfxStatOK);
	const std::vector<double> center = effect->param("center")->numericValueAt(6);
	EXPECT_NEAR(center[0], 80 + 24 + kObject / 2.0, 8);
	EXPECT_NEAR(center[1], 100 + 12 + kObject / 2.0, 8);
	const RenderResult last = effect->render(at(6));
	expectColor(last, 10, 10, {0.05f, 0.05f, 0.05f, 1});
	EXPECT_GT(value(last.image, 104 + kObject / 2, 112 + kObject / 2, 0), 0.5f);
}
#endif

TEST(Remote, ACompanionsPresetSetsTheTint)
{
	const Port effect(BUNDLE_REMOTE, kOfxImageEffectContextFilter, square());
	effect->setInput("Source", flat({1, 1, 1, 1}));
	expectColor(effect->render({}), 5, 5, {1, 1, 1, 1});
	// The mailbox is a folder of the plug-in's support folder.
	std::filesystem::path root;
	for (const auto& entry : std::filesystem::recursive_directory_iterator(EXAMPLES_TEST_ROOT "/support")) {
		if (entry.is_directory() && entry.path().filename() == "Instances") {
			root = entry.path().parent_path();
		}
	}
	ASSERT_FALSE(root.empty());
	const ChannelMailbox mailbox(root);
	const std::string uuid = "5B0B1E52-64C1-4C39-9B62-7C4C7F0A2D11";
	std::string instance;
	for (const ChannelInstanceRecord& record : mailbox.instanceRecords(uuid)) {
		instance = record.processId == currentProcessId() ? record.instanceId : instance;
	}
	ASSERT_FALSE(instance.empty());
	fxgrip::Preset preset;
	preset.name = "Red";
	preset.pluginUuid = uuid;
	preset.values[1] = Value(RGBA{1, 0.5, 0.25, 1});
	ASSERT_TRUE(mailbox.enqueue(preset.toPlist(), uuid, instance, currentProcessId(), "test", preset.name).ok());
	// The companion's nudge wakes the instance.
	effect->setParam(kChannelNudgeParameterKey, {1});
	ASSERT_EQ(effect->instanceChanged(kChannelNudgeParameterKey), kOfxStatOK);
	expectColor(effect->render({}), 5, 5, {1, 0.5f, 0.25f, 1});
	const std::string log = logOf("com.belisoful.ofxgrip.examples.remote");
	EXPECT_NE(log.find("Telemetry for example: "), std::string::npos);
}
