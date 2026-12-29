// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// What the direct ports of the After Effects SDK's samples draw and do. The numbers are those of
// AEGrip-Examples' AdobeTests.cpp, so its places count from the upper left corner and its colors are straight.
#include "AegripSupport.hpp"

#include "../AEGrip/Adobe/ColorBox/PickerBox.hpp"
#include "../AEGrip/Adobe/HistoGrid/CellGrid.hpp"

#include <ofxgrip/core/Codec.hpp>
#include <ofxgrip/core/Path.hpp>
#include <ofxgrip/ofx/effect/InstanceStateCodec.hpp>
#include <ofxgrip/ofx/features/Versioning.hpp>

#include <vector>

using namespace ports;

TEST(AESkeleton, IsSound) { expectSoundExample(BUNDLE_AESKELETONNATIVE); }

TEST(AESkeleton, AddsTheSameLightAtEveryDepth)
{
	const Sample sample(BUNDLE_AESKELETONNATIVE);
	sample->setParam("gain", {25});
	for (const BitDepth depth : kDepths) {
		RenderRequest request;
		request.depth = depth;
		const RenderResult frame = sample.render(request);
		const bool clips = depth == BitDepth::UInt8 || depth == BitDepth::UInt16;
		const auto light = [clips](float c) { return clips ? std::min(c + 0.25f, 1.0f) : c + 0.25f; };
		for (int y = 0; y < kHeight; y += 5) {
			for (int x = 0; x < kWidth; x += 5) {
				const Color in = gradient(x + 0.5, y + 0.5);
				ASSERT_LT(worst(at(frame, x, y), premultiplied({light(in[0]), light(in[1]), light(in[2]), in[3]})), tolerance(depth)) << x << "," << y;
			}
		}
	}
	sample->setParam("gain", {0});
	EXPECT_TRUE(sample.render().wasIdentity);
}

TEST(AECheckout, IsSound) { expectSoundExample(BUNDLE_AECHECKOUTNATIVE); }

TEST(AECheckout, ShowsTheOtherClipsFrameInTheUpperHalf)
{
	const Sample sample(BUNDLE_AECHECKOUTNATIVE);
	// A clip that shows its own time as a gray.
	const auto clock = [](Time time) {
		const auto level = static_cast<float>(time / 100);
		return image(plain({level, level, level, 1}), {});
	};
	sample->setInputSource("Layer", clock);
	sample->setParam("frameOffset", {5});
	RenderRequest request;
	request.time = 10;
	const RenderResult frame = sample.render(request);
	EXPECT_NEAR(at(frame, 20, 5)[0], 0.15f, 1e-6f);
	EXPECT_NEAR(at(frame, 20, 23)[0], 0.15f, 1e-6f);
	EXPECT_LT(worst(at(frame, 20, 24), premultiplied(gradient(20.5, 24.5))), 1e-5f);
	EXPECT_LT(worst(at(frame, 20, 40), premultiplied(gradient(20.5, 40.5))), 1e-5f);

	std::map<std::string, std::vector<FrameRange>> frames;
	EXPECT_EQ(sample->framesNeeded(10, frames), kOfxStatOK);
	ASSERT_EQ(frames["Layer"].size(), 1u);
	EXPECT_EQ(frames["Layer"].front().first, 15);
	EXPECT_EQ(frames["Source"].front().first, 10);
}

TEST(AECheckout, ReadsItsSourceWithoutAnotherClip)
{
	const Port effect(BUNDLE_AECHECKOUTNATIVE, kOfxImageEffectContextFilter, project());
	effect->setInputSource("Source", [](Time time) {
		const auto level = static_cast<float>(time / 100);
		return image(plain({level, level, level, 1}), {});
	});
	effect->setParam("frameOffset", {-4});
	RenderRequest request;
	request.time = 10;
	const RenderResult frame = effect->render(request);
	ASSERT_TRUE(frame.ok());
	EXPECT_NEAR(at(frame, 20, 5)[0], 0.06f, 1e-6f);
	EXPECT_NEAR(at(frame, 20, 40)[0], 0.1f, 1e-6f);
	std::map<std::string, std::vector<FrameRange>> frames;
	EXPECT_EQ(effect->framesNeeded(10, frames), kOfxStatOK);
	EXPECT_EQ(frames["Source"].size(), 2u);
}

