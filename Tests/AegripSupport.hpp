// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Pictures, a port with a picture on its source, and the checks that hold for every port of AEGrip-Examples.
// Places count from the upper left corner and colors are straight, as in AEGrip-Examples' own tests.
#pragma once

#include "PortSupport.hpp"

#include <vector>

namespace ports {

inline constexpr int kWidth = 64;
inline constexpr int kHeight = 48;

/*! A straight color at a place from the upper left corner, at full resolution. */
using Picture = std::function<Color(double, double)>;

inline Color gradient(double x, double y)
{
	const auto u = static_cast<float>(x / kWidth);
	const auto v = static_cast<float>(y / kHeight);
	return {u, v, 0.5f, 0.25f + 0.75f * v};
}

inline Picture plain(const Color& color)
{
	return [color](double, double) { return color; };
}

inline Color premultiplied(const Color& c) { return {c[0] * c[3], c[1] * c[3], c[2] * c[3], c[3]}; }

inline float worst(const Color& a, const Color& b)
{
	float most = 0;
	for (std::size_t c = 0; c < 4; ++c) {
		most = std::max(most, std::abs(a[c] - b[c]));
	}
	return most;
}

inline float tolerance(BitDepth depth)
{
	switch (depth) {
	case BitDepth::UInt8: return 2.1f / 255;
	case BitDepth::UInt16: return 2.1f / 32768;
	case BitDepth::Half: return 2e-3f;
	default: return 2e-5f;
	}
}

inline const std::vector<BitDepth> kDepths{BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};

inline Project project()
{
	Project p;
	p.width = kWidth;
	p.height = kHeight;
	p.lastFrame = 100;
	return p;
}

inline int scaled(int size, double scale) { return static_cast<int>(size * scale); }

/*! A picture in a request's depth and resolution. `part`, if not empty, is all of it the image holds. */
inline std::shared_ptr<ImageBuffer> image(const Picture& picture, const RenderRequest& request, bool straight = false, int width = kWidth, int height = kHeight, RectI part = {})
{
	ImageDesc desc;
	desc.regionOfDefinition = {0, 0, scaled(width, request.renderScale.x), scaled(height, request.renderScale.y)};
	desc.bounds = part.empty() ? desc.regionOfDefinition : part;
	desc.depth = request.depth;
	desc.renderScale = request.renderScale;
	desc.premultiplication = straight ? Premultiplication::Unpremultiplied : Premultiplication::Premultiplied;
	auto out = std::make_shared<ImageBuffer>(desc);
	for (int y = desc.bounds.y1; y < desc.bounds.y2; ++y) {
		for (int x = desc.bounds.x1; x < desc.bounds.x2; ++x) {
			const Color color = picture((x + 0.5) / request.renderScale.x, height - (y + 0.5) / request.renderScale.y);
			const Color stored = straight ? color : premultiplied(color);
			for (std::size_t c = 0; c < 4; ++c) {
				writeComponent(out->view().pixel(x, y), desc.depth, c, stored[c]);
			}
		}
	}
	return out;
}

/*! One port with a picture on its source. */
class Sample {
public:
	explicit Sample(const char* bundle, Picture picture = gradient, const char* context = kOfxImageEffectContextFilter) : port_(bundle, context, project()), picture_(std::move(picture)) {}

	Instance* operator->() const { return port_.operator->(); }
	const Port& port() const { return port_; }
	bool straight{false};

