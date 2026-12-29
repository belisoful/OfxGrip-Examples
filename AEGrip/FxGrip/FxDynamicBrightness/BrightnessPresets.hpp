// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// The levels behind each entry of the Presets menu. Both ports share them.
#pragma once

#include <span>

/*! The brightness at equal steps from the start of the layer to its end. The first entry, Custom, has none. */
inline std::span<const double> brightnessPreset(int entry)
{
	static constexpr double kFadeToBlack[] = {1, 0};
	static constexpr double kFadeFromBlack[] = {0, 1};
	static constexpr double kDipToBlack[] = {1, 0, 1};
	static constexpr double kDipToWhite[] = {1, 100, 1};
	switch (entry) {
	case 1: return kFadeToBlack;
	case 2: return kFadeFromBlack;
	case 3: return kDipToBlack;
	case 4: return kDipToWhite;
	default: return {};
	}
}