TEST(AECheckout, ItsButtonShowsAText)
{
	const Sample sample(BUNDLE_AECHECKOUTNATIVE);
	sample.press("more");
	EXPECT_FALSE(sample->messages().empty());
}

TEST(AEConvolutrix, IsSound) { expectSoundExample(BUNDLE_AECONVOLUTRIXNATIVE, false, {}, 4); }

TEST(AEConvolutrix, SharpensAnEdgeAndBlendsInTheColor)
{
	const Sample sample(BUNDLE_AECONVOLUTRIXNATIVE, [](double x, double) { return x < 32 ? Color{0.4f, 0.4f, 0.4f, 1} : Color{0.6f, 0.6f, 0.6f, 1}; });
	sample->setParam("blend", {0});
	const RenderResult frame = sample.render();
	EXPECT_LT(worst(at(frame, 10, 20), {0.4f, 0.4f, 0.4f, 1}), 1e-5f);
	EXPECT_LT(worst(at(frame, 0, 0), {0.4f, 0.4f, 0.4f, 1}), 1e-5f) << "an edge pixel stands for its missing neighbors";
	EXPECT_NEAR(at(frame, 31, 20)[0], 0.3f, 1e-5f) << "half the strength makes the center three times as heavy";
	EXPECT_NEAR(at(frame, 32, 20)[0], 0.7f, 1e-5f);
	sample->setParam("blend", {1});
	EXPECT_LT(worst(at(sample.render(), 10, 20), {1, 0, 1, 1}), 1e-5f);
	sample->setParam("sharpness", {0});
	EXPECT_TRUE(sample.render().wasIdentity);
}

TEST(AEGammaTable, IsSound)
{
	expectSoundExample(BUNDLE_AEGAMMATABLENATIVE, false, [](const Sample& sample) { sample->setParam("gamma", {1.6}); }, 2);
}

TEST(AEGammaTable, RaisesToTheInverseOfTheGamma)
{
	const Sample sample(BUNDLE_AEGAMMATABLENATIVE, plain({0.25f, 0.5f, 1, 1}));
	EXPECT_TRUE(sample.render().wasIdentity);
	expectColor(sample, {0.25f, 0.5f, 1, 1});
	sample->setParam("gamma", {2});
	expectColor(sample, {0.5f, std::sqrt(0.5f), 1, 1});
	sample->setParam("gamma", {0});
	expectColor(sample, {0, 0, 1, 1});
}

TEST(AEParamarama, IsSound) { expectSoundExample(BUNDLE_AEPARAMARAMANATIVE, false, {}, 4); }

TEST(AEParamarama, DeclaresEveryControlAndAnswersItsButton)
{
	const Sample sample(BUNDLE_AEPARAMARAMANATIVE, plain({0.2f, 0.4f, 0.6f, 1}));
	for (const char* name : {"integer", "color", "float", "checkbox", "angle", "popup", "point", "button"}) {
		EXPECT_NE(sample->param(name), nullptr) << name;
	}
	EXPECT_EQ(sample.number("integer"), 93);
	expectColor(sample, {0.2f, 0.4f, 0.6f, 1});
	sample.press("button");
	ASSERT_FALSE(sample->messages().empty());
	EXPECT_NE(sample->messages().back().find("pressed"), std::string::npos);
}

TEST(AEParamarama, SharpensInSixSteps)
{
	const Sample sample(BUNDLE_AEPARAMARAMANATIVE, [](double x, double) { return x < 32 ? Color{0.4f, 0.4f, 0.4f, 1} : Color{0.6f, 0.6f, 0.6f, 1}; });
	EXPECT_NEAR(at(sample.render(), 31, 20)[0], 0.4f - 5 * 0.05f, 1e-5f) << "93 is step five";
	sample->setParam("integer", {15});
	EXPECT_TRUE(sample.render().wasIdentity);
}

namespace {

/*! The mask of the AEGrip test, from the upper left corner (10, 10) to (40, 30). */
void setSquare(const Sample& sample)
{
	const std::vector<Point2D> corners{{10, 18}, {40, 18}, {40, 38}, {10, 38}};
	sample->setStringParam("path", PathData::fromLocations(corners, true).toText());
}

}  // namespace

TEST(AEPathMaster, IsSound) { expectSoundExample(BUNDLE_AEPATHMASTERNATIVE, false, setSquare); }

