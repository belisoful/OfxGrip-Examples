// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Renders the adapter port and the native port of each FxGrip example, and compares them with each
// other and with what the example computes.
#include "PortSupport.hpp"

#include "../FxGrip/FxGradientCheckerboard/GradientWindow.hpp"
#include "../FxGrip/FxSimpleColorCorrector/HueSaturation.hpp"

#include <ofxgrip/core/TextImage.hpp>
#include <ofxgrip/core/ColorGamut.hpp>

#include <cstdlib>
#include <iostream>

using namespace ports;

namespace {

constexpr int kWidth = 64;
constexpr int kHeight = 48;
const std::vector<BitDepth> kEveryDepth{BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};

Project project()
{
	Project p;
	p.width = kWidth;
	p.height = kHeight;
	p.lastFrame = 48;
	return p;
}

float step(BitDepth depth)
{
	return depth == BitDepth::UInt8 ? 1.0f / 255 : depth == BitDepth::UInt16 ? 1.0f / 65535 : depth == BitDepth::Half ? 1.0f / 512 : 2e-5f;
}

constexpr const char* kAdapterColorSpace = "ofxgrip_colorspace";
constexpr const char* kNativeColorSpace = "colorSpace";

/*! The controls without the Color Space menu, whose name each layer sets. */
std::vector<std::string> sharedControls(const Port& port)
{
	std::vector<std::string> lines = port.controls();
	std::erase_if(lines, [](const std::string& line) { return line.starts_with(kAdapterColorSpace) || line.starts_with(kNativeColorSpace); });
	return lines;
}

void setVariable(const char* name, const std::string& value)
{
#if defined(_WIN32)
	_putenv_s(name, value.c_str());
#else
	setenv(name, value.c_str(), 1);
#endif
}

void clearVariable(const char* name)
{
#if defined(_WIN32)
	_putenv_s(name, "");
#else
	unsetenv(name);
#endif
}

}  // namespace

TEST(FxBrightness, BothPortsOfferTheSameControls)
{
	const Port adapter(BUNDLE_FXBRIGHTNESSADAPTER, kOfxImageEffectContextFilter, project());
	const Port native(BUNDLE_FXBRIGHTNESSNATIVE, kOfxImageEffectContextFilter, project());
	EXPECT_EQ(sharedControls(adapter), sharedControls(native));
	EXPECT_EQ(sharedControls(native), std::vector<std::string>{"brightness OfxParamTypeDouble \"Brightness\" in \"\" | 1.000000 | 0.000000 | 100.000000 | 0.000000 | 5.000000 | 0.100000"});
	EXPECT_NE(adapter->param(kAdapterColorSpace), nullptr);
	EXPECT_NE(native->param(kNativeColorSpace), nullptr);
}

TEST(FxBrightness, BothPortsMultiplyTheColorAndKeepTheAlpha)
{
	const Port adapter(BUNDLE_FXBRIGHTNESSADAPTER, kOfxImageEffectContextFilter, project());
	const Port native(BUNDLE_FXBRIGHTNESSNATIVE, kOfxImageEffectContextFilter, project());
	constexpr float kGain = 1.8f;
	ApiCount count;
	onEveryPath(kEveryDepth, [&](const RenderRequest& request) {
		const int width = static_cast<int>(kWidth * request.renderScale.x);
		const int height = static_cast<int>(kHeight * request.renderScale.y);
		const auto source = paint(width, height, request, [&](int x, int y) { return testColor(x, y, width, height); });
		for (const Port* port : {&adapter, &native}) {
			(*port)->setInput("Source", source);
			(*port)->setParam("brightness", {kGain});
		}
		const RenderResult n = sameOnBoth(adapter, native, request, count);
		ASSERT_TRUE(n.ok());
		float most = 0;
		for (int y = 0; y < height; ++y) {
			for (int x = 0; x < width; ++x) {
				for (std::size_t c = 0; c < 4; ++c) {
					const float in = value(*source, x, y, c);
					const float wanted = c == 3 ? in : request.depth == BitDepth::UInt8 || request.depth == BitDepth::UInt16 ? std::min(1.0f, in * kGain) : in * kGain;
					most = std::max(most, std::abs(value(n.image, x, y, c) - wanted));
				}
			}
		}
		EXPECT_LE(most, step(request.depth));
	});
}

