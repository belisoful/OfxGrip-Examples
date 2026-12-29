// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxTimeCodeFilter: shows the time code of the footage over it, at a rate the user picks.
#include "../../FxTimeCodeGenerator/TimeCodeShared.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>

OFXGRIP_DECLARE_KERNEL(TimeCodeKernel);

using namespace ofxgrip::aegrip;

namespace {

class FxTimeCodeFilter final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override { timecode::describe(descriptor, "FxTimeCodeFilter", text_); }
	void declareParams(ParamDeclarations& params) override
	{
		text_.declare(params);
		rate_ = params.popup(kFrameRate, "Frame Rate", timecode::frameRateEntries()).defaultEntry(timecode::frameRateEntries()[static_cast<std::size_t>(StandardFrameRate::Fps29_97)].key);
	}
	Error preRender(PreRender& pre) const override
	{
		pre.request(kInput, pre.requested());
		pre.resultFrom(kInput);
		pre.keep(timecode::drawn(pre, text_, footageTimeCode(pre.info().time.seconds(), pre.value(rate_) - 1)));
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override { return kernel_.run(frame, timecode::runOf(frame, text_)); }

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(TimeCodeKernel), KernelAlpha::Premultiplied};
	timecode::TextParams text_;
	PopupParam rate_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(FxTimeCodeFilter, "com.belisoful.ofxgrip.examples.aegrip.fxtimecodefilter.adapter")