TEST(AEPathMaster, IsSoundWithoutAPath) { expectSoundExample(BUNDLE_AEPATHMASTERNATIVE); }

TEST(AEPathMaster, FillsItsPathUnderThePicture)
{
	const Sample sample(BUNDLE_AEPATHMASTERNATIVE, plain({}));
	setSquare(sample);
	sample->setParam("featherX", {0});
	sample->setParam("featherY", {0});
	const RenderResult frame = sample.render();
	EXPECT_LT(worst(at(frame, 20, 20), {1, 0, 0, 1}), 1e-5f);
	EXPECT_EQ(at(frame, 3, 3)[3], 0);
	RenderRequest half;
	half.renderScale = {0.5, 0.5};
	EXPECT_LT(worst(at(sample.render(half), 10, 10, kHeight / 2), {1, 0, 0, 1}), 1e-5f);
	EXPECT_EQ(at(sample.render(half), 22, 10, kHeight / 2)[3], 0);
	sample->setParam("invert", {1});
	const RenderResult inverse = sample.render();
	EXPECT_EQ(at(inverse, 20, 20)[3], 0);
	EXPECT_LT(worst(at(inverse, 3, 3), {1, 0, 0, 1}), 1e-5f);
	sample->setParam("invert", {0});
	sample->setParam("featherX", {10});
	const RenderResult soft = sample.render();
	EXPECT_NEAR(at(soft, 9, 20)[3], 0.45f, 0.01f);
	EXPECT_NEAR(at(soft, 10, 20)[3], 0.55f, 0.01f);
}

TEST(AEPathMaster, StartsAPathThatTheViewerEdits)
{
	const Sample sample(BUNDLE_AEPATHMASTERNATIVE);
	static_cast<void>(sample.render());
	sample.press("newPath");
	PathData path;
	ASSERT_TRUE(PathData::fromText(sample->param("path")->stringValueAt(0), path).ok());
	ASSERT_EQ(path.vertices().size(), 4u);
	EXPECT_EQ(path.vertices()[0].location, (Point2D{16, 12}));
	ASSERT_TRUE(sample->hasOverlay());
	EXPECT_EQ(sample->overlayDraw(), kOfxStatOK);
	EXPECT_FALSE(sample->drawCalls().empty());
	EXPECT_EQ(sample->overlayPenDown({16, 12}), kOfxStatOK);
	sample->overlayPenMotion({10, 6});
	sample->overlayPenUp({10, 6});
	ASSERT_TRUE(PathData::fromText(sample->param("path")->stringValueAt(0), path).ok());
	EXPECT_EQ(path.vertices()[0].location, (Point2D{10, 6}));
}

TEST(AEPathMaster, TheViewerDrawsAPathFromNothing)
{
	const Sample sample(BUNDLE_AEPATHMASTERNATIVE);
	static_cast<void>(sample.render());
	for (const Point2D& corner : {Point2D{10, 10}, {50, 10}, {50, 40}, {10, 10}}) {
		EXPECT_EQ(sample->overlayPenDown(corner), kOfxStatOK);
		sample->overlayPenUp(corner);
	}
	PathData path;
	ASSERT_TRUE(PathData::fromText(sample->param("path")->stringValueAt(0), path).ok());
	EXPECT_TRUE(path.closed());
	EXPECT_EQ(path.vertices().size(), 3u);
}

TEST(AEPathMaster, KeepsItsCountInTheProject)
{
	const Sample sample(BUNDLE_AEPATHMASTERNATIVE);
	const auto saved = [&sample] {
		sample->prepareToSave();
		return sample->param("ofxgrip_state")->stringValueAt(0);
	};
	const std::string before = saved();
	sample.change("color", {0, 1, 0});
	const std::string once = saved();
	EXPECT_NE(once, before);
	sample.change("color", {0, 0, 1});
	EXPECT_NE(saved(), once);
}

TEST(AEPortable, IsSound) { expectSoundExample(BUNDLE_AEPORTABLENATIVE); }

