// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Checks the effects of AEGrip-Examples on OfxGrip's AEGrip adapter: each draws on every path, and each draws
// what the version for OfxGrip's own interface draws. An adapter's parameter is named `p` and its number.
#include "AegripSupport.hpp"

#include <ofxgrip/core/Path.hpp>

#include <chrono>
#include <format>
#include <thread>

using namespace ports;

namespace {

/*! A straight color at a place from the upper left corner of the picture, at a time. */
using Moving = std::function<Color(double, double, Time)>;

Moving still(Picture picture)
{
	return [picture = std::move(picture)](double x, double y, Time) { return picture(x, y); };
}

/*! An opaque picture whose pixels all differ. */
Color opaque(double x, double y)
{
	Color color = gradient(x, y);
	color[3] = 1;
	return color;
}

/*! A picture that shows its time as a gray. */
Color clockFace(double x, double, Time time)
{
	const auto level = static_cast<float>(time / 100);
	return {level, level, level, static_cast<float>(0.5 + x / kWidth / 2)};
}

/*! The depths of After Effects, which an effect on the adapter has too. */
const std::vector<BitDepth> kAdapterDepths{BitDepth::UInt8, BitDepth::UInt16, BitDepth::Float};

/*! One version of an example with its inputs. */
struct Version {
	const char* bundle;
	std::function<void(Instance&)> set{};
	std::vector<std::pair<const char*, Moving>> inputs{{"Source", still(gradient)}};
	const char* context{kOfxImageEffectContextFilter};
	int plugin{0};
};

struct Comparison {
	bool gpu{false};
	/*! How far a pixel can differ, beside the rounding of its depth. */
	float allowed{0};
	Time time{0};
	/*! How much an effect enlarges a rounding error of its input. */
	float steepness{1};
	std::vector<BitDepth> depths{kAdapterDepths};
};

/*! The pixel that differs most, for a message. */
std::string worstPlace(const RenderResult& a, const RenderResult& b)
{
	const int height = static_cast<int>(a.image.desc().bounds.height());
	int left = 0;
	int top = 0;
	float most = -1;
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < static_cast<int>(a.image.desc().bounds.width()); ++x) {
			if (const float off = worst(at(a, x, y, height), at(b, x, y, height)); off > most) {
				most = off;
				left = x;
				top = y;
			}
		}
	}
	const auto text = [](const Color& c) { return std::format("({:.4f}, {:.4f}, {:.4f}, {:.4f})", c[0], c[1], c[2], c[3]); };
	return std::format("at {}, {}: {} on the adapter, {} directly", left, top, text(at(a, left, top, height)), text(at(b, left, top, height)));
}

/*! Both versions draw the same at every depth and scale, whole and in tiles, on each API. */
void expectSame(const Version& adapter, const Version& direct, const Comparison& how = {})
{
	const Port a(adapter.bundle, adapter.context, project(), HostOptions::spec(), adapter.plugin);
	const Port b(direct.bundle, direct.context, project(), HostOptions::spec(), direct.plugin);
	ApiCount count;
	const auto draw = [&how](const Port& port, const Version& version, const RenderRequest& request) {
		for (const auto& [clip, picture] : version.inputs) {
			const auto frame = [&request, &shown = picture](Time time) { return image([&](double x, double y) { return shown(x, y, time); }, request); };
			port->setInput(clip, frame(how.time));
			for (Time time = how.time - 8; how.time != 0 && time <= how.time + 8; ++time) {
				port->setInputAt(clip, time, frame(time));
			}
		}
		RenderRequest at = request;
		at.time = how.time;
		return port->render(at);
	};
	for (const auto& [port, version] : {std::pair(&a, &adapter), std::pair(&b, &direct)}) {
		if (version->set) {
			version->set(*port->operator->());
		}
	}
	onEveryPath(how.depths, [&](const RenderRequest& request) {
		const RenderResult first = draw(a, adapter, request);
		const RenderResult second = draw(b, direct, request);
		ASSERT_TRUE(first.ok());
		ASSERT_TRUE(second.ok());
		const float gpu = first.gpu == GpuApi::None && second.gpu == GpuApi::None ? 0.0f : 2e-4f;
		EXPECT_LE(difference(first, second), std::max(tolerance(request.depth) * how.steepness, gpu) + how.allowed) << worstPlace(first, second);
		expectCuda(request, first, how.gpu);
		count.add(first);
	});
#if defined(__APPLE__)
	EXPECT_EQ(count.on(GpuApi::Metal) > 0, how.gpu);
	EXPECT_EQ(count.on(GpuApi::OpenCL) > 0, how.gpu && hasOpenCL());
#endif
}

/*! Sets parameters of an instance by name. */
std::function<void(Instance&)> values(std::vector<std::pair<const char*, std::vector<double>>> list)
{
	return [list = std::move(list)](Instance& instance) {
		for (const auto& [name, value] : list) {
			ASSERT_NE(instance.param(name), nullptr) << name;
			instance.setParam(name, value);
		}
	};
}

