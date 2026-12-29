// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxTimeCodeGenerator: shows the time code of the timeline.
//
// Shows a picture the effect makes for its kernel. The output is the box of the text, which can reach past
// the layer, and `preRender` states it.
#include "TimeCodeShared.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>

#include <algorithm>
#include <cmath>

OFXGRIP_DECLARE_KERNEL(TimeCodeKernel);

using namespace ofxgrip::aegrip;

namespace {

class FxTimeCodeGenerator final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		timecode::describe(descriptor, "FxTimeCodeGen", text_);
		descriptor.expandsOutput = true;
	}
	void declareParams(ParamDeclarations& params) override { text_.declare(params); }
	Error preRender(PreRender& pre) const override
	{
		const RenderInfo& info = pre.info();
		timecode::DrawnText text = timecode::drawn(pre, text_, timelineTimeCode(static_cast<double>(info.frame()), info.frameRate.value()));
		PixelRect box;
		if (text.image) {
			const Point2D at = pre.value(text_.location);
			const double x = text.image->desc().bounds.width() * info.downsample.x / 2;
			const double y = text.image->desc().bounds.height() * info.downsample.y / 2;
			const auto side = [](double place) { return static_cast<int>(std::clamp<double>(place, -PixelRect::kFar, PixelRect::kFar)); };
			box = {side(std::floor(at.x - x)), side(std::floor(at.y - y)), side(std::ceil(at.x + x)), side(std::ceil(at.y + y))};
		}
		pre.setResult(box.intersect(pre.requested()), box);
		pre.keep(std::move(text));
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		KernelRun run = timecode::runOf(frame, text_);
		run.sources.clear();
		return kernel_.run(frame, run);
	}

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(TimeCodeKernel), KernelAlpha::Premultiplied};
	timecode::TextParams text_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(FxTimeCodeGenerator, "com.belisoful.ofxgrip.examples.aegrip.fxtimecodegenerator.adapter")
