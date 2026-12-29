// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Sharpens with the four neighbors of a pixel. The native forms of Convolutrix and Paramarama share it.
#pragma once

#include <ofxgrip/core/PixelF.hpp>
#include <ofxgrip/ofx/effect/ImageEffect.hpp>

#include <algorithm>

namespace neighbor_sharpen {

/*! The rendered region and one pixel around it, in canonical coordinates. */
inline ofxgrip::ClipRegions regions(const ofxgrip::RegionArgs& args, const ofxgrip::RenderSnapshot& snapshot)
{
	return {{ofxgrip::kClipSource, ofxgrip::grownByPixels(args.regionOfInterest, {1, 1}, args.renderScale, snapshot.info().pixelAspect)}};
}

/*! A pixel with the weight `center`, and the rest of 1 split over its neighbors. An edge pixel stands
    for its missing neighbor. The alpha stays: a sharpened alpha would leave the range from 0 to 1. */
inline ofxgrip::PixelF at(const ofxgrip::ImageView& image, int x, int y, float center)
{
	using ofxgrip::PixelF;
	const auto read = [&](int px, int py) { return ofxgrip::readPixel(image, px, py, ofxgrip::PixelEdge::Clamp); };
	const PixelF in = read(x, y);
	const PixelF left = read(x - 1, y);
	const PixelF right = read(x + 1, y);
	const PixelF below = read(x, y - 1);
	const PixelF above = read(x, y + 1);
	const bool clips = image.desc.depth == ofxgrip::BitDepth::UInt8 || image.desc.depth == ofxgrip::BitDepth::UInt16;
	const auto sharpen = [&](float PixelF::*c) {
		const float out = in.*c * center + (left.*c + right.*c + below.*c + above.*c) * (1 - center) / 4;
		return clips ? std::clamp(out, 0.0f, 1.0f) : out;
	};
	return {sharpen(&PixelF::r), sharpen(&PixelF::g), sharpen(&PixelF::b), in.a};
}

}  // namespace neighbor_sharpen
