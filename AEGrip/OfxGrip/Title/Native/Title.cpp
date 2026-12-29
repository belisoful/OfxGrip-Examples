// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Title: draws a line of text over its source.
//
// Shows what a native effect does with a text and with keyframes:
// - `textArea` centers the text on a point the user moves, and `drawText` draws it there, sharp at every
//   resolution.
// - `ParamSet::setKeys` writes a fade over the clip at a click, and takes it away.
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/effect/RenderComposite.hpp>

#include <cmath>

using namespace ofxgrip;

namespace {

class Title final : public FilterEffect {
public:
	Error changed(const InstanceChangedArgs& change) override
	{
		if (change.isClip) {
			return Error::none();
		}
		if (change.name == fade_.name) {
			// The fade takes the first and the last tenth of the clip.
			const auto [first, last] = host().time().timeBounds();
			std::vector<std::pair<Time, double>> keys;
			for (const auto& [place, value] : {std::pair{0.0, 0.0}, {0.1, 1.0}, {0.9, 1.0}, {1.0, 0.0}}) {
				keys.emplace_back(std::round(first + (last - first) * place), value);
			}
			return params().setKeys(opacity_, keys);
		}
		if (change.name == noFade_.name) {
			if (Error e = params().setKeys(opacity_, {})) {
				return e;
			}
			return params().set(opacity_, 1);
		}
		return Error::none();
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Title (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
	}
	void declare(ContextDescriptor& context) override
	{
		ParamSetDescriptor& params = context.params();
		text_ = params.addString("text").label("Text").defaultValue("Title");
		center_ = params.addDouble2D("center").label("Center").doubleType(DoubleType::XYAbsolute).defaultCoordinates(CoordinateSystem::Normalised).defaultValue({0.5, 0.5});
		size_ = params.addDouble("size").label("Size").range(1, 2000).displayRange(1, 500).defaultValue(120);
		color_ = params.addRGB("color").label("Color").defaultValue({1, 1, 1});
		opacity_ = params.addDouble("opacity").label("Opacity").range(0, 1).displayRange(0, 1).defaultValue(1);
		fade_ = params.addPushButton("fade").label("Fade In and Out");
		noFade_ = params.addPushButton("noFade").label("Remove Fade");
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		if (Error e = forEachPixel(frame, [&](int x, int y) { return readPixel(source.view, x, y); })) {
			return e;
		}
		const RenderSnapshot& snapshot = frame.snapshot;
		const RGB color = color_.in(snapshot);
		TextStyle style;
		style.size = size_.in(snapshot);
		style.color = {color.r, color.g, color.b, opacity_.in(snapshot)};
		const std::string text = text_.in(snapshot);
		return drawText(frame, text, style, textArea(text, style, center_.in(snapshot)));
	}

private:
	StringParam text_;
	Double2DParam center_;
	DoubleParam size_;
	RGBParam color_;
	DoubleParam opacity_;
	ParamHandle fade_;
	ParamHandle noFade_;
};

void registerEffects()
{
	registerEffect<Title>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.title.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