TEST(FxBrightness, BothPortsMultiplyLinearLightOnceTheColorSpaceIsKnown)
{
	const Port adapter(BUNDLE_FXBRIGHTNESSADAPTER, kOfxImageEffectContextFilter, project());
	const Port native(BUNDLE_FXBRIGHTNESSNATIVE, kOfxImageEffectContextFilter, project());
	constexpr float kGain = 1.8f;
	const auto source = paint(kWidth, kHeight, BitDepth::Float, [](int x, int y) { return testColor(x, y, kWidth, kHeight); });
	for (const Port* port : {&adapter, &native}) {
		(*port)->setInput("Source", source);
		(*port)->setParam("brightness", {kGain});
	}
	// The first entry after Automatic is sRGB.
	adapter->setParam(kAdapterColorSpace, {1});
	native->setParam(kNativeColorSpace, {1});
	ApiCount count;
	for (const GpuApi api : {GpuApi::None, GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
		RenderRequest request;
		request.gpu = api;
		request.depth = BitDepth::Float;
		SCOPED_TRACE(std::string(toString(api)));
		const RenderResult n = sameOnBoth(adapter, native, request, count);
		ASSERT_TRUE(n.ok());
		float most = 0;
		for (int y = 0; y < kHeight; ++y) {
			for (int x = 0; x < kWidth; ++x) {
				const float alpha = value(*source, x, y, 3);
				for (std::size_t c = 0; c < 3; ++c) {
					const double light = toLinear(ColorTransfer::Srgb, value(*source, x, y, c) / alpha) * kGain;
					const float wanted = static_cast<float>(fromLinear(ColorTransfer::Srgb, light)) * alpha;
					most = std::max(most, std::abs(value(n.image, x, y, c) - wanted));
				}
				most = std::max(most, std::abs(value(n.image, x, y, 3) - alpha));
			}
		}
		EXPECT_LE(most, 1e-4f);
	}
}

TEST(FxTemporalBlur, BothPortsAddThreeFrames)
{
	const Port adapter(BUNDLE_FXTEMPORALBLURADAPTER, kOfxImageEffectContextFilter, project());
	const Port native(BUNDLE_FXTEMPORALBLURNATIVE, kOfxImageEffectContextFilter, project());
	EXPECT_EQ(sharedControls(adapter), sharedControls(native));
	constexpr int kApart = 3;
	constexpr Color kNow{0.6f, 0, 0, 1};
	constexpr Color kNext{0, 0.6f, 0, 1};
	constexpr Color kPrevious{0, 0, 0.6f, 1};
	ApiCount count;
	onEveryPath({BitDepth::Float}, [&](const RenderRequest& base) {
		RenderRequest request = base;
		request.time = 10;
		const int width = static_cast<int>(kWidth * request.renderScale.x);
		const int height = static_cast<int>(kHeight * request.renderScale.y);
		const auto flat = [&](const Color& color) { return paint(width, height, request, [&](int, int) { return color; }); };
		for (const Port* port : {&adapter, &native}) {
			(*port)->setInput("Source", flat(kNow));
			(*port)->setInputAt("Source", 10 + kApart, flat(kNext));
			(*port)->setInputAt("Source", 10 - kApart, flat(kPrevious));
			(*port)->setParam("timeWidth", {kApart});
			std::map<std::string, std::vector<FrameRange>> frames;
			EXPECT_EQ((*port)->framesNeeded(10, frames), kOfxStatOK);
			EXPECT_EQ(frames["Source"].size(), 3u);
		}
		const RenderResult n = sameOnBoth(adapter, native, request, count);
		ASSERT_TRUE(n.ok());
		// Each further frame counts by the alpha still open: all of it, two thirds, and one third.
		EXPECT_NEAR(value(n.image, 5, 5, 0), 0.2f, 1e-5f);
		EXPECT_NEAR(value(n.image, 5, 5, 1), 0.2f * 2 / 3, 1e-5f);
		EXPECT_NEAR(value(n.image, 5, 5, 2), 0.2f / 3, 1e-5f);
		EXPECT_NEAR(value(n.image, 5, 5, 3), 1, 1e-5f);
	});
}

TEST(FxPictureInPicture, BothPortsPlaceTheSecondImage)
{
	const Port adapter(BUNDLE_FXPICTUREINPICTUREADAPTER, kOfxImageEffectContextFilter, project());
	const Port native(BUNDLE_FXPICTUREINPICTURENATIVE, kOfxImageEffectContextFilter, project());
	EXPECT_EQ(sharedControls(adapter), sharedControls(native));
	ApiCount count;
	onEveryPath({BitDepth::UInt8, BitDepth::Float}, [&](const RenderRequest& request) {
		const double scale = request.renderScale.x;
		const int width = static_cast<int>(kWidth * scale);
		const int height = static_cast<int>(kHeight * scale);
		const auto source = paint(width, height, request, [&](int x, int y) { return testColor(x, y, width, height); });
		const auto picture = paint(width, height, request, [](int, int) { return Color{0.5f, 0, 0, 0.5f}; });
		for (const Port* port : {&adapter, &native}) {
			(*port)->setInput("Source", source);
			(*port)->setInput("picture", picture);
			// A quarter of 64 by 48 around (32, 24) covers 24 to 40 and 18 to 30.
			(*port)->setParam("location", {32, 24});
			(*port)->setParam("scale", {0.25});
		}
		const RenderResult n = sameOnBoth(adapter, native, request, count);
		ASSERT_TRUE(n.ok());
		float most = 0;
		for (int y = 0; y < height; ++y) {
			for (int x = 0; x < width; ++x) {
				const double u = (x + 0.5) / scale;
				const double v = (y + 0.5) / scale;
				const bool covered = u > 24 && u < 40 && v > 18 && v < 30;
				for (std::size_t c = 0; c < 4; ++c) {
					const float over = covered ? value(*picture, 0, 0, c) : 0;
					const float open = covered ? 1 - value(*picture, 0, 0, 3) : 1;
					most = std::max(most, std::abs(value(n.image, x, y, c) - (over + value(*source, x, y, c) * open)));
				}
			}
		}
		EXPECT_LE(most, step(request.depth));
	});
	// Without the second image, both show the source.
	const auto source = paint(kWidth, kHeight, BitDepth::Float, [](int x, int y) { return testColor(x, y, kWidth, kHeight); });
	for (const Port* port : {&adapter, &native}) {
		(*port)->setInput("Source", source);
		(*port)->disconnect("picture");
	}
	const RenderResult n = sameOnBoth(adapter, native, {}, count);
	for (std::size_t c = 0; c < 4; ++c) {
		EXPECT_NEAR(value(n.image, 32, 24, c), value(*source, 32, 24, c), 1e-5f);
	}
}

TEST(FxShape, BothPortsDrawTheShapesAndGrowTheOutput)
{
	const Port adapter(BUNDLE_FXSHAPEADAPTER, kOfxImageEffectContextFilter, project());
	const Port native(BUNDLE_FXSHAPENATIVE, kOfxImageEffectContextFilter, project());
	EXPECT_EQ(sharedControls(adapter), sharedControls(native));
	for (const Port* port : {&adapter, &native}) {
		EXPECT_EQ((*port)->param("lowerLeft")->numericValueAt(0), (std::vector<double>{kWidth * 0.25, kHeight * 0.25}));
		EXPECT_EQ((*port)->param("circleCenter")->numericValueAt(0), (std::vector<double>{kWidth * 0.75, kHeight * 0.75}));
	}
	ApiCount count;
	onEveryPath({BitDepth::UInt8, BitDepth::Float}, [&](const RenderRequest& base) {
		RenderRequest request = base;
		const double scale = request.renderScale.x;
		request.window = RectI{0, 0, static_cast<int>(70 * scale), static_cast<int>(50 * scale)};
		const int width = static_cast<int>(kWidth * scale);
		const int height = static_cast<int>(kHeight * scale);
		const auto source = paint(width, height, request, [&](int x, int y) { return testColor(x, y, width, height); });
		for (const Port* port : {&adapter, &native}) {
			(*port)->setInput("Source", source);
			(*port)->setParam("lowerLeft", {8, 8});
			(*port)->setParam("upperRight", {24, 20});
			(*port)->setParam("circleCenter", {60, 40});
			(*port)->setParam("circleRadius", {10});
			RectD region;
			EXPECT_EQ((*port)->regionOfDefinition(0, request.renderScale, region), kOfxStatOK);
			EXPECT_EQ(region, (RectD{0, 0, 70, 50}));
		}
		const RenderResult n = sameOnBoth(adapter, native, request, count);
		ASSERT_TRUE(n.ok());
		const RectI bounds = n.image.desc().bounds;
		ASSERT_EQ(bounds, request.window);
		float most = 0;
		for (int y = bounds.y1; y < bounds.y2; ++y) {
			for (int x = bounds.x1; x < bounds.x2; ++x) {
				const double u = (x + 0.5) / scale;
				const double v = (y + 0.5) / scale;
				const double rim = std::hypot(u - 60, v - 40) - 10;
				if (std::abs(rim) < 1 / scale) {
					continue;
				}
				const bool drawn = (u > 8 && u < 24 && v > 8 && v < 20) || rim < 0;
				constexpr Color kOrange{1, 0.5f, 0, 1};
				for (std::size_t c = 0; c < 4; ++c) {
					const float under = x < width && y < height ? value(*source, x, y, c) : 0;
					most = std::max(most, std::abs(value(n.image, x, y, c) - (drawn ? kOrange[c] : under)));
				}
			}
		}
		EXPECT_LE(most, step(request.depth));
	});
}

TEST(FxShape, BothPortsMoveTheShapesInTheViewer)
{
	const Port adapter(BUNDLE_FXSHAPEADAPTER, kOfxImageEffectContextFilter, project());
	const Port native(BUNDLE_FXSHAPENATIVE, kOfxImageEffectContextFilter, project());
	for (const Port* port : {&adapter, &native}) {
		Instance& instance = *port->operator->();
		ASSERT_TRUE(instance.hasOverlay());
		instance.setParam("lowerLeft", {8, 8});
		instance.setParam("upperRight", {24, 20});
		instance.setParam("circleCenter", {48, 30});
		instance.setParam("circleRadius", {6});
		EXPECT_EQ(instance.overlayDraw(), kOfxStatOK);
		EXPECT_FALSE(instance.drawCalls().empty());
		EXPECT_EQ(instance.overlayPenDown({16, 14}), kOfxStatOK);
		instance.overlayPenMotion({19, 16});
		instance.overlayPenUp({19, 16});
		EXPECT_EQ(instance.param("lowerLeft")->numericValueAt(0), (std::vector<double>{11, 10}));
		EXPECT_EQ(instance.param("upperRight")->numericValueAt(0), (std::vector<double>{27, 22}));
		EXPECT_EQ(instance.overlayPenDown({48, 30}), kOfxStatOK);
		instance.overlayPenMotion({44, 31});
		instance.overlayPenUp({44, 31});
		EXPECT_EQ(instance.param("circleCenter")->numericValueAt(0), (std::vector<double>{44, 31}));
		EXPECT_EQ(instance.param("circleRadius")->numericValueAt(0), std::vector<double>{6});
	}
}

TEST(FxGradientCheckerboard, AColorPickedInTheEditorIsDrawn)
{
	std::string text;
	gradient_checkerboard::GradientWindow window;
	window.write = [&text](const std::string& value) {
		text = value;
		return Error::none();
	};
	GradientEditor& editor = window.editor();
	editor.setSize({360, 200});
	editor.mouseDown({.position = editor.stopPosition(0)});
	editor.mouseUp({.position = editor.stopPosition(0)});
	const RectD red = editor.sliderBounds(0);
	const Point2D most{red.x2, (red.y1 + red.y2) / 2};
	editor.mouseDown({.position = most});
	editor.mouseUp({.position = most});
	ASSERT_FALSE(text.empty());
	// An undo back to the default leaves an empty value.
	window.update("");
	EXPECT_EQ(editor.gradient().toText(), GradientData::blackToWhite().toText());
	window.update(text);
	EXPECT_EQ(editor.gradient().toText(), text);

	for (const char* bundle : {BUNDLE_FXGRADIENTCHECKERBOARDADAPTER, BUNDLE_FXGRADIENTCHECKERBOARDNATIVE}) {
		SCOPED_TRACE(bundle);
		const Port port(bundle, kOfxImageEffectContextGenerator, project());
		port->setParam("useGradient", {1});
		port->setParam("color1", {0, 0, 0, 1});
		port->setStringParam("gradient", text);
		port->setParam("checkerSize", {2});
		RenderRequest request;
		request.depth = BitDepth::Float;
		const RenderResult result = port->render(request);
		ASSERT_TRUE(result.ok());
		EXPECT_NEAR(value(result.image, 2, 0, 0), 1, 0.01);
		EXPECT_NEAR(value(result.image, 2, 0, 1), 0.02, 0.02);
	}
}

TEST(FxGradientCheckerboard, BothPortsDrawTheCells)
{
	const Port adapter(BUNDLE_FXGRADIENTCHECKERBOARDADAPTER, kOfxImageEffectContextGenerator, project());
	const Port native(BUNDLE_FXGRADIENTCHECKERBOARDNATIVE, kOfxImageEffectContextGenerator, project());
	std::vector<std::string> controls = sharedControls(native);
	std::erase_if(controls, [](const std::string& line) { return line.starts_with("extent"); });
	EXPECT_EQ(sharedControls(adapter), controls);

	for (const Port* port : {&adapter, &native}) {
		(*port)->setParam("checkerSize", {8});
		(*port)->setParam("color1", {1, 0.5, 0, 0.5});
		(*port)->setParam("color2", {0, 0.25, 1, 1});
	}
	ApiCount count;
	for (const bool ramp : {false, true}) {
		SCOPED_TRACE(ramp ? "gradient" : "color");
		for (const Port* port : {&adapter, &native}) {
			(*port)->setParam("useGradient", {ramp ? 1.0 : 0.0});
			(*port)->instanceChanged("useGradient");
			EXPECT_EQ((*port)->param("color2")->props().getInt(kOfxParamPropEnabled, -1), ramp ? 0 : 1);
			EXPECT_EQ((*port)->param("gradient")->props().getInt(kOfxParamPropEnabled, -1), ramp ? 1 : 0);
		}
		onEveryPath({BitDepth::UInt8, BitDepth::Float}, [&](const RenderRequest& request) {
			const double scale = request.renderScale.x;
			const RenderResult n = sameOnBoth(adapter, native, request, count);
			ASSERT_TRUE(n.ok());
			ASSERT_EQ(n.image.desc().bounds, (RectI{0, 0, static_cast<int>(kWidth * scale), static_cast<int>(kHeight * scale)}));
			float most = 0;
			for (int y = 0; y < kHeight * scale; ++y) {
				for (int x = 0; x < kWidth * scale; ++x) {
					const int column = static_cast<int>((x + 0.5) / scale / 8);
					const int row = static_cast<int>((y + 0.5) / scale / 8);
					const float gray = static_cast<float>((x + 0.5) / (kWidth * scale));
					const Color wanted = (column + row) % 2 == 0 ? Color{0.5f, 0.25f, 0, 0.5f} : ramp ? Color{gray, gray, gray, 1} : Color{0, 0.25f, 1, 1};
					for (std::size_t c = 0; c < 4; ++c) {
						most = std::max(most, std::abs(value(n.image, x, y, c) - wanted[c]));
					}
				}
			}
			// A texel of the gradient's texture is 1/256 wide, so the ends of the ramp hold for half of one.
			EXPECT_LE(most, std::max(step(request.depth), ramp ? 0.004f : 0.0f));
		});
	}
}

TEST(FxDynamicRegistration, APresetAnimatesTheBrightnessOverTheClip)
{
	const Port adapter(BUNDLE_FXDYNAMICREGISTRATIONADAPTER, kOfxImageEffectContextFilter, project());
	const Port native(BUNDLE_FXDYNAMICREGISTRATIONNATIVE, kOfxImageEffectContextFilter, project());
	EXPECT_EQ(sharedControls(adapter), sharedControls(native));
	const auto source = paint(kWidth, kHeight, BitDepth::Float, [](int x, int y) { return testColor(x, y, kWidth, kHeight); });
	const std::vector<std::vector<double>> brightness{{1, 1, 1}, {1, 0.5, 0}, {0, 0.5, 1}, {1, 0, 1}, {1, 100, 1}, {1, 1, 1}};
	ApiCount count;
	for (std::size_t step = 0; step < brightness.size(); ++step) {
		// The last step picks Custom again, which takes the keyframes away.
		const int entry = static_cast<int>(step % 5);
		SCOPED_TRACE(entry);
		for (const Port* port : {&adapter, &native}) {
			(*port)->setInput("Source", source);
			(*port)->setParam("Presets", {static_cast<double>(entry)});
			EXPECT_EQ((*port)->instanceChanged("Presets"), kOfxStatOK);
			EXPECT_EQ((*port)->param("brightness")->keyCount(), entry == 0 ? 0 : entry < 3 ? 2 : 3);
		}
		for (std::size_t i = 0; i < 3; ++i) {
			RenderRequest request;
			request.time = 24.0 * static_cast<double>(i);
			for (const GpuApi api : {GpuApi::None, GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
				request.gpu = api;
				const RenderResult n = sameOnBoth(adapter, native, request, count);
				EXPECT_NEAR(value(n.image, 40, 20, 0), value(*source, 40, 20, 0) * brightness[step][i], 1e-4);
			}
		}
	}
}

TEST(FxDynamicRegistration, TheSecondEffectOfTheBundleScalesAboutTheCenter)
{
	const Port adapter(BUNDLE_FXDYNAMICREGISTRATIONADAPTER, kOfxImageEffectContextFilter, project(), HostOptions::spec(), 1);
	const Port native(BUNDLE_FXDYNAMICREGISTRATIONNATIVE, kOfxImageEffectContextFilter, project(), HostOptions::spec(), 1);
	EXPECT_EQ(sharedControls(adapter), sharedControls(native));
	ApiCount count;
	for (const double factor : {0.5, 1.5, 2.0}) {
		SCOPED_TRACE(factor);
		onEveryPath({BitDepth::Float}, [&](const RenderRequest& request) {
			const double scale = request.renderScale.x;
			const int width = static_cast<int>(kWidth * scale);
			const int height = static_cast<int>(kHeight * scale);
			// A linear ramp keeps its value under linear filtering.
			const auto source = paint(width, height, request, [&](int x, int y) { return Color{(static_cast<float>(x) + 0.5f) / static_cast<float>(width), (static_cast<float>(y) + 0.5f) / static_cast<float>(height), 0, 1}; });
			std::array<RenderResult, 2> results;
			for (std::size_t p = 0; p < 2; ++p) {
				const Port& port = p == 0 ? adapter : native;
				port->setInput("Source", source);
				port->setParam("scale", {factor});
				RectD region;
				EXPECT_EQ(port->regionOfDefinition(0, request.renderScale, region), kOfxStatOK);
				// The native port adds the reach of its filter.
				EXPECT_NEAR(region.x1, 32 - 32 * factor, p == 0 ? 0 : 2 * factor / scale);
				EXPECT_NEAR(region.y2, 24 + 24 * factor, p == 0 ? 0 : 2 * factor / scale);
				results[p] = port->render(request);
				ASSERT_TRUE(results[p].ok());
				count.add(results[p]);
				// An API this machine or this build lacks renders on the CPU.
				EXPECT_EQ(results[p].gpu, results[0].gpu);
				expectCuda(request, results[p]);
#if defined(__APPLE__)
				if (request.gpu != GpuApi::Cuda && (request.gpu != GpuApi::OpenCL || hasOpenCL())) {
					EXPECT_EQ(results[p].gpu, request.gpu);
				}
#endif
				for (int y = 0; y < height; ++y) {
					for (int x = 0; x < width; ++x) {
						const double u = 0.5 + ((x + 0.5) / width - 0.5) / factor;
						const double v = 0.5 + ((y + 0.5) / height - 0.5) / factor;
						// The ports treat the pixels at the edge of the source each in their own way.
						const double edge = std::min(std::min(u, 1 - u) * width, std::min(v, 1 - v) * height);
						if (std::abs(edge) < 1) {
							continue;
						}
						const Color wanted = edge > 0 ? Color{static_cast<float>(u), static_cast<float>(v), 0, 1} : Color{0, 0, 0, 0};
						for (std::size_t c = 0; c < 4; ++c) {
							// A GPU sampler has 256 steps between two pixels.
							ASSERT_NEAR(value(results[p].image, x, y, c), wanted[c], request.gpu == GpuApi::None ? 1e-5 : 3e-4) << p << " at " << x << ", " << y;
						}
					}
				}
			}
		});
	}
}

TEST(FxBrightnessAnalysis, EveryFrameGetsTheBrightnessTheUserPicks)
{
	Project shortClip = project();
	shortClip.lastFrame = 4;
	const Port adapter(BUNDLE_FXBRIGHTNESSANALYSISADAPTER, kOfxImageEffectContextFilter, shortClip);
	const Port native(BUNDLE_FXBRIGHTNESSANALYSISNATIVE, kOfxImageEffectContextFilter, shortClip);
	EXPECT_EQ(sharedControls(adapter), sharedControls(native));
	const auto frame = [](double level) { return paint(kWidth, kHeight, BitDepth::Float, [level](int x, int) { const float v = static_cast<float>(x < kWidth / 2 ? level : level / 2); return Color{v, v, v, 1}; }); };
	ApiCount count;
	const auto brightness = [&](Time time, GpuApi api) {
		RenderRequest request;
		request.time = time;
		request.gpu = api;
		return averageColor(sameOnBoth(adapter, native, request, count).image.view());
	};
	for (const Port* port : {&adapter, &native}) {
		(*port)->setInput("Source", frame(1));
		(*port)->setInput("Image_Well", frame(0.8));
		for (int time = 0; time <= 4; ++time) {
			(*port)->setInputAt("Source", time, frame(0.2 * time));
		}
		(*port)->setParam("brightness", {0.25});
	}
	// Without a record the frame stays as it is.
	EXPECT_NEAR(brightness(2, GpuApi::None).g, 0.3, 1e-5);
	for (const bool backwards : {false, true}) {
		SCOPED_TRACE(backwards ? "backwards" : "forwards");
		for (const Port* port : {&adapter, &native}) {
			(*port)->setParam("Backwards_Analysis", {backwards ? 1.0 : 0.0});
			EXPECT_EQ((*port)->instanceChanged("Start_Analysis"), kOfxStatOK);
			EXPECT_FALSE((*port)->progressUpdates().empty());
		}
		for (const GpuApi api : {GpuApi::None, GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
			// The first frame is black, and stays so.
			EXPECT_NEAR(brightness(0, api).g, 0, 1e-5);
			for (int time = 1; time <= 4; ++time) {
				EXPECT_NEAR(brightness(time, api).g, 0.25, 1e-5) << time;
			}
		}
	}
	// The records of the second image say 0.6 for every frame.
	for (const Port* port : {&adapter, &native}) {
		(*port)->setParam("Analyze_Image_Well", {1});
		EXPECT_EQ((*port)->instanceChanged("Start_Analysis"), kOfxStatOK);
	}
	const double source = 0.6 * 0.75;
	EXPECT_NEAR(brightness(3, GpuApi::None).g, source * 0.25 / 0.6, 1e-5);
}

namespace {

constexpr double kFontSize = 8;

/*! A time code as the kernel gets it. */
std::optional<ImageBuffer> letters(const Port& port, const std::string& timeCode)
{
	return textImage(timeCode, {.family = shownFont(*port.operator->(), "font"), .size = kFontSize, .color = {1, 0.5, 0.25, 1}}, 0);
}

/*! The parameters of a time code whose box starts on a whole pixel. */
RectI showTimeCode(const Port& port, const ImageBuffer& text)
{
	const RectI size = text.desc().bounds;
	port->setParam("fontSize", {kFontSize});
	port->setParam("fontColor", {1, 0.5, 0.25, 1});
	port->setParam("backgroundColor", {0, 0.5, 1, 0.5});
	port->setParam("location", {4 + size.width() / 2.0, 6 + size.height() / 2.0});
	return {4, 6, 4 + size.width(), 6 + size.height()};
}

Color overBackground(const ImageBuffer& text, int x, int y)
{
	const float clear = 1 - value(text, x, y, 3);
	return {value(text, x, y, 0), value(text, x, y, 1) + 0.25f * clear, value(text, x, y, 2) + 0.5f * clear, 1 - 0.5f * clear};
}

/*! The adapter shows a manifest's own parameters first, and the native port shows the kernel's first. */
std::vector<std::string> sorted(std::vector<std::string> lines)
{
	std::sort(lines.begin(), lines.end());
	return lines;
}

void expectColor(const RenderResult& result, int x, int y, const Color& wanted, float tolerance)
{
	for (std::size_t c = 0; c < 4; ++c) {
		ASSERT_NEAR(value(result.image, x, y, c), wanted[c], tolerance) << "at " << x << ", " << y << " channel " << c;
	}
}

}  // namespace

// Resolve's Color page takes a generator only with the General context.
TEST(Generators, DrawTheSameInTheGeneralContext)
{
	for (const char* bundle : {BUNDLE_FXGRADIENTCHECKERBOARDADAPTER, BUNDLE_FXGRADIENTCHECKERBOARDNATIVE, BUNDLE_FXTIMECODEGENERATORADAPTER, BUNDLE_FXTIMECODEGENERATORNATIVE, BUNDLE_FX3DBOXADAPTER, BUNDLE_FX3DBOXNATIVE}) {
		SCOPED_TRACE(bundle);
		const Port generator(bundle, kOfxImageEffectContextGenerator, project());
		const Port general(bundle, kOfxImageEffectContextGeneral, project());
		EXPECT_EQ(generator.controls(), general.controls());
		for (const GpuApi api : {GpuApi::None, GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
			RenderRequest request;
			request.gpu = api;
			request.time = 10;
			EXPECT_EQ(difference(generator->render(request), general->render(request)), 0);
		}
	}
}

TEST(FxTimeCodeGenerator, TheTextTheEffectDrawsIsNoInput)
{
	for (const char* bundle : {BUNDLE_FXTIMECODEGENERATORADAPTER, BUNDLE_FXTIMECODEGENERATORNATIVE}) {
		SCOPED_TRACE(bundle);
		const Port port(bundle, kOfxImageEffectContextGenerator, project(), HostOptions::spec(), 0);
		const std::vector<std::string> clips = port.host().contextClips(kOfxImageEffectContextGenerator);
		EXPECT_EQ(std::count(clips.begin(), clips.end(), "text"), 0);
		EXPECT_EQ(std::count(clips.begin(), clips.end(), "well"), 1);
	}
}

TEST(FxTimeCodeGenerator, EveryEffectTellsTheHostThatItsTextChanges)
{
	for (const char* bundle : {BUNDLE_FXTIMECODEGENERATORADAPTER, BUNDLE_FXTIMECODEGENERATORNATIVE}) {
		for (const int index : {0, 1, 2}) {
			SCOPED_TRACE(std::string(bundle) + " " + std::to_string(index));
			const Port port(bundle, index == 0 ? kOfxImageEffectContextGenerator : kOfxImageEffectContextFilter, project(), HostOptions::spec(), index);
			ASSERT_EQ(port->clipPreferences(), kOfxStatOK);
			EXPECT_TRUE(port->frameVarying());
		}
	}
}

TEST(FxTimeCodeGenerator, TheGeneratorDrawsTheBoxOfTheTimelinesTimeCode)
{
	const Port adapter(BUNDLE_FXTIMECODEGENERATORADAPTER, kOfxImageEffectContextGenerator, project());
	const Port native(BUNDLE_FXTIMECODEGENERATORNATIVE, kOfxImageEffectContextGenerator, project());
	const std::optional<ImageBuffer> text = letters(native, "00:00:01:06");
	if (!text) {
		GTEST_SKIP() << "This system has no text renderer";
	}
	EXPECT_EQ(sharedControls(adapter), sharedControls(native));
	EXPECT_EQ(native->param("location")->numericValueAt(0), (std::vector<double>{32, 16}));
	RectI box;
	for (const Port* port : {&adapter, &native}) {
		box = showTimeCode(*port, *text);
		RectD region;
		EXPECT_EQ((*port)->regionOfDefinition(30, {1, 1}, region), kOfxStatOK);
		EXPECT_EQ(region, (RectD{static_cast<double>(box.x1), static_cast<double>(box.y1), static_cast<double>(box.x2), static_cast<double>(box.y2)}));
	}
	ApiCount count;
	onEveryPath({BitDepth::UInt8, BitDepth::Float}, [&](RenderRequest request) {
		request.time = 30;
		const RenderResult n = sameOnBoth(adapter, native, request, count);
		if (request.renderScale.x != 1) {
			return;
		}
		for (int y = 0; y < kHeight; ++y) {
			for (int x = 0; x < kWidth; ++x) {
				const bool inside = x >= box.x1 && x < box.x2 && y >= box.y1 && y < box.y2;
				expectColor(n, x, y, inside ? overBackground(*text, x - box.x1, y - box.y1) : Color{0, 0, 0, 0}, step(request.depth) + 1e-4f);
			}
		}
	});
}

TEST(FxTimeCodeGenerator, TheFilterCountsTheFootageAtTheRateTheUserPicks)
{
	const Port adapter(BUNDLE_FXTIMECODEGENERATORADAPTER, kOfxImageEffectContextFilter, project(), HostOptions::spec(), 1);
	const Port native(BUNDLE_FXTIMECODEGENERATORNATIVE, kOfxImageEffectContextFilter, project(), HostOptions::spec(), 1);
	EXPECT_EQ(sorted(sharedControls(adapter)), sorted(sharedControls(native)));
	const auto source = paint(kWidth, kHeight, BitDepth::Float, [](int x, int y) { return testColor(x, y, kWidth, kHeight); });
	ApiCount count;
	// Frame 30 of footage at 24 frames per second is 1.25 seconds.
	const std::pair<int, const char*> rates[] = {{3, "00:00:01;07"}, {2, "00:00:01:06"}, {11, "00:00:01:030"}};
	for (const auto& [rate, timeCode] : rates) {
		SCOPED_TRACE(timeCode);
		const std::optional<ImageBuffer> text = letters(native, timeCode);
		if (!text) {
			GTEST_SKIP() << "This system has no text renderer";
		}
		RectI box;
		for (const Port* port : {&adapter, &native}) {
			(*port)->setInput("Source", source);
			(*port)->setParam("frameRate", {static_cast<double>(rate)});
			box = showTimeCode(*port, *text);
			RectD region;
			EXPECT_EQ((*port)->regionOfDefinition(30, {1, 1}, region), kOfxStatOK);
			EXPECT_EQ(region, (RectD{0, 0, kWidth, kHeight}));
		}
		for (const GpuApi api : {GpuApi::None, GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
			RenderRequest request;
			request.time = 30;
			request.gpu = api;
			const RenderResult n = sameOnBoth(adapter, native, request, count);
			for (int y = 0; y < kHeight; ++y) {
				for (int x = 0; x < kWidth; ++x) {
					const bool inside = x >= box.x1 && x < box.x2 && y >= box.y1 && y < box.y2;
					expectColor(n, x, y, inside ? overBackground(*text, x - box.x1, y - box.y1) : testColor(x, y, kWidth, kHeight), 1e-4f);
				}
			}
		}
	}
}

TEST(FxTimeCodeGenerator, TheImageWellsPictureTakesTheSizeOfTheSource)
{
	const Port adapter(BUNDLE_FXTIMECODEGENERATORADAPTER, kOfxImageEffectContextFilter, project(), HostOptions::spec(), 2);
	const Port native(BUNDLE_FXTIMECODEGENERATORNATIVE, kOfxImageEffectContextFilter, project(), HostOptions::spec(), 2);
	EXPECT_EQ(sorted(sharedControls(adapter)), sorted(sharedControls(native)));
	ApiCount count;
	for (const bool well : {false, true}) {
		SCOPED_TRACE(well ? "with a picture" : "without one");
		onEveryPath({BitDepth::Float}, [&](const RenderRequest& request) {
			const double scale = request.renderScale.x;
			const int width = static_cast<int>(kWidth * scale);
			const int height = static_cast<int>(kHeight * scale);
			for (const Port* port : {&adapter, &native}) {
				(*port)->setInput("Source", paint(width, height, request, [&](int x, int y) { return testColor(x, y, width, height); }));
				if (well) {
					// A quarter of the source's width and half of its height. A ramp keeps its value when it is stretched.
					(*port)->setInput("well", paint(width / 4, height / 2, request, [&](int x, int y) { return Color{(static_cast<float>(x) + 0.5f) / static_cast<float>(width / 4), (static_cast<float>(y) + 0.5f) / static_cast<float>(height / 2), 0.25f, 1}; }));
				} else {
					(*port)->disconnect("well");
				}
				(*port)->setParam("fontSize", {kFontSize});
				(*port)->setParam("location", {32, 40});
			}
			const RenderResult n = sameOnBoth(adapter, native, request, count);
			for (int y = 0; y < height / 2; ++y) {
				for (int x = static_cast<int>(4 * scale); x < width - 4 * scale; ++x) {
					const Color ramp{(static_cast<float>(x) + 0.5f) / static_cast<float>(width), (static_cast<float>(y) + 0.5f) / static_cast<float>(height), 0.25f, 1};
					if (!well) {
						expectColor(n, x, y, testColor(x, y, width, height), 1e-5f);
					} else if (y >= 2) {
						expectColor(n, x, y, ramp, 3e-4f);
					}
				}
			}
		});
	}
}

int main(int argc, char** argv)
{
	setVariable("OFXGRIP_LOG_DIR", EXAMPLES_TEST_ROOT "/logs");
	setVariable("OFXGRIP_SUPPORT_DIR", EXAMPLES_TEST_ROOT "/support");
	setVariable("OFXGRIP_CACHE_DIR", EXAMPLES_TEST_ROOT "/cache");
	::testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}

namespace {

using color_corrector::HueSaturation;
using color_corrector::HueSaturationWheel;

/*! Bundles read the language when they load. */
class Language {
public:
	explicit Language(const char* language) { setVariable("OFXGRIP_LANGUAGE", language); }
	~Language() { clearVariable("OFXGRIP_LANGUAGE"); }
	Language(const Language&) = delete;
	Language& operator=(const Language&) = delete;
};

}  // namespace

TEST(FxSimpleColorCorrector, BothPortsMultiplyByTheColor)
{
	const Language english("en");
	const Port adapter(BUNDLE_FXSIMPLECOLORCORRECTORADAPTER, kOfxImageEffectContextFilter, project());
	const Port native(BUNDLE_FXSIMPLECOLORCORRECTORNATIVE, kOfxImageEffectContextFilter, project());
	EXPECT_EQ(sorted(sharedControls(adapter)), sorted(sharedControls(native)));
	ApiCount count;
	const auto expectTint = [&](const Color& tint) {
		onEveryPath(kEveryDepth, [&](const RenderRequest& request) {
			const int width = static_cast<int>(kWidth * request.renderScale.x);
			const int height = static_cast<int>(kHeight * request.renderScale.y);
			for (const Port* port : {&adapter, &native}) {
				(*port)->setInput("Source", paint(width, height, request, [&](int x, int y) { return testColor(x, y, width, height); }));
			}
			const RenderResult n = sameOnBoth(adapter, native, request, count);
			const Color source = testColor(5, 7, width, height);
			for (std::size_t c = 0; c < 4; ++c) {
				EXPECT_NEAR(value(n.image, 5, 7, c), source[c] * tint[c], 0.006) << c;
			}
		});
	};
	// 30 degrees at half saturation.
	expectTint({1, 0.75f, 0.5f, 1});
	for (const Port* port : {&adapter, &native}) {
		(*port)->setStringParam("hueSaturation", HueSaturation{color_corrector::kTurn * 2 / 3, 1}.toText());
		(*port)->setParam("value", {0.5});
	}
	expectTint({0, 0, 0.5f, 1});
}

TEST(FxSimpleColorCorrector, TheHueBlendsBetweenKeyframes)
{
	HostOptions options = HostOptions::spec();
	options.supportsCustomAnimation = true;
	for (const char* bundle : {BUNDLE_FXSIMPLECOLORCORRECTORADAPTER, BUNDLE_FXSIMPLECOLORCORRECTORNATIVE}) {
		SCOPED_TRACE(bundle);
		const Port port(bundle, kOfxImageEffectContextFilter, project(), options);
		port->setInput("Source", paint(kWidth, kHeight, BitDepth::Float, [](int, int) { return Color{1, 1, 1, 1}; }));
		port->param("hueSaturation")->setStringValueAt(0, HueSaturation{0, 1}.toText());
		port->param("hueSaturation")->setStringValueAt(10, HueSaturation{color_corrector::kTurn / 3, 1}.toText());
		RenderRequest request;
		request.time = 5;
		const RenderResult halfway = port->render(request);
		ASSERT_TRUE(halfway.ok());
		expectColor(halfway, 3, 3, {1, 1, 0, 1}, 1e-5f);
	}
}

TEST(FxSimpleColorCorrector, TheControlsSpeakTheUsersLanguage)
{
	const Language german("de");
	for (const char* bundle : {BUNDLE_FXSIMPLECOLORCORRECTORADAPTER, BUNDLE_FXSIMPLECOLORCORRECTORNATIVE}) {
		const Port port(bundle, kOfxImageEffectContextFilter, project());
		EXPECT_EQ(port->param("value")->props().getString(kOfxPropLabel), "Helligkeit");
		EXPECT_EQ(port->param("showWindow")->props().getString(kOfxPropLabel), "Fenster öffnen");
		EXPECT_EQ(port.host().descriptorProps()->getString(kOfxPropPluginDescription), "Multipliziert das Bild mit einer Farbe aus einem Farbkreis");
	}
}

TEST(FxSimpleColorCorrector, TheButtonsGoToTheOtherInstances)
{
	for (const char* bundle : {BUNDLE_FXSIMPLECOLORCORRECTORADAPTER, BUNDLE_FXSIMPLECOLORCORRECTORNATIVE}) {
		SCOPED_TRACE(bundle);
		Project middle = project();
		middle.firstFrame = 100;
		middle.lastFrame = 199;
		const Port port(bundle, kOfxImageEffectContextFilter, middle);
		port->setCurrentTime(150);
		EXPECT_EQ(port->instanceChanged("nextInstance"), kOfxStatOK);
		EXPECT_EQ(port->currentTime(), 150) << "it is the only instance";
		std::vector<std::unique_ptr<Instance>> others;
		for (const int start : {0, 50, 300, 200}) {
			Project other = project();
			other.firstFrame = start;
			other.lastFrame = start + 49;
			others.push_back(port.host().createInstance(kOfxImageEffectContextFilter, other));
			ASSERT_NE(others.back(), nullptr);
		}
		EXPECT_EQ(port->instanceChanged("nextInstance"), kOfxStatOK);
		EXPECT_EQ(port->currentTime(), 200);
		EXPECT_EQ(port->instanceChanged("previousInstance"), kOfxStatOK);
		EXPECT_EQ(port->currentTime(), 50);
		EXPECT_EQ(port->instanceChanged("closeWindow"), kOfxStatOK);
	}
}

TEST(FxSimpleColorCorrector, ADragOnTheWheelPicksTheColor)
{
	HueSaturationWheel wheel;
	wheel.setSize({200, 200});
	std::vector<std::string> events;
	wheel.onBegin = [&] { events.push_back("begin"); };
	wheel.onEdit = [&](const HueSaturation&) { events.push_back("edit"); };
	wheel.onEnd = [&] { events.push_back("end"); };
	EXPECT_NEAR(wheel.knob().x, 100 + 50 * std::cos(color_corrector::kTurn / 12), 1e-9);
	wheel.mouseDown({.position = {100, 50}});
	EXPECT_NEAR(wheel.value().hue, color_corrector::kTurn * 3 / 4, 1e-9);
	EXPECT_NEAR(wheel.value().saturation, 0.5, 1e-9);
	wheel.mouseDragged({.position = {-500, 100}});
	EXPECT_NEAR(wheel.value().hue, color_corrector::kTurn / 2, 1e-9);
	EXPECT_EQ(wheel.value().saturation, 1);
	wheel.mouseUp({.position = {150, 100}});
	EXPECT_EQ(events, (std::vector<std::string>{"begin", "edit", "edit", "edit", "end"}));
	RecordingDrawKit kit;
	wheel.draw(kit);
	EXPECT_EQ(kit.count("image"), 1u);
	EXPECT_EQ(HueSaturation::fromText(wheel.value().toText()), wheel.value());
	EXPECT_EQ(HueSaturation::fromText(""), HueSaturation{});
	EXPECT_EQ(HueSaturation::fromText("not base64!"), HueSaturation{});
}

namespace {

/*! A frame that shows two units of the camera's world: the box is one unit wide in it. */
Project boxProject()
{
	Project p = project();
	p.width = 1000;
	p.height = 500;
	return p;
}

}  // namespace

TEST(Fx3DBox, BothPortsShowTheFacesTheCameraSees)
{
	const Port adapter(BUNDLE_FX3DBOXADAPTER, kOfxImageEffectContextGenerator, boxProject());
	const Port native(BUNDLE_FX3DBOXNATIVE, kOfxImageEffectContextGenerator, boxProject());
	EXPECT_EQ(sorted(sharedControls(adapter)), sorted(sharedControls(native)));
	ApiCount count;
	const Color red{1, 0, 0, 1};
	const Color green{0, 1, 0, 1};
	const Color blue{0, 0, 1, 1};
	const Color none{0, 0, 0, 0};
	const auto shade = [](Color c) { return Color{c[0] / 4, c[1] / 4, c[2] / 4, 1}; };
	// The camera's place, and the color at the middle of the frame, where it looks.
	const std::vector<std::pair<std::vector<double>, Color>> views{
	    {{0, 0, 3}, blue}, {{0, 0, -3}, shade(blue)}, {{3, 0, -0.01}, red}, {{-3, 0, -0.01}, shade(red)}, {{0, 3, -0.02}, green}, {{0, -3, -0.02}, shade(green)}};
	for (const auto& [place, color] : views) {
		SCOPED_TRACE(std::to_string(place[0]) + " " + std::to_string(place[1]) + " " + std::to_string(place[2]));
		for (const Port* port : {&adapter, &native}) {
			(*port)->setParam("cameraPosition", place);
			(*port)->setParam("cameraTarget", {0, 0, -0.1});
		}
		for (const GpuApi api : {GpuApi::None, GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
			RenderRequest request;
			request.gpu = api;
			request.renderScale = {0.1, 0.1};
			const RenderResult n = sameOnBoth(adapter, native, request, count);
			ASSERT_EQ(n.image.desc().bounds, (RectI{0, 0, 100, 50}));
			expectColor(n, 50, 25, color, 0);
			expectColor(n, 2, 2, none, 0);
		}
	}
	// Straight on, the front face fills the height at a distance of 50 / 24 heights.
	for (const Port* port : {&adapter, &native}) {
		(*port)->setParam("cameraPosition", {0, 0, 50.0 / 24});
		(*port)->setParam("cameraTarget", {0, 0, 0});
	}
	onEveryPath(kEveryDepth, [&](RenderRequest request) {
		request.renderScale = {request.renderScale.x / 5, request.renderScale.y / 5};
		const RenderResult n = sameOnBoth(adapter, native, request, count);
		const int width = n.image.desc().bounds.width();
		const int height = n.image.desc().bounds.height();
		expectColor(n, width / 2, 1, blue, 0);
		expectColor(n, width / 4 + 1, height / 2, blue, 0);
		expectColor(n, width / 4 - 2, height / 2, none, 0);
	});
	// Behind the far plane there is nothing.
	for (const Port* port : {&adapter, &native}) {
		(*port)->setParam("cameraFar", {1});
	}
	expectColor(sameOnBoth(adapter, native, RenderRequest{}, count), 500, 250, none, 0);
}
