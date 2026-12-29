// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// The cells of HistoGrid: how they are measured and shown. A test drives them without a host.
#pragma once

#include <ofxgrip/core/PixelF.hpp>
#include <ofxgrip/core/ViewContent.hpp>

#include <algorithm>
#include <array>
#include <cstddef>

namespace cell_grid {

using namespace ofxgrip;

inline constexpr int kAcross = 10;
inline constexpr int kDown = 10;
inline constexpr double kSide = 200;

/*! The colors of the cells, row by row from the top left. */
struct CellGrid {
	std::array<RGB, kAcross * kDown> cells{};

	RGB& cell(int column, int row) { return cells[static_cast<std::size_t>(row * kAcross + column)]; }
	const RGB& cell(int column, int row) const { return cells[static_cast<std::size_t>(row * kAcross + column)]; }
};

/*! The mean color of each cell, without the alpha product. The image covers `whole`. */
inline CellGrid measure(const ImageView& image, const RectI& whole)
{
	const bool divides = image.desc.premultiplication == Premultiplication::Premultiplied;
	CellGrid grid;
	for (int row = 0; row < kDown; ++row) {
		for (int column = 0; column < kAcross; ++column) {
			RGB sum;
			int count = 0;
			for (int down = row * whole.height() / kDown; down < (row + 1) * whole.height() / kDown; ++down) {
				for (int x = column * whole.width() / kAcross; x < (column + 1) * whole.width() / kAcross; ++x, ++count) {
					const PixelF in = readPixel(image, whole.x1 + x, whole.y2 - 1 - down);
					const double alpha = divides && in.a > 0 ? static_cast<double>(in.a) : 1.0;
					sum = {sum.r + in.r / alpha, sum.g + in.g / alpha, sum.b + in.b / alpha};
				}
			}
			const double n = std::max(count, 1);
			grid.cell(column, row) = {sum.r / n, sum.g / n, sum.b / n};
		}
	}
	return grid;
}

/*! Shows the cells. */
class GridView final : public ViewContent {
public:
	void setGrid(const CellGrid& grid)
	{
		grid_ = grid;
		redraw();
	}
	void draw(DrawKit& kit) override
	{
		const Point2D step{size().width / kAcross, size().height / kDown};
		for (int row = 0; row < kDown; ++row) {
			for (int column = 0; column < kAcross; ++column) {
				const RGB& color = grid_.cell(column, row);
				const Point2D low{column * step.x, size().height - (row + 1) * step.y};
				kit.setColor({static_cast<float>(color.r), static_cast<float>(color.g), static_cast<float>(color.b), 1});
				kit.rectangle(low, {low.x + step.x, low.y + step.y});
			}
		}
	}

private:
	CellGrid grid_;
};

}  // namespace cell_grid