std::vector<std::pair<const char*, Moving>> source(Picture picture) { return {{"Source", still(std::move(picture))}}; }

const std::vector<Point2D> kSquare{{10, 18}, {40, 18}, {40, 38}, {10, 38}};

std::function<void(Instance&)> square(const char* name, const std::function<void(Instance&)>& rest = {})
{
	return [name, rest](Instance& instance) {
		instance.setStringParam(name, PathData::fromLocations(kSquare, true).toText());
		if (rest) {
			rest(instance);
		}
	};
}

/*! A filter on the adapter with the values that make it change its source. */
struct Sound {
	const char* name;
	const char* bundle;
	bool gpu{false};
	float steepness{1};
	std::function<void(Instance&)> set{};
};

void PrintTo(const Sound& sound, std::ostream* out) { *out << sound.name; }

class AegripAdapterPort : public ::testing::TestWithParam<Sound> {};

}  // namespace

INSTANTIATE_TEST_SUITE_P(Examples, AegripAdapterPort,
	::testing::Values(
		Sound{"Checkout", BUNDLE_AECHECKOUTADAPTER},
		Sound{"CircleUI", BUNDLE_AECIRCLEUIADAPTER, false, 1, values({{"p1", {20}}, {"p2", {10}}})},
		Sound{"ColorBox", BUNDLE_AECOLORBOXADAPTER},
		Sound{"ColorGrid", BUNDLE_AECOLORGRIDADAPTER},
		Sound{"Convolutrix", BUNDLE_AECONVOLUTRIXADAPTER, false, 4},
		Sound{"GammaTable", BUNDLE_AEGAMMATABLEADAPTER, false, 2, values({{"p1", {1.6}}})},
		Sound{"HistoGrid", BUNDLE_AEHISTOGRIDADAPTER},
		Sound{"InvertProcAmp", BUNDLE_AEINVERTPROCAMPADAPTER, true, 1, values({{"p1", {20}}, {"p3", {40}}})},
		Sound{"Noise", BUNDLE_AENOISEADAPTER},
		Sound{"Paramarama", BUNDLE_AEPARAMARAMAADAPTER, false, 4},
		Sound{"PathMaster", BUNDLE_AEPATHMASTERADAPTER, false, 1, square("p1")},
		Sound{"Portable", BUNDLE_AEPORTABLEADAPTER},
		Sound{"Resizer", BUNDLE_AERESIZERADAPTER},
		Sound{"Shifter", BUNDLE_AESHIFTERADAPTER, false, 1, values({{"p1", {42.25, 18.5}}})},
		Sound{"Skeleton", BUNDLE_AESKELETONADAPTER},
		Sound{"SmartyPants", BUNDLE_AESMARTYPANTSADAPTER, false, 2, values({{"p1", {5}}})},
		Sound{"Supervisor", BUNDLE_AESUPERVISORADAPTER},
		Sound{"Transformer", BUNDLE_AETRANSFORMERADAPTER},
		Sound{"Cutout", BUNDLE_AECUTOUTADAPTER, false, 1, square("p1")},
		Sound{"DissolveTransition", BUNDLE_AEDISSOLVETRANSITIONADAPTER, true, 1, values({{"p1", {30}}})},
		Sound{"Exposure", BUNDLE_AEEXPOSUREADAPTER, false, 2, values({{"p1", {0.7}}})},
		Sound{"Follow", BUNDLE_AEFOLLOWADAPTER},
		Sound{"Gain", BUNDLE_AEGAINADAPTER, true, 1, values({{"p1", {0.75}}, {"p5", {0.25}}})},
		Sound{"Move", BUNDLE_AEMOVEADAPTER, true, 1, values({{"p2", {40, 21}}, {"p3", {30}}, {"p4", {60}}, {"p9", {1}}})},
		Sound{"Product", BUNDLE_AEPRODUCTADAPTER, false, 2, values({{"p2", {1.5}}})},
		Sound{"Remote", BUNDLE_AEREMOTEADAPTER, false, 1, values({{"p1", {1, 0.5, 0}}})},
		Sound{"SoftFocus", BUNDLE_AESOFTFOCUSADAPTER, false, 1, values({{"p1", {3}}})},
		Sound{"Title", BUNDLE_AETITLEADAPTER, false, 1, values({{"p3", {20}}})},
		Sound{"Vignette", BUNDLE_AEVIGNETTEADAPTER, true, 1, values({{"p1", {0.8}}})},
		Sound{"Wipe", BUNDLE_AEWIPEADAPTER, false, 1, values({{"p1", {40}}, {"p3", {-60}}})},
		Sound{"FxBrightness", BUNDLE_AEFXBRIGHTNESSADAPTER, true, 1, values({{"p1", {0.6}}})},
		Sound{"FxDynamicBrightness", BUNDLE_AEFXDYNAMICBRIGHTNESSADAPTER, true, 2, values({{"p1", {1.7}}})},
		Sound{"FxGradientCheckerboard", BUNDLE_AEFXGRADIENTCHECKERBOARDADAPTER, true, 1, values({{"p1", {11}}})},
		Sound{"FxShape", BUNDLE_AEFXSHAPEADAPTER, true, 1, values({{"p4", {6}}})},
		Sound{"FxSimpleScale", BUNDLE_AEFXSIMPLESCALEADAPTER, true, 1, values({{"p1", {0.6}}})},
		Sound{"FxTimeCodeFilter", BUNDLE_AEFXTIMECODEFILTERADAPTER, true, 1, values({{"p3", {12}}})}),
	[](const auto& tested) { return tested.param.name; });