	RenderResult render(const RenderRequest& request = {}) const { return render(*port_.operator->(), request); }
	RenderResult render(Instance& instance, const RenderRequest& request) const
	{
		instance.setInput("Source", image(picture_, request, straight));
		RenderResult result = instance.render(request);
		EXPECT_TRUE(result.ok());
		return result;
	}
	/*! Renders a part from no more of the source than the effect asked for. */
	RenderResult renderPart(const RectI& window) const
	{
		RenderRequest request;
		request.window = window;
		std::map<std::string, RectD> regions;
		static_cast<void>(port_->regionsOfInterest(0, {1, 1}, {static_cast<double>(window.x1), static_cast<double>(window.y1), static_cast<double>(window.x2), static_cast<double>(window.y2)}, regions));
		const RectI asked = toPixels(regions["Source"], {1, 1}, 1);
		const RectI part{std::max(asked.x1, 0), std::max(asked.y1, 0), std::min(asked.x2, kWidth), std::min(asked.y2, kHeight)};
		port_->setInput("Source", image(picture_, request, straight, kWidth, kHeight, part));
		RenderResult result = port_->render(request);
		EXPECT_TRUE(result.ok());
		return result;
	}
	void press(const char* name) const
	{
		const OfxStatus status = port_->instanceChanged(name);
		EXPECT_TRUE(status == kOfxStatOK || status == kOfxStatReplyDefault) << status;
	}
	/*! Sets a parameter as the user does. */
	void change(const char* name, const std::vector<double>& to) const
	{
		port_->setParam(name, to);
		press(name);
	}
	double number(const char* name, std::size_t dimension = 0) const { return port_->param(name)->numericValueAt(0).at(dimension); }
	bool hidden(const char* name) const { return port_->param(name)->props().getInt(kOfxParamPropSecret, 0) != 0; }

private:
	Port port_;
	Picture picture_;
};

/*! The premultiplied color at a place from the upper left corner of the picture. */
inline Color at(const RenderResult& result, int x, int y, int height = kHeight)
{
	Color color{};
	for (std::size_t c = 0; c < 4; ++c) {
		color[c] = value(result.image, x, height - 1 - y, c);
	}
	return color;
}

/*! Draws at every depth, and compares a pixel in the middle with a straight color. */
inline void expectColor(const Sample& sample, const Color& expected, float allowed = 2.1f / 255)
{
	for (const BitDepth depth : kDepths) {
		RenderRequest request;
		request.depth = depth;
		EXPECT_LT(worst(at(sample.render(request), 30, 20), premultiplied(expected)), allowed) << toString(depth);
	}
}

/*! The largest difference from a float frame. An integer frame holds no straight color outside of 0 and 1. */
inline float differenceFrom(const RenderResult& exact, const RenderResult& result)
{
	const bool clips = result.image.desc().depth == BitDepth::UInt8 || result.image.desc().depth == BitDepth::UInt16;
	const RectI bounds = result.image.desc().bounds;
	if (exact.image.desc().bounds != bounds) {
		return INFINITY;
	}
	float most = 0;
	for (int y = bounds.y1; y < bounds.y2; ++y) {
		for (int x = bounds.x1; x < bounds.x2; ++x) {
			for (std::size_t c = 0; c < 4; ++c) {
				const float expected = value(exact.image, x, y, c);
				most = std::max(most, std::abs(value(result.image, x, y, c) - (clips ? std::clamp(expected, 0.0f, value(exact.image, x, y, 3)) : expected)));
			}
		}
	}
	return most;
}

/*! What holds for every sample: it draws on every path, its depths and APIs and tiles agree, a part from
    the region it asked for equals the frame, straight sources look the same, and a saved copy draws the
    same picture. `steepness` is how many times larger a rounded input makes an error in the output. */
inline void expectSoundExample(const char* bundle, bool rendersOnGpu = false, const std::function<void(const Sample&)>& prepare = {}, float steepness = 1, const std::vector<BitDepth>& depths = kDepths)
{
	Sample sample(bundle);
	if (prepare) {
		prepare(sample);
	}
	std::map<double, RenderResult> exact;
	for (const double scale : {1.0, 0.5}) {
		RenderRequest request;
		request.renderScale = {scale, scale};
		exact.emplace(scale, sample.render(request));
	}
	std::map<std::pair<BitDepth, double>, RenderResult> whole;
	ApiCount count;
	onEveryPath(depths, [&](const RenderRequest& request) {
		RenderResult result = sample.render(request);
		count.add(result);
		expectCuda(request, result);
		ASSERT_FALSE(result.wasIdentity);
		EXPECT_LT(differenceFrom(exact.at(request.renderScale.x), result), std::max(tolerance(request.depth) * (request.depth == BitDepth::Float ? 1 : steepness), result.gpu == GpuApi::None ? 0.0f : 2e-4f));
		if (result.gpu != GpuApi::None) {
			return;
		}
		const std::pair key(request.depth, request.renderScale.x);
		if (request.tileSize == 0) {
			whole.insert_or_assign(key, std::move(result));
		} else {
			EXPECT_EQ(difference(result, whole.at(key)), 0) << "tiles differ from the whole frame";
		}
	});
#if defined(__APPLE__)
	EXPECT_EQ(count.on(GpuApi::Metal) > 0, rendersOnGpu);
	EXPECT_EQ(count.on(GpuApi::OpenCL) > 0, rendersOnGpu);
#else
	static_cast<void>(rendersOnGpu);
#endif

	const RenderResult& full = exact.at(1.0);
	const RectI window{25, 15, 40, 30};
	const RenderResult part = sample.renderPart(window);
	for (int y = window.y1; y < window.y2; ++y) {
		for (int x = window.x1; x < window.x2; ++x) {
			for (std::size_t c = 0; c < 4; ++c) {
				ASSERT_NEAR(value(part.image, x, y, c), value(full.image, x, y, c), 1e-6f) << x << "," << y;
			}
		}
	}

	sample.straight = true;
	RenderRequest straight;
	EXPECT_LT(difference(sample.render(straight), full), 1e-5f) << "a straight source";
	straight.premultiplication = Premultiplication::Unpremultiplied;
	const RenderResult divided = sample.render(straight);
	for (int y = 0; y < kHeight; ++y) {
		for (int x = 0; x < kWidth; ++x) {
			ASSERT_LT(worst(premultiplied(at(divided, x, y)), at(full, x, y)), 1e-5f) << "a straight source and output at " << x << "," << y;
		}
	}
	sample.straight = false;

	sample->prepareToSave();
	const std::unique_ptr<Instance> again = sample.port().host().createInstance(kOfxImageEffectContextFilter, project(), {}, [&](minihost::ParamSet& set) { sample->copySavedTo(set); });
	ASSERT_NE(again, nullptr);
	EXPECT_EQ(difference(sample.render(*again, {}), full), 0) << "a saved copy";

	const Sample general(bundle, gradient, kOfxImageEffectContextGeneral);
	if (prepare) {
		prepare(general);
	}
	EXPECT_EQ(difference(general.render(), full), 0) << "the General context";
}

}  // namespace ports
