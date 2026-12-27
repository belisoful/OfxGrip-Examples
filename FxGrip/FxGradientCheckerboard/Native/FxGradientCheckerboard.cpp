// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxGradientCheckerboard as a native OpenFX generator. The base class adds the size the user picks.
#include "GradientWindow.hpp"

#include <ofxgrip/ofx/archetypes/KernelImageEffect.hpp>
#include <ofxgrip/ofx/components/ColorSpaceMenu.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/features/EffectWindow.hpp>

using namespace ofxgrip;
using namespace gradient_checkerboard;

OFXGRIP_DECLARE_KERNEL(CheckerKernel);

namespace {

class FxGradientCheckerboard final : public KernelImageGenerator {
public:
	FxGradientCheckerboard() : KernelImageGenerator(programs())
	{
		gradient_.write = [this](const std::string& text) {
			// The window writes outside any action, so it holds an edit open. The edit is one undo step.
			const ParamSet::Edit undo(params(), "Edit Gradient");
			return params().write(kGradient, std::nullopt, Value(text));
		};
	}

	Error changed(const InstanceChangedArgs& change) override
	{
		if (!change.isClip && change.name == "editGradient") {
			return gradient_.show(*window_, current());
		}
		gradient_.update(current());
		return Error::none();
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "FxGradientCheckerboard (Native)";
		effect.grouping = "OfxGrip Examples/FxGrip";
		effect.description = "Draws a checkerboard in two colors, or in a color and a gradient";
		effect.depths = {BitDepth::UInt8, BitDepth::UInt16, BitDepth::Half, BitDepth::Float};
		effect.colourManagement = true;
	}
	void declare(ContextDescriptor& context) override
	{
		context.add<ColorSpaceMenu>();
		window_ = &context.add<EffectWindow>();
	}

private:
	static const KernelPrograms& programs()
	{
		static const KernelPrograms kernels({kernelRecordFor(OFXGRIP_KERNEL(CheckerKernel))});
		return kernels;
	}
	std::string current() const
	{
		Value value;
		static_cast<void>(params().read(kGradient, std::nullopt, value));
		return value.toText();
	}

	EffectWindow* window_{nullptr};
	GradientWindow gradient_;
};

void registerEffects()
{
	registerEffect<FxGradientCheckerboard>({.identifier = "com.belisoful.ofxgrip.examples.fxgradientcheckerboard.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