TEST_P(AegripAdapterPort, IsSound)
{
	const Sound& effect = GetParam();
	expectSoundExample(effect.bundle, effect.gpu, [&effect](const Sample& sample) {
		if (effect.set) {
			effect.set(*sample.port().operator->());
		}
	}, effect.steepness, kAdapterDepths);
}

// ---- the samples of the After Effects SDK ----------------------------------------------------------

TEST(AegripAdapterDraws, Checkout)
{
	const auto inputs = [](const char* layer) { return std::vector<std::pair<const char*, Moving>>{{"Source", still(gradient)}, {layer, clockFace}}; };
	expectSame({BUNDLE_AECHECKOUTADAPTER, values({{"p1", {5}}}), inputs("p2")}, {BUNDLE_AECHECKOUTNATIVE, values({{"frameOffset", {5}}}), inputs("Layer")}, {.time = 10});
}

TEST(AegripAdapterDraws, CircleUI)
{
	expectSame({BUNDLE_AECIRCLEUIADAPTER, values({{"p1", {20}}, {"p2", {10}}, {"p3", {30, 20}}})}, {BUNDLE_AECIRCLEUINATIVE, values({{"radiusX", {20}}, {"radiusY", {10}}, {"center", {30, 20}}})});
}

TEST(AegripAdapterDraws, ColorBoxAndColorGrid)
{
	expectSame({BUNDLE_AECOLORBOXADAPTER}, {BUNDLE_AECOLORBOXNATIVE});
	expectSame({BUNDLE_AECOLORGRIDADAPTER}, {BUNDLE_AECOLORGRIDNATIVE});
}

TEST(AegripAdapterDraws, Convolutrix)
{
	expectSame({BUNDLE_AECONVOLUTRIXADAPTER, values({{"p1", {70}}, {"p3", {25}}})}, {BUNDLE_AECONVOLUTRIXNATIVE, values({{"sharpness", {0.7}}, {"blend", {0.25}}})}, {.steepness = 5});
}

TEST(AegripAdapterDraws, GammaTable)
{
	expectSame({BUNDLE_AEGAMMATABLEADAPTER, values({{"p1", {1.6}}})}, {BUNDLE_AEGAMMATABLENATIVE, values({{"gamma", {1.6}}})}, {.steepness = 2});
}

TEST(AegripAdapterDraws, HistoGrid) { expectSame({BUNDLE_AEHISTOGRIDADAPTER}, {BUNDLE_AEHISTOGRIDNATIVE}); }

TEST(AegripAdapterDraws, InvertProcAmp)
{
	// A host's angle turns the other way.
	expectSame({BUNDLE_AEINVERTPROCAMPADAPTER, values({{"p1", {10}}, {"p2", {90}}, {"p3", {-40}}, {"p4", {120}}})},
		{BUNDLE_AEINVERTPROCAMPNATIVE, values({{"brightness", {10}}, {"contrast", {90}}, {"hue", {40}}, {"saturation", {120}}})}, {.gpu = true, .steepness = 2});
}

TEST(AegripAdapterDraws, Noise) { expectSame({BUNDLE_AENOISEADAPTER}, {BUNDLE_AENOISENATIVE}); }

TEST(AegripAdapterDraws, Paramarama)
{
	expectSame({BUNDLE_AEPARAMARAMAADAPTER, values({{"p1", {60}}})}, {BUNDLE_AEPARAMARAMANATIVE, values({{"integer", {60}}})}, {.steepness = 4});
}

TEST(AegripAdapterDraws, PathMaster)
{
	expectSame({BUNDLE_AEPATHMASTERADAPTER, square("p1", values({{"p3", {10}}, {"p4", {4}}, {"p6", {80}}}))},
		{BUNDLE_AEPATHMASTERNATIVE, square("path", values({{"featherX", {10}}, {"featherY", {4}}, {"opacity", {0.8}}}))}, {.steepness = 2});
}

TEST(AegripAdapterDraws, Portable)
{
	expectSame({BUNDLE_AEPORTABLEADAPTER, values({{"p1", {130}}})}, {BUNDLE_AEPORTABLENATIVE, values({{"mix", {130}}})});
}

