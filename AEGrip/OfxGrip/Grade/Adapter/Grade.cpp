// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Grade: levels and curves with presets.
//
// Shows two parameters of the tools' own types with their editors in the rows, and a kernel that reads the
// curves as a texture. A menu writes the look that comes with the effect. A user saves a look of their own as
// an animation preset, which is After Effects' own way and holds every parameter.
#include "Look.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>
#include <ofxgrip/adapters/aegrip/features/MenuFeature.hpp>
#include <ofxgrip/adapters/aegrip/ValueControls.hpp>

#include <memory>

OFXGRIP_DECLARE_KERNEL(GradeKernel);

using namespace ofxgrip::aegrip;

namespace {

/*! The looks that come with the effect. */
class Looks final : public MenuFeature {
public:
	Looks() : MenuFeature(2, "Looks") {}
	CurvesParam curves;
	HistogramParam levels;

protected:
	std::vector<PopupEntry> rows() const override { return {{"title", "Apply a Look"}, {"neutral", "Neutral"}, {"faded", "Faded"}}; }
	Error picked(const std::string& key, ParamChange& change) const override
	{
		if (Error error = change.set(curves, CurvesValue{key == "faded" ? look::faded() : CurveSet{}})) {
			return error;
		}
		return change.set(levels, HistogramValue{});
	}
};

class Grade final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Grade (AEGrip)";
		descriptor.matchName = "BELI Grade N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.everyPixelIndependent = true;
		descriptor.rendersOnGpu = true;
		looks_ = &descriptor.add<Looks>();
	}
	void declareParams(ParamDeclarations& params) override
	{
		const WindowSize curves = curvesRow(look::channels().size());
		levels_ = params.arbitrary<HistogramValue>(4, "Levels").control(static_cast<int>(kHistogramRow.width), static_cast<int>(kHistogramRow.height));
		curves_ = params.arbitrary<CurvesValue>(1, "Curves").control(static_cast<int>(curves.width), static_cast<int>(curves.height));
		looks_->curves = curves_;
		looks_->levels = levels_;
	}
	Error render(const RenderFrame& frame) const override
	{
		return kernel_.run(frame, {
			.inputs = look::levelValues(frame.value(levels_).data),
			.pictures = {{"curves", std::make_shared<const ImageBuffer>(curveSetImage(frame.value(curves_).data, look::channels()))}},
		});
	}
	std::unique_ptr<EffectControl> createControl(ParameterId id, UiParameters& params) const override
	{
		if (id == levels_.id) {
			return makeHistogramControl(params, access(params, levels_));
		}
		return id == curves_.id ? makeCurvesControl(params, look::channels(), access(params, curves_)) : nullptr;
	}

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(GradeKernel), KernelAlpha::Premultiplied};
	Looks* looks_{nullptr};
	HistogramParam levels_;
	CurvesParam curves_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Grade, "com.belisoful.ofxgrip.examples.aegrip.grade.adapter")
