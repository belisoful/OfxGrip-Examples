// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Grade: levels and curves with looks.
//
// Shows two values of the tools' own types in custom parameters, their editors in the plug-in's window, and a
// kernel that reads the curves as a texture. `ActionMenu` writes the looks that come with the effect. A user
// saves a look of their own as a preset of the host, which holds every parameter.
#include "Look.hpp"

#include <ofxgrip/core/CurveSetEditor.hpp>
#include <ofxgrip/core/HistogramEditor.hpp>
#include <ofxgrip/ofx/archetypes/KernelImageEffect.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/features/ActionMenu.hpp>
#include <ofxgrip/ofx/features/EffectWindow.hpp>

using namespace ofxgrip;

OFXGRIP_DECLARE_KERNEL(GradeKernel);

namespace {

class Grade final : public KernelImageEffect {
public:
	Grade() : KernelImageEffect(programs()) {}

	Error changed(const InstanceChangedArgs& change) override
	{
		if (!change.isClip && change.name == editCurves_.name) {
			return show(curves_, curves_->preferredSize());
		}
		if (!change.isClip && change.name == editLevels_.name) {
			return show(levels_, {320, 220});
		}
		// An undo and a look change what an open editor shows.
		showValues();
		return Error::none();
	}
	Error created() override
	{
		curves_ = std::make_shared<CurveSetEditor>(look::channels());
		curves_->onCommit = [this](const CurveSet& set) { write(curvesValue_, set.toText(), "Edit Curves"); };
		levels_ = std::make_shared<HistogramEditor>();
		levels_->onCommit = [this](const HistogramLevels& levels) { write(levelsValue_, levels.toText(), "Edit Levels"); };
		return Error::none();
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Grade (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
	}
	void declare(ContextDescriptor& context) override
	{
		ParamSetDescriptor& params = context.params();
		context.add<ActionMenu>("looks", "Looks", std::vector<std::string>{"Apply a Look", "Neutral", "Faded"}, [this](ImageEffect&, std::size_t row) {
			if (Error e = this->params().set(curvesValue_, (row == 2 ? look::faded() : CurveSet{}).toText())) {
				return e;
			}
			return this->params().set(levelsValue_, HistogramLevels{}.toText());
		});
		levelsValue_ = params.addCustom("levels").label("Levels").defaultValue(HistogramLevels{}.toText());
		editLevels_ = params.addPushButton("editLevels").label("Edit Levels");
		editCurves_ = params.addPushButton("editCurves").label("Edit Curves");
		window_ = &context.add<EffectWindow>();
	}
	void computeValues(const KernelProgram& program, const RenderSnapshot& snapshot, KernelValueMap& values) const override
	{
		HistogramLevels levels;
		static_cast<void>(HistogramLevels::fromText(levelsValue_.in(snapshot), levels));
		for (const auto& [key, value] : look::levelValues(levels)) {
			setKernelValue(values, program.metadata, key, value);
		}
	}

private:
	static const KernelPrograms& programs()
	{
		static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(GradeKernel))});
		return kernels;
	}
	/*! The window writes outside any action, so it holds an edit open. The edit is one undo step. */
	void write(const StringParam& param, const std::string& text, const char* name)
	{
		const ParamSet::Edit undo(params(), name);
		static_cast<void>(params().set(param, text));
	}
	void showValues()
	{
		CurveSet set;
		static_cast<void>(CurveSet::fromText(params().get(curvesValue_), set));
		curves_->setCurves(set);
		HistogramLevels levels;
		static_cast<void>(HistogramLevels::fromText(params().get(levelsValue_), levels));
		levels_->setLevels(levels);
	}
	Error show(const std::shared_ptr<ViewContent>& editor, WindowSize size)
	{
		showValues();
		window_->setContentView(makeContentView(editor, size));
		return window_->present(size, {size.width * 3, size.height * 2});
	}

	/*! The kernel declares it. */
	const StringParam curvesValue_{{"curves", 1}};
	StringParam levelsValue_;
	ParamHandle editLevels_;
	ParamHandle editCurves_;
	EffectWindow* window_{nullptr};
	std::shared_ptr<CurveSetEditor> curves_;
	std::shared_ptr<HistogramEditor> levels_;
};

void registerEffects()
{
	registerEffect<Grade>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.grade.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