TEST(AegripAdapterDraws, Resizer)
{
	expectSame({BUNDLE_AERESIZERADAPTER, values({{"p1", {8}}})}, {BUNDLE_AERESIZERNATIVE, values({{"border", {8}}})});
}

TEST(AegripAdapterDraws, Shifter)
{
	expectSame({BUNDLE_AESHIFTERADAPTER, values({{"p1", {42, 18}}, {"p2", {30}}})}, {BUNDLE_AESHIFTERNATIVE, values({{"offset", {42, 18}}, {"opacity", {0.3}}})}, {.steepness = 2});
}

TEST(AegripAdapterDraws, Skeleton)
{
	expectSame({BUNDLE_AESKELETONADAPTER, values({{"p1", {25}}})}, {BUNDLE_AESKELETONNATIVE, values({{"gain", {25}}})});
}

TEST(AegripAdapterDraws, SmartyPants)
{
	for (const double channel : {0.0, 2.0, 5.0, 7.0, 9.0, 11.0, 12.0}) {
		SCOPED_TRACE(channel);
		expectSame({BUNDLE_AESMARTYPANTSADAPTER, values({{"p1", {channel}}, {"p2", {20}}})}, {BUNDLE_AESMARTYPANTSNATIVE, values({{"channel", {channel}}, {"blend", {0.2}}})}, {.steepness = 3});
	}
}

TEST(AegripAdapterDraws, Supervisor) { expectSame({BUNDLE_AESUPERVISORADAPTER}, {BUNDLE_AESUPERVISORNATIVE}); }

TEST(AegripAdapterDraws, Transformer)
{
	const auto inputs = [](const char* layer) { return std::vector<std::pair<const char*, Moving>>{{"Source", still(gradient)}, {layer, still(plain({0.3f, 0.9f, 0, 1}))}}; };
	expectSame({BUNDLE_AETRANSFORMERADAPTER, values({{"p1", {30}}, {"p4", {60}}}), inputs("p5")},
		{BUNDLE_AETRANSFORMERNATIVE, values({{"colorBlend", {0.3}}, {"layerBlend", {0.6}}}), inputs("Layer")});
}

// ---- the ports of OfxGrip-Examples -----------------------------------------------------------------

TEST(AegripAdapterDraws, Cutout) { expectSame({BUNDLE_AECUTOUTADAPTER, square("p1")}, {BUNDLE_AECUTOUTNATIVE, square("path")}); }

TEST(AegripAdapterDraws, DissolveTransition)
{
	const auto inputs = [](const char* from, const char* to) { return std::vector<std::pair<const char*, Moving>>{{from, still(opaque)}, {to, still(plain({1, 0, 0, 1}))}}; };
	expectSame({BUNDLE_AEDISSOLVETRANSITIONADAPTER, values({{"p1", {30}}, {"p3", {1.5}}}), inputs("Source", "p2")},
		{BUNDLE_RESOLVEDISSOLVETRANSITION, values({{"Transition", {0.3}}, {"dissolveSpeed", {1.5}}}), inputs("SourceFrom", "SourceTo"), kOfxImageEffectContextTransition}, {.gpu = true, .depths = {BitDepth::Float}});
}

TEST(AegripAdapterDraws, Exposure)
{
	expectSame({BUNDLE_AEEXPOSUREADAPTER, values({{"p1", {0.7}}})}, {BUNDLE_EXPOSURE, values({{"stops", {0.7}}})}, {.steepness = 2});
}

TEST(AegripAdapterDraws, Follow)
{
	const std::vector<double> low{24, 18};
	const std::vector<double> high{40, 30};
	expectSame({BUNDLE_AEFOLLOWADAPTER, values({{"p2", low}, {"p3", high}, {"p7", {60}}})}, {BUNDLE_AEFOLLOWNATIVE, values({{"lowerLeft", low}, {"upperRight", high}, {"darkness", {0.6}}})});
}

TEST(AegripAdapterDraws, Gain)
{
	expectSame({BUNDLE_AEGAINADAPTER, values({{"p1", {0.9}}, {"p5", {0.25}}, {"p7", {0.75}}})}, {BUNDLE_RESOLVEGAIN, values({{"scale", {0.9}}, {"scaleG", {0.25}}, {"scaleA", {0.75}}})}, {.gpu = true, .depths = {BitDepth::Float}});
}

TEST(AegripAdapterDraws, Grade) { expectSame({BUNDLE_AEGRADEADAPTER}, {BUNDLE_AEGRADENATIVE}, {.gpu = true}); }

TEST(AegripAdapterDraws, Move)
{
	const auto moved = [](double filter) { return values({{"p2", {40, 21}}, {"p3", {30}}, {"p4", {60}}, {"p9", {filter}}}); };
	const auto direct = [](double filter) { return values({{"translate", {8, -3}}, {"rotate", {30}}, {"scale", {0.6, 0.6}}, {"filter", {filter}}}); };
	expectSame({BUNDLE_AEMOVEADAPTER, moved(1)}, {BUNDLE_MOVE, direct(1)}, {.gpu = true, .steepness = 2});
	// At an edge the cubic filter makes an alpha below 0 or above 1, for which a straight color has no value.
	expectSame({BUNDLE_AEMOVEADAPTER, moved(2)}, {BUNDLE_MOVE, direct(2)}, {.gpu = true, .allowed = 0.03f, .steepness = 2});
}

