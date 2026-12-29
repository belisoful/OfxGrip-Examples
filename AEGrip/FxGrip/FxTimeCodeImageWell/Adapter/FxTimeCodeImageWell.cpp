// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxTimeCodeImageWell: shows a time code over a layer the user picks, at the size of the layer the effect is
// on.
//
// Shows how a render learns the size of a second layer: a request with an empty area asks for its extent.
#include "../../FxTimeCodeGenerator/TimeCodeShared.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>

OFXGRIP_DECLARE_KERNEL(TimeCodeWellKernel);

using namespace ofxgrip::aegrip;

namespace {

class FxTimeCodeImageWell final : public Effect {
	static constexpr LayerRequest kWell{2};
	static constexpr LayerRequest kExtent{3};

public:
	void setup(EffectDescriptor& descriptor) override { timecode::describe(descriptor, "FxTimeCodeWell", text_); }
	void declareParams(ParamDeclarations& params) override
	{
		text_.declare(params);
		well_ = params.layer(kImageWell, "Image Well");
		rate_ = params.popup(kFrameRate, "Image Well Frame Rate", timecode::frameRateEntries()).defaultEntry(timecode::frameRateEntries()[static_cast<std::size_t>(StandardFrameRate::Fps29_97)].key);
	}
	Error preRender(PreRender& pre) const override
	{
		const LayerExtent source = pre.request(kInput, pre.requested());
		const LayerExtent well = pre.request(kExtent, well_, {});
		pre.request(kWell, well_, well.largest);
		pre.resultFrom(kInput);
		pre.keep(timecode::Places{source.largest, well.connected ? well.largest : PixelRect{}});
		pre.keep(timecode::drawn(pre, text_, footageTimeCode(pre.info().time.seconds(), pre.value(rate_) - 1)));
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		const timecode::Places& at = frame.kept<timecode::Places>();
		KernelRun run = timecode::runOf(frame, text_, at);
		if (!at.source.empty() && !at.well.empty()) {
			run.layers = {{"well", kWell}};
		}
		return kernel_.run(frame, run);
	}

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(TimeCodeWellKernel), KernelAlpha::Premultiplied};
	timecode::TextParams text_;
	LayerParam well_;
	PopupParam rate_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(FxTimeCodeImageWell, "com.belisoful.ofxgrip.examples.aegrip.fxtimecodeimagewell.adapter")
