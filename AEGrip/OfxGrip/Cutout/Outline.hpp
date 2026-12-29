// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// How much of a pixel lies inside a closed outline. Both ports of Cutout share it.
#pragma once

#include <ofxgrip/core/Types.hpp>

#include <cstddef>
#include <vector>

namespace outline {

/*! Whether a point is inside, by the crossings to its right. */
inline bool contains(const std::vector<ofxgrip::Point2D>& points, double x, double y)
{
	bool in = false;
	for (std::size_t i = 1; i < points.size(); ++i) {
		const ofxgrip::Point2D& a = points[i - 1];
		const ofxgrip::Point2D& b = points[i];
		if ((a.y > y) != (b.y > y) && x < a.x + (y - a.y) / (b.y - a.y) * (b.x - a.x)) {
			in = !in;
		}
	}
	return in;
}

/*! The covered part of the pixel at (x, y), from 0 to 1. Sixteen samples smooth the edge. */
inline float coverage(const std::vector<ofxgrip::Point2D>& points, int x, int y)
{
	int hits = 0;
	for (int row = 0; row < 4; ++row) {
		for (int column = 0; column < 4; ++column) {
			hits += contains(points, x + (column + 0.5) / 4, y + (row + 0.5) / 4) ? 1 : 0;
		}
	}
	return static_cast<float>(hits) / 16;
}

}  // namespace outline