TEST(AegripAdapterDraws, Product)
{
	// The adapter clips straight colors, and the direct version the colors of the host.
	expectSame({BUNDLE_AEPRODUCTADAPTER, values({{"p2", {1.5}}, {"p3", {1}}}), source(opaque)}, {BUNDLE_PRODUCT, values({{"gain", {1.5}}, {"clip", {1}}}), source(opaque)}, {.steepness = 2});
}

TEST(AegripAdapterDraws, Ramp)
{
	expectSame({BUNDLE_AERAMPADAPTER, values({{"p1", {1, 0.5, 0}}, {"p2", {50}}})}, {BUNDLE_RAMP, values({{"bottom", {1, 0.5, 0, 0.5}}}), {}, kOfxImageEffectContextGenerator});
}

TEST(AegripAdapterDraws, Remote)
{
	expectSame({BUNDLE_AEREMOTEADAPTER, values({{"p1", {1, 0.5, 0}}})}, {BUNDLE_AEREMOTENATIVE, values({{"tint", {1, 0.5, 0}}})});
}

TEST(AegripAdapterDraws, TheModels)
{
	expectSame({BUNDLE_AESOFTFOCUSADAPTER, values({{"p1", {3}}})}, {BUNDLE_MODELS, values({{"radius", {3}}})});
	expectSame({BUNDLE_AECLOUDSADAPTER, values({{"p1", {5}}, {"p2", {9}}})}, {BUNDLE_MODELS, values({{"seed", {5}}, {"detail", {9}}}), {}, kOfxImageEffectContextGenerator, 1});
}

TEST(AegripAdapterDraws, Speed)
{
	const std::vector<std::pair<const char*, Moving>> clock{{"Source", clockFace}};
	expectSame({BUNDLE_AESPEEDADAPTER, values({{"p1", {0.5}}}), clock}, {BUNDLE_SPEED, values({{"speed", {0.5}}}), clock}, {.gpu = true, .time = 7});
	expectSame({BUNDLE_AESPEEDADAPTER, values({{"p1", {2}}, {"p2", {6}}}), clock}, {BUNDLE_SPEED, values({{"speed", {2}}, {"anchor", {6}}}), clock}, {.gpu = true, .time = 8});
}

TEST(AegripAdapterDraws, TheFramesAround)
{
	const std::vector<std::pair<const char*, Moving>> clock{{"Source", clockFace}};
	const auto set = [](const char* blend, const char* interval) { return values({{blend, {0.4}}, {interval, {3}}}); };
	expectSame({BUNDLE_AETEMPORALBLURADAPTER, set("p1", "p2"), clock}, {BUNDLE_RESOLVETEMPORALBLUR, set("blend", "interval"), clock}, {.gpu = true, .time = 10, .depths = {BitDepth::Float}});
	expectSame({BUNDLE_AERANDOMFRAMEACCESSADAPTER, set("p1", "p2"), clock}, {BUNDLE_RESOLVERANDOMFRAMEACCESS, set("blend", "interval"), clock}, {.time = 10, .depths = {BitDepth::Float}});
}

TEST(AegripAdapterDraws, Title)
{
	const std::vector<double> place{20, 18};
	expectSame({BUNDLE_AETITLEADAPTER, values({{"p2", place}, {"p3", {24}}, {"p4", {1, 0.5, 0}}, {"p5", {70}}})}, {BUNDLE_AETITLENATIVE, values({{"center", place}, {"size", {24}}, {"color", {1, 0.5, 0}}, {"opacity", {0.7}}})});
}

TEST(AegripAdapterDraws, Trail)
{
	const std::vector<std::pair<const char*, Moving>> clock{{"Source", clockFace}};
	expectSame({BUNDLE_AETRAILADAPTER, values({{"p2", {1}}, {"p7", {0}}}), clock}, {BUNDLE_TRAIL, values({{"shutterPhase", {1}}, {"processBlue", {0}}}), clock}, {.time = 8});
}

TEST(AegripAdapterDraws, Vignette)
{
	expectSame({BUNDLE_AEVIGNETTEADAPTER, values({{"p1", {0.8}}, {"p4", {0.3}}})}, {BUNDLE_VIGNETTE, values({{"amount", {0.8}}, {"softness", {0.3}}})}, {.gpu = true});
}