TEST(AEPortable, AveragesTheChannelsAndNamesItsHost)
{
	const Sample sample(BUNDLE_AEPORTABLENATIVE, plain({0.2f, 0.4f, 0.6f, 1}));
	sample->setParam("mix", {100});
	expectColor(sample, {0.4f, 0.4f, 0.4f, 1});
	sample->setParam("mix", {200});
	expectColor(sample, {0.6f, 0.4f, 0.2f, 1});
	sample.press("whichHost");
	ASSERT_FALSE(sample->messages().empty());
	EXPECT_NE(sample->messages().back().find("This is "), std::string::npos);
	EXPECT_EQ(sample->messages().back().find("This is ."), std::string::npos) << "the host has a name";
}

TEST(AEResizer, IsSound) { expectSoundExample(BUNDLE_AERESIZERNATIVE); }

TEST(AEResizer, AddsABorderAtEveryResolution)
{
	const Sample sample(BUNDLE_AERESIZERNATIVE);
	sample->setParam("border", {8});
	RenderRequest request;
	request.window = {-8, -8, kWidth + 8, kHeight + 8};
	const RenderResult full = sample.render(request);
	RectD region;
	ASSERT_EQ(sample->regionOfDefinition(0, {1, 1}, region), kOfxStatOK);
	EXPECT_EQ(region, (RectD{-8, -8, kWidth + 8, kHeight + 8}));
	EXPECT_LT(worst(at(full, -3, 20), {0.5f, 1, 1, 1}), 1e-5f);
	EXPECT_LT(worst(at(full, 70, 54), {0.5f, 1, 1, 1}), 1e-5f);
	EXPECT_LT(worst(at(full, 20, 20), premultiplied(gradient(20.5, 20.5))), 1e-5f);
	RenderRequest half;
	half.renderScale = {0.5, 0.5};
	static_cast<void>(sample.render(half));
	ASSERT_EQ(sample->regionOfDefinition(0, {0.5, 0.5}, region), kOfxStatOK);
	EXPECT_EQ(toPixels(region, {0.5, 0.5}, 1), (RectI{-4, -4, kWidth / 2 + 4, kHeight / 2 + 4}));
	sample->setParam("scales", {0});
	ASSERT_EQ(sample->regionOfDefinition(0, {0.5, 0.5}, region), kOfxStatOK);
	EXPECT_EQ(toPixels(region, {0.5, 0.5}, 1), (RectI{-8, -8, kWidth / 2 + 8, kHeight / 2 + 8}));
}

TEST(AEResizer, ItsBorderTakesTheColorOfALight)
{
	const Sample sample(BUNDLE_AERESIZERNATIVE);
	sample->setParam("border", {8});
	sample->setParam("lit", {1});
	RenderRequest request;
	request.window = {-8, -8, kWidth + 8, kHeight + 8};
	EXPECT_LT(worst(at(sample.render(request), -3, 20), {0.5f, 1, 1, 1}), 1e-5f) << "no light is on";
	sample->setParam("light1Kind", {2});
	sample->setParam("light1Color", {1, 0, 0});
	EXPECT_LT(worst(at(sample.render(request), -3, 20), {1, 0, 0, 1}), 1e-5f);
}

TEST(AEResizer, AProjectOfVersionOneKeepsItsBorder)
{
	const Sample sample(BUNDLE_AERESIZERNATIVE);
	EXPECT_EQ(sample.number("scales"), 1);
	const std::string state = encodeInstanceState({{std::string(Versioning::kPersistenceKey), Versioning::encode({1, {1, 0, 0}})}});
	const std::unique_ptr<Instance> old = sample.port().host().createInstance(kOfxImageEffectContextFilter, project(), {}, [&](minihost::ParamSet& set) { set.find("ofxgrip_state")->setStringValue(state); });
	ASSERT_NE(old, nullptr);
	EXPECT_EQ(old->param("scales")->numericValueAt(0).front(), 0);
}

TEST(AENoise, IsSound) { expectSoundExample(BUNDLE_AENOISENATIVE); }

TEST(AENoise, DrawsAFrameTheSameEachTimeAndTheNextOneAnew)
{
	const Sample sample(BUNDLE_AENOISENATIVE, plain({0.2f, 0.2f, 0.2f, 1}));
	sample->setParam("amount", {100});
	const RenderResult first = sample.render();
	EXPECT_EQ(difference(first, sample.render()), 0);
	RenderRequest next;
	next.time = 1;
	EXPECT_GT(difference(first, sample.render(next)), 0.5f);
	EXPECT_EQ(sample->clipPreferences(), kOfxStatOK);
	EXPECT_TRUE(sample->frameVarying());
	double sum = 0;
	for (int y = 0; y < kHeight; ++y) {
		for (int x = 0; x < kWidth; ++x) {
			sum += at(first, x, y)[0] - 0.2;
			ASSERT_EQ(at(first, x, y)[0], at(first, x, y)[2]);
		}
	}
	EXPECT_NEAR(sum / (kWidth * kHeight), 0.5, 0.03);
}

