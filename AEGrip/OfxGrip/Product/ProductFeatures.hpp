// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// What a plug-in for sale has around its picture. Both ports of Product add it.
//
// - `Versioning`: a project saved by version 1 keeps its look.
// - `Licensing`: a trial, after which the frames carry a watermark.
// - `About`: a menu with a link and a text.
// - `Debug`: a menu that shows the hidden controls and forces a license status. A product leaves it out of
//   its release build.
#pragma once

#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/features/About.hpp>
#include <ofxgrip/adapters/aegrip/features/Debug.hpp>
#include <ofxgrip/adapters/aegrip/features/Licensing.hpp>
#include <ofxgrip/adapters/aegrip/features/Versioning.hpp>
#include <ofxgrip/adapters/aegrip/SystemServices.hpp>

#include <memory>
#include <set>
#include <string>
#include <vector>

namespace product {

inline constexpr ofxgrip::aegrip::Version kVersion{2, 0, 0};

enum : ofxgrip::aegrip::ParameterId {
	/*! The gain of version 1. The parameter stays hidden, so that a project keeps its value. */
	kOldGain = 1,
	kGain = 2,
	kClips = 3,
};

inline void addFeatures(ofxgrip::aegrip::EffectDescriptor& descriptor, const std::string& identifier)
{
	using namespace ofxgrip::aegrip;
	const auto paths = std::make_shared<SystemPaths>(identifier);

	// Version 1 always clipped to white.
	descriptor.add<Versioning>(StoredVersion{2, kVersion}, std::vector<SchemaMoves>{{1, {{kOldGain, kGain}}}},
	                           [](const StoredVersion& from, const StoredVersion&, MigrationValues& values) {
		                           return from.schema < 2 ? values.write(kClips, {Value(true), nullptr}) : Error::none();
	                           });

	LicensingSpec license;
	license.provider = "trial";
	license.settings["days"] = Value(14);
	Licensing& licensing = descriptor.add<Licensing>(license, LicensedProduct{identifier, "Product", kVersion}, paths);

	AboutMenu about;
	about.mainText = "Product 2.0";
	about.entries.push_back({.label = "Website", .url = "https://example.com/product"});
	about.entries.push_back({.kind = AboutEntry::Kind::Dialog, .label = "Credits", .dialogText = "Made with AEGrip."});
	descriptor.add<About>(about, paths);
	descriptor.add<Debug>(std::set<ParameterId>{}, &licensing);
}

}  // namespace product