TEST(AegripAdapterDraws, Wipe)
{
	const auto inputs = [](const char* from, const char* to) { return std::vector<std::pair<const char*, Moving>>{{from, still(opaque)}, {to, still(plain({1, 0, 0, 1}))}}; };
	// AEGrip's angle starts at the top.
	expectSame({BUNDLE_AEWIPEADAPTER, values({{"p1", {40}}, {"p3", {-60}}}), inputs("Source", "p2")},
		{BUNDLE_WIPE, values({{"Transition", {0.4}}, {"angle", {30}}}), inputs("SourceFrom", "SourceTo"), kOfxImageEffectContextTransition}, {.steepness = 2});
}

// ---- the ports of FxGrip-Examples ------------------------------------------------------------------

TEST(AegripAdapterDraws, Fx3DBox)
{
	expectSame({BUNDLE_AEFX3DBOXADAPTER}, {BUNDLE_FX3DBOXNATIVE, {}, {}, kOfxImageEffectContextGenerator}, {.gpu = true});
}

TEST(AegripAdapterDraws, FxBrightness)
{
	expectSame({BUNDLE_AEFXBRIGHTNESSADAPTER, values({{"p1", {0.6}}})}, {BUNDLE_FXBRIGHTNESSNATIVE, values({{"brightness", {0.6}}})}, {.gpu = true});
}

TEST(AegripAdapterDraws, FxDynamicRegistration)
{
	expectSame({BUNDLE_AEFXDYNAMICBRIGHTNESSADAPTER, values({{"p1", {1.7}}}), source(opaque)}, {BUNDLE_FXDYNAMICREGISTRATIONNATIVE, values({{"brightness", {1.7}}}), source(opaque)}, {.gpu = true, .steepness = 2});
	// The adapter's kernel cuts the image off at its edge, and the direct version blends its last pixel. So the
	// frame has a clear margin. A smaller image is an average of more pixels in the direct version.
	const Picture framed = [](double x, double y) { return x > 3 && x < kWidth - 3 && y > 3 && y < kHeight - 3 ? opaque(x, y) : Color{}; };
	for (const double scale : {0.6, 1.75}) {
		SCOPED_TRACE(scale);
		expectSame({BUNDLE_AEFXSIMPLESCALEADAPTER, values({{"p1", {scale}}}), source(framed)}, {BUNDLE_FXDYNAMICREGISTRATIONNATIVE, values({{"scale", {scale}}}), source(framed), kOfxImageEffectContextFilter, 1}, {.gpu = true, .allowed = scale < 1 ? 0.05f : 0, .steepness = 2});
	}
}

TEST(AegripAdapterDraws, FxGradientCheckerboard)
{
	for (const double ramp : {0.0, 1.0}) {
		SCOPED_TRACE(ramp);
		expectSame({BUNDLE_AEFXGRADIENTCHECKERBOARDADAPTER, values({{"p1", {11}}, {"p7", {50}}, {"p5", {ramp}}})},
			{BUNDLE_FXGRADIENTCHECKERBOARDNATIVE, values({{"checkerSize", {11}}, {"color1", {1, 0, 0, 0.5}}, {"useGradient", {ramp}}}), {}, kOfxImageEffectContextGenerator}, {.gpu = true});
	}
}

TEST(AegripAdapterDraws, FxPictureInPicture)
{
	const auto inputs = [](const char* layer) { return std::vector<std::pair<const char*, Moving>>{{"Source", still(gradient)}, {layer, still(opaque)}}; };
	expectSame({BUNDLE_AEFXPICTUREINPICTUREADAPTER, values({{"p2", {21, 30}}, {"p3", {40}}}), inputs("p1")}, {BUNDLE_FXPICTUREINPICTURENATIVE, values({{"location", {21, 30}}, {"scale", {0.4}}}), inputs("picture")}, {.gpu = true, .steepness = 2});
}

TEST(AegripAdapterDraws, FxShape)
{
	expectSame({BUNDLE_AEFXSHAPEADAPTER, values({{"p1", {10, 8}}, {"p2", {20, 18}}, {"p3", {45, 36}}, {"p4", {6}}})},
		{BUNDLE_FXSHAPENATIVE, values({{"lowerLeft", {10, 8}}, {"upperRight", {20, 18}}, {"circleCenter", {45, 36}}, {"circleRadius", {6}}})}, {.gpu = true});
}

TEST(AegripAdapterDraws, FxSimpleColorCorrector)
{
	expectSame({BUNDLE_AEFXSIMPLECOLORCORRECTORADAPTER, values({{"p2", {0.6}}})}, {BUNDLE_FXSIMPLECOLORCORRECTORNATIVE, values({{"value", {0.6}}})}, {.gpu = true});
}

TEST(AegripAdapterDraws, FxTemporalBlur)
{
	const std::vector<std::pair<const char*, Moving>> clock{{"Source", clockFace}};
	expectSame({BUNDLE_AEFXTEMPORALBLURADAPTER, values({{"p1", {3}}}), clock}, {BUNDLE_FXTEMPORALBLURNATIVE, values({{"timeWidth", {3}}}), clock}, {.gpu = true, .time = 8});
}