TEST(AEShifter, IsSound)
{
	expectSoundExample(BUNDLE_AESHIFTERNATIVE, true, [](const Sample& sample) { sample->setParam("offset", {42.25, 18.5}); });
}

TEST(AEShifter, BlendsACopyThatMoved)
{
	const Sample sample(BUNDLE_AESHIFTERNATIVE);
	EXPECT_NEAR(sample.number("offset", 0), 6.4, 1e-6) << "a tenth from the left";
	EXPECT_NEAR(sample.number("offset", 1), 43.2, 1e-6) << "a tenth from the top";
	// The center moves 10 to the right and 6 down.
	sample->setParam("offset", {kWidth / 2.0 + 10, kHeight / 2.0 - 6});
	sample->setParam("opacity", {1});
	const RenderResult moved = sample.render();
	EXPECT_LT(worst(at(moved, 30, 20), premultiplied(gradient(20.5, 14.5))), 1e-5f);
	EXPECT_EQ(at(moved, 4, 20)[3], 0);
	EXPECT_LT(worst(at(sample.renderPart({25, 18, 40, 33}), 30, 20), premultiplied(gradient(20.5, 14.5))), 1e-5f);
	sample->setParam("opacity", {0.5});
	const Color still = premultiplied(gradient(30.5, 20.5));
	const Color copy = premultiplied(gradient(20.5, 14.5));
	Color mean{};
	for (std::size_t c = 0; c < 4; ++c) {
		mean[c] = (still[c] + copy[c]) / 2;
	}
	EXPECT_LT(worst(at(sample.render(), 30, 20), mean), 1e-5f);
	sample->setParam("opacity", {0});
	EXPECT_LT(worst(at(sample.render(), 30, 20), still), 1e-5f);
}

TEST(AEShifter, TheUserDragsThePoint)
{
	const Sample sample(BUNDLE_AESHIFTERNATIVE);
	sample->setParam("offset", {20, 20});
	EXPECT_EQ(sample->overlayDraw(), kOfxStatOK);
	EXPECT_EQ(sample->overlayPenDown({20, 20}), kOfxStatOK);
	sample->overlayPenMotion({30, 25});
	sample->overlayPenUp({30, 25});
	EXPECT_EQ(sample->param("offset")->numericValueAt(0), (std::vector<double>{30, 25}));
}

TEST(AETransformer, IsSound) { expectSoundExample(BUNDLE_AETRANSFORMERNATIVE); }

TEST(AETransformer, SubtractsTheSecondClipInTheMiddle)
{
	const Sample sample(BUNDLE_AETRANSFORMERNATIVE, plain({0.8f, 0.8f, 0.8f, 1}));
	sample->setInput("Layer", image(plain({0.3f, 0.9f, 0, 1}), {}, false, 20, 10));
	sample->setParam("colorBlend", {0});
	const RenderResult frame = sample.render();
	const Color over{0.5f, 0.1f, 0.8f, 1};
	const Color under{0.8f, 0.8f, 0.8f, 1};
	EXPECT_LT(worst(at(frame, 30, 24), over), 1e-5f);
	EXPECT_LT(worst(at(frame, 10, 24), under), 1e-5f);
	EXPECT_LT(worst(at(frame, 30, 10), under), 1e-5f);
	EXPECT_LT(worst(at(frame, 22, 19), over), 1e-5f) << "its corners are at (22, 19) and (42, 29)";
	EXPECT_LT(worst(at(frame, 41, 28), over), 1e-5f);
	EXPECT_LT(worst(at(frame, 21, 19), under), 1e-5f);
	EXPECT_LT(worst(at(frame, 42, 28), under), 1e-5f);

	std::map<std::string, RectD> regions;
	ASSERT_EQ(sample->regionsOfInterest(0, {1, 1}, {25, 20, 40, 30}, regions), kOfxStatOK);
	EXPECT_EQ(regions["Source"], (RectD{25, 20, 40, 30}));
	EXPECT_EQ(regions["Layer"], (RectD{2, 0, 19, 12}));
	RectD region;
	static_cast<void>(sample->regionOfDefinition(0, {1, 1}, region));
	EXPECT_EQ(region, (RectD{0, 0, kWidth, kHeight}));
}

TEST(AETransformer, AnOddRemainderGoesToTheRightAndTheBottom)
{
	const Sample sample(BUNDLE_AETRANSFORMERNATIVE, plain({0.8f, 0.8f, 0.8f, 1}));
	sample->setInput("Layer", image(plain({0.3f, 0.9f, 0, 1}), {}, false, 21, 11));
	sample->setParam("colorBlend", {0});
	const RenderResult frame = sample.render();
	EXPECT_NEAR(at(frame, 21, 18)[0], 0.5f, 1e-5f);
	EXPECT_NEAR(at(frame, 41, 28)[0], 0.5f, 1e-5f);
	EXPECT_NEAR(at(frame, 20, 18)[0], 0.8f, 1e-5f);
	EXPECT_NEAR(at(frame, 42, 28)[0], 0.8f, 1e-5f);
	EXPECT_NEAR(at(frame, 30, 17)[0], 0.8f, 1e-5f);
	EXPECT_NEAR(at(frame, 30, 29)[0], 0.8f, 1e-5f);
}

TEST(AEInvertProcAmp, IsSound)
{
	expectSoundExample(BUNDLE_AEINVERTPROCAMPNATIVE, true, [](const Sample& sample) {
		sample->setParam("hue", {40});
		sample->setParam("saturation", {120});
		sample->setParam("contrast", {90});
	});
}

TEST(AEInvertProcAmp, InvertsAndGrades)
{
	const Sample sample(BUNDLE_AEINVERTPROCAMPNATIVE);
	onEveryPath(kDepths, [&](const RenderRequest& request) {
		const double down = 1 / request.renderScale.x;
		const Color in = gradient(10.5 * down, 12.5 * down);
		EXPECT_LT(worst(at(sample.render(request), 10, 12, scaled(kHeight, request.renderScale.y)), premultiplied({1 - in[0], 1 - in[1], 1 - in[2], in[3]})), std::max(tolerance(request.depth), 1e-4f));
	});
	sample->setParam("saturation", {0});
	sample->setParam("brightness", {10});
	const Color in = gradient(20.5, 20.5);
	const float luma = 1 - (0.299f * in[0] + 0.587f * in[1] + 0.114f * in[2]) + 0.1f;
	EXPECT_LT(worst(at(sample.render(), 20, 20), premultiplied({luma, luma, luma, in[3]})), 1e-4f);
}

TEST(AECircleUI, IsSound)
{
	expectSoundExample(BUNDLE_AECIRCLEUINATIVE, false, [](const Sample& sample) {
		sample->setParam("radiusX", {20});
		sample->setParam("radiusY", {10});
	});
}

TEST(AECircleUI, FillsAnEllipseThatItsHandlesResize)
{
	const Sample sample(BUNDLE_AECIRCLEUINATIVE, plain({1, 1, 1, 1}));
	EXPECT_EQ(sample->param("center")->numericValueAt(0), (std::vector<double>{32, 24})) << "the middle of the picture";
	sample->setParam("radiusX", {20});
	sample->setParam("radiusY", {10});
	const RenderResult frame = sample.render();
	EXPECT_LT(worst(at(frame, 48, 24), {0, 1, 0, 1}), 1e-5f);
	EXPECT_LT(worst(at(frame, 32, 36), {1, 1, 1, 1}), 1e-5f);
	RenderRequest half;
	half.renderScale = {0.5, 0.5};
	EXPECT_LT(worst(at(sample.render(half), 24, 12, kHeight / 2), {0, 1, 0, 1}), 1e-5f);
	EXPECT_LT(worst(at(sample.render(half), 16, 18, kHeight / 2), {1, 1, 1, 1}), 1e-5f);

	ASSERT_TRUE(sample->hasOverlay());
	EXPECT_EQ(sample->overlayDraw(), kOfxStatOK);
	EXPECT_FALSE(sample->drawCalls().empty());
	EXPECT_EQ(sample->overlayPenDown({52, 24}), kOfxStatOK);
	sample->overlayPenMotion({40, 24});
	sample->overlayPenUp({40, 24});
	EXPECT_NEAR(sample.number("radiusX"), 8, 1e-6);
	EXPECT_NEAR(sample.number("radiusY"), 10, 1e-6);
	EXPECT_EQ(sample->overlayPenDown({32, 34}), kOfxStatOK);
	sample->overlayPenMotion({32, 44});
	sample->overlayPenUp({32, 44});
	EXPECT_NEAR(sample.number("radiusY"), 20, 1e-6);
	sample->setParam("radiusX", {30});
	EXPECT_EQ(sample->overlayPenDown({32, 24}), kOfxStatOK);
	sample->overlayPenMotion({30, 20});
	sample->overlayPenUp({30, 20});
	EXPECT_EQ(sample->param("center")->numericValueAt(0), (std::vector<double>{30, 20}));
	sample->setParam("radiusX", {0});
	EXPECT_TRUE(sample.render().wasIdentity);
}