TEST(AegripAdapterDraws, FxTimeCodes)
{
	const std::vector<double> place{32, 20};
	const Comparison how{.gpu = true, .time = 30};
	// Where the system lacks Menlo, each version starts with another font.
	const auto text = [&place](Instance& effect) {
		const Port direct(BUNDLE_FXTIMECODEGENERATORNATIVE, kOfxImageEffectContextGenerator, project());
		pickFont(effect, "p1", shownFont(*direct.operator->(), "font"));
		values({{"p3", {12}}, {"p4", place}})(effect);
	};
	expectSame({BUNDLE_AEFXTIMECODEGENERATORADAPTER, text}, {BUNDLE_FXTIMECODEGENERATORNATIVE, values({{"fontSize", {12}}, {"location", place}}), {}, kOfxImageEffectContextGenerator}, how);
	expectSame({BUNDLE_AEFXTIMECODEFILTERADAPTER, text}, {BUNDLE_FXTIMECODEGENERATORNATIVE, values({{"fontSize", {12}}, {"location", place}}), {{"Source", still(gradient)}}, kOfxImageEffectContextFilter, 1}, how);
	const auto inputs = [](const char* well) { return std::vector<std::pair<const char*, Moving>>{{"Source", still(gradient)}, {well, still(opaque)}}; };
	expectSame({BUNDLE_AEFXTIMECODEIMAGEWELLADAPTER, text, inputs("p7")}, {BUNDLE_FXTIMECODEGENERATORNATIVE, values({{"fontSize", {12}}, {"location", place}}), inputs("well"), kOfxImageEffectContextFilter, 2}, how);
}

// ---- what the effects do beside a frame ------------------------------------------------------------

TEST(AegripAdapterActs, TheUserDrawsACutout)
{
	const Sample sample(BUNDLE_AECUTOUTADAPTER, plain({1, 1, 1, 1}));
	EXPECT_LT(worst(at(sample.render(), 2, 2), {1, 1, 1, 1}), 1e-5f) << "without a path the frame is whole";
	sample.change("p1control", {1});
	for (const Point2D& corner : {Point2D{10, 10}, {50, 10}, {50, 40}, {10, 40}, {10, 10}}) {
		EXPECT_EQ(sample->overlayPenDown(corner), kOfxStatOK);
		sample->overlayPenUp(corner);
	}
	const RenderResult cut = sample.render();
	EXPECT_LT(worst(at(cut, 30, 20), {1, 1, 1, 1}), 1e-5f);
	EXPECT_EQ(at(cut, 2, 2)[3], 0);
	EXPECT_EQ(at(cut, 55, 20)[3], 0);
}

TEST(AegripAdapterActs, ButtonsShowTheirTexts)
{
	for (const auto& [bundle, button, word] : {std::tuple(BUNDLE_AECHECKOUTADAPTER, "options", ""), std::tuple(BUNDLE_AEPARAMARAMAADAPTER, "p8", "ressed"), std::tuple(BUNDLE_AEPORTABLEADAPTER, "p2", "This is ")}) {
		SCOPED_TRACE(button);
		const Sample sample(bundle);
		sample.press(button);
		ASSERT_FALSE(sample->messages().empty());
		EXPECT_NE(sample->messages().back().find(word), std::string::npos) << sample->messages().back();
	}
}

TEST(AegripAdapterActs, AModeShowsItsControls)
{
	const Sample sample(BUNDLE_AESUPERVISORADAPTER, plain({1, 1, 1, 0.5f}));
	sample.press("p1");
	EXPECT_TRUE(sample.hidden("p3"));
	EXPECT_TRUE(sample.hidden("p4"));
	sample.change("p1", {1});
	EXPECT_FALSE(sample.hidden("p3"));
	EXPECT_FALSE(sample.hidden("p4"));
	sample.change("p5", {1});
	EXPECT_EQ(sample.number("p4"), 50);
}

TEST(AegripAdapterActs, AnAnalysisEvensOutTheFrames)
{
	const Port effect(BUNDLE_AEFXBRIGHTNESSANALYSISADAPTER, kOfxImageEffectContextFilter, [] { Project p = project(); p.lastFrame = 20; return p; }());
	const auto play = [&effect] {
		effect->setInputSource("Source", [](Time time) {
			const auto level = static_cast<float>(0.2 + time / 40);
			return image(plain({level, level, level, 1}), {});
		});
	};
	play();
	ASSERT_EQ(effect->instanceChanged("p2"), kOfxStatOK);
	for (const Time time : {0.0, 10.0, 20.0}) {
		RenderRequest request;
		request.time = time;
		const RenderResult frame = effect->render(request);
		ASSERT_TRUE(frame.ok());
		EXPECT_NEAR(at(frame, 10, 10)[0], 0.5f, 2e-3f) << time;
	}
}