TEST(AEHistoGrid, IsSound) { expectSoundExample(BUNDLE_AEHISTOGRIDNATIVE); }

TEST(AEHistoGrid, AveragesEachCellAndShowsTheFrameItMeasured)
{
	const Sample sample(BUNDLE_AEHISTOGRIDNATIVE);
	const RenderResult frame = sample.render();
	const auto red = [&frame](int x, int y) { return at(frame, x, y)[0] / at(frame, x, y)[3]; };
	EXPECT_NEAR(red(1, 1), 3 / 64.0, 1e-4) << "the first six columns";
	EXPECT_NEAR(red(0, 1), red(5, 1), 1e-6);

	RenderRequest request;
	const std::shared_ptr<ImageBuffer> source = image(gradient, request);
	const cell_grid::CellGrid grid = cell_grid::measure(source->view(), source->desc().bounds);
	cell_grid::GridView view;
	view.setSize({cell_grid::kSide, cell_grid::kSide});
	view.setGrid(grid);
	RecordingDrawKit kit;
	view.draw(kit);
	ASSERT_EQ(kit.count("rect"), 100u);
	EXPECT_NEAR(grid.cell(0, 0).r, 3 / 64.0, 1e-3);
	EXPECT_NEAR(grid.cell(9, 0).r, red(63, 1), 1e-3);
	EXPECT_LT(grid.cell(0, 0).g, grid.cell(0, 9).g) << "the first row is the top";
}

TEST(AEColorBox, IsSound)
{
	expectSoundExample(BUNDLE_AECOLORBOXNATIVE, false, [](const Sample& sample) { sample->setParam("color", {0.9, 0.3, 0.1}); });
}

TEST(AEColorBox, TintsWithTheColorUnderTheDrag)
{
	color_box::PickerBox box;
	box.setSize({color_box::kSide, color_box::kSide});
	RGB picked;
	int edits = 0;
	bool open = false;
	box.onBegin = [&open] { open = true; };
	box.onEdit = [&](const RGB& color) { picked = color; ++edits; };
	box.onEnd = [&open] { open = false; };
	ViewMouse mouse;
	mouse.position = {10, 140};
	box.mouseDown(mouse);
	EXPECT_TRUE(open);
	mouse.position = {75, -20};
	box.mouseDragged(mouse);
	box.mouseUp(mouse);
	EXPECT_FALSE(open);
	EXPECT_EQ(edits, 3);
	RecordingDrawKit kit;
	box.draw(kit);
	EXPECT_EQ(kit.count("rect"), 1u);
	EXPECT_EQ(kit.count("ellipse"), 1u);

	const Sample sample(BUNDLE_AECOLORBOXNATIVE, plain({0, 0, 0, 1}));
	sample->setParam("color", {picked.r, picked.g, picked.b});
	expectColor(sample, {0.25f, 0.25f, 0.5f, 1}, 1e-2f);
}

TEST(AESupervisor, IsSound) { expectSoundExample(BUNDLE_AESUPERVISORNATIVE); }

TEST(AESupervisor, ChangesItsMenuAndHidesWhatTheBasicModeLacks)
{
	const Sample sample(BUNDLE_AESUPERVISORNATIVE, plain({1, 1, 1, 0.5f}));
	EXPECT_TRUE(sample.hidden("color"));
	EXPECT_TRUE(sample.hidden("amount"));
	EXPECT_TRUE(sample.hidden("setAmount"));
	EXPECT_TRUE(sample.hidden("advancedFlavor"));
	EXPECT_FALSE(sample.hidden("basicFlavor"));
	const auto entries = [&sample](const char* name) { return sample->param(name)->props().getStrings(kOfxParamPropChoiceOption); };
	EXPECT_EQ(entries("basicFlavor"), (std::vector<std::string>{"Chocolate", "Strawberry", "Sherbet"}));
	EXPECT_EQ(entries("advancedFlavor"), (std::vector<std::string>{"Pistachio", "Blueberry", "Licorice", "Lemon"}));
	sample.change("basicFlavor", {2});
	expectColor(sample, {1, 0.825f, 0.65f, 1}, 4e-3f);
	sample->setParam("advancedFlavor", {3});
	sample.change("mode", {1});
	EXPECT_FALSE(sample.hidden("color"));
	EXPECT_FALSE(sample.hidden("setAmount"));
	EXPECT_TRUE(sample.hidden("basicFlavor"));
	EXPECT_FALSE(sample.hidden("advancedFlavor"));
	EXPECT_EQ(sample.number("advancedFlavor"), 0) << "a mode starts at its first flavor";
	expectColor(sample, {0.8f, 0.9f, 0.725f, 1}, 4e-3f);
	EXPECT_EQ(sample.number("amount"), 28);
	sample.press("setAmount");
	EXPECT_EQ(sample.number("amount"), 50);
}

TEST(AEColorGrid, IsSound) { expectSoundExample(BUNDLE_AECOLORGRIDNATIVE); }

TEST(AEColorGrid, TintsEachPartWithItsOwnColor)
{
	const Sample sample(BUNDLE_AECOLORGRIDNATIVE, plain({0, 0, 0, 1}));
	const RenderResult before = sample.render();
	EXPECT_LT(worst(at(before, 4, 4), {0, 0.5f, 0.5f, 1}), 1e-5f);
	EXPECT_LT(worst(at(before, 60, 4), {0.125f, 0.375f, 0.5f, 1}), 1e-5f) << "the cells go row by row";
	sample->setParam("cell1", {1, 0, 0.2});
	const RenderResult after = sample.render();
	EXPECT_LT(worst(at(after, 4, 4), {0.5f, 0, 0.1f, 1}), 1e-5f);
	EXPECT_LT(worst(at(after, 60, 44), at(before, 60, 44)), 1e-6f);
}

TEST(AESmartyPants, IsSound)
{
	for (const double channel : {0.0, 5.0, 11.0, 12.0}) {
		SCOPED_TRACE(channel);
		expectSoundExample(BUNDLE_AESMARTYPANTSNATIVE, false, [channel](const Sample& sample) { sample->setParam("channel", {channel}); }, 2);
	}
}

TEST(AESmartyPants, InvertsTheChannelOfItsMenu)
{
	const Sample sample(BUNDLE_AESMARTYPANTSNATIVE, plain({0.2f, 0.4f, 0.6f, 0.5f}));
	const auto choose = [&](int row) { sample->setParam("channel", {static_cast<double>(row)}); };
	expectColor(sample, {0.8f, 0.6f, 0.4f, 0.5f});
	choose(2);
	expectColor(sample, {0.2f, 0.6f, 0.6f, 0.5f});
	choose(6);
	expectColor(sample, {0.4f, 0.6f, 0.8f, 0.5f});
	choose(4);
	expectColor(sample, {0.8f, 0.4f, 0.6f, 0.5f});
	choose(9);
	const float luma = 0.299f * 0.2f + 0.587f * 0.4f + 0.114f * 0.6f;
	const float shift = 1 - 2 * luma;
	expectColor(sample, {0.2f + shift, 0.4f + shift, 0.6f + shift, 0.5f}, 1e-2f);
	sample->setParam("blend", {1});
	expectColor(sample, {0.2f, 0.4f, 0.6f, 0.5f});
}

TEST(AESmartyPants, ShowsTheColorUnderAnInvertedAlpha)
{
	Sample sample(BUNDLE_AESMARTYPANTSNATIVE, plain({0.2f, 0.4f, 0.6f, 0}));
	sample.straight = true;
	sample->setParam("channel", {12});
	expectColor(sample, {0.2f, 0.4f, 0.6f, 1});
}