TEST(AegripAdapterActs, APresetWritesKeyframes)
{
	const Port effect(BUNDLE_AEFXDYNAMICBRIGHTNESSADAPTER, kOfxImageEffectContextFilter, project());
	effect->setInput("Source", image(plain({0.8f, 0.4f, 0.2f, 1}), {}));
	const auto choose = [&effect](double row) {
		effect->setParam("p2", {row});
		ASSERT_EQ(effect->instanceChanged("p2"), kOfxStatOK);
	};
	const auto red = [&effect](Time time) {
		RenderRequest request;
		request.time = time;
		return at(effect->render(request), 10, 10)[0];
	};
	choose(1);
	EXPECT_NEAR(red(0), 0.8f, 1e-5f);
	EXPECT_NEAR(red(50), 0.4f, 0.01f);
	EXPECT_NEAR(red(100), 0, 0.01f);
	choose(0);
	EXPECT_NEAR(red(50), 0.8f, 1e-5f);
}

TEST(AegripAdapterActs, TitlesButtonsWriteAndRemoveAFade)
{
	const Sample sample(BUNDLE_AETITLEADAPTER);
	sample.press("p6");
	EXPECT_EQ(sample->param("p5")->keyTimes().size(), 4u);
	EXPECT_EQ(sample->param("p5")->numericValueAt(0).front(), 0);
	sample.press("p7");
	EXPECT_TRUE(sample->param("p5")->keyTimes().empty());
	EXPECT_EQ(sample.number("p5"), 100);
}

TEST(AegripAdapterActs, ALookSetsTheCurves)
{
	const Sample sample(BUNDLE_AEGRADEADAPTER, plain({0, 0.5f, 1, 1}));
	EXPECT_LT(worst(at(sample.render(), 9, 9), {0, 0.5f, 1, 1}), 2e-3f);
	sample.change("p2", {2});
	const Color faded = at(sample.render(), 9, 9);
	EXPECT_GT(faded[0], 0.05f);
	EXPECT_LT(faded[2], 0.95f);
}

TEST(AegripAdapterActs, LightLeakShowsItsClipOnceItIsMade)
{
	const Sample sample(BUNDLE_AELIGHTLEAKADAPTER, plain({0.1f, 0.1f, 0.1f, 1}));
	EXPECT_NEAR(at(sample.render(), 1, 20)[0], 0.1f, 1e-5f);
	sample.press("p1");
	float lit = 0;
	for (int i = 0; i < 1000 && lit < 0.5f; ++i) {
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
		lit = at(sample.render(), 1, 20)[0];
	}
	EXPECT_NEAR(lit, 1.1f, 0.02f);
	EXPECT_NEAR(at(sample.render(), kWidth - 2, 20)[0], 0.1f, 1e-3f);
}

TEST(AegripAdapterActs, TheScenesMoveTheSameInAnyOrder)
{
	for (const auto& [bundle, early, late] : {std::tuple(BUNDLE_AEBOUNCEADAPTER, 0.0, 20.0), std::tuple(BUNDLE_AESNOWADAPTER, 0.0, 24.0)}) {
		SCOPED_TRACE(bundle);
		for (const GpuApi api : {GpuApi::None, GpuApi::Metal, GpuApi::OpenCL, GpuApi::Cuda}) {
			const Sample sample(bundle);
			const auto frame = [&](Time time) {
				RenderRequest request;
				request.time = time;
				request.gpu = api;
				return sample.render(request);
			};
			const RenderResult last = frame(late);
			EXPECT_GT(difference(frame(early), last), 0.1f);
			EXPECT_EQ(difference(last, frame(late)), 0);
			RenderRequest cpu;
			cpu.time = late;
			EXPECT_LT(difference(sample.render(cpu), last), 1e-3f) << toString(api);
		}
	}
}

TEST(AegripAdapterActs, VectorScaleKeepsTheVectorsOfATransparentPixel)
{
	Sample sample(BUNDLE_AEVECTORSCALEADAPTER, plain({3, -4, 0.5f, 0}));
	sample.straight = true;
	sample->setParam("p1", {2});
	RenderRequest request;
	request.premultiplication = Premultiplication::Unpremultiplied;
	const Color scaled = at(sample.render(request), 9, 9);
	EXPECT_FLOAT_EQ(scaled[0], 6);
	EXPECT_FLOAT_EQ(scaled[1], -4);
}

TEST(AegripAdapterActs, TheCorrectorSpeaksGerman)
{
#if defined(_WIN32)
	_putenv_s("OFXGRIP_LANGUAGE", "de");
#else
	setenv("OFXGRIP_LANGUAGE", "de", 1);
#endif
	const Sample sample(BUNDLE_AEFXSIMPLECOLORCORRECTORADAPTER);
	EXPECT_EQ(sample->param("p2")->props().getString(kOfxPropLabel), "Helligkeit");
#if defined(_WIN32)
	_putenv_s("OFXGRIP_LANGUAGE", "");
#else
	unsetenv("OFXGRIP_LANGUAGE");
#endif
}
