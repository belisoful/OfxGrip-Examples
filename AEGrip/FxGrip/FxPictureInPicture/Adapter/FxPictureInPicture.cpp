// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// FxPictureInPicture: lays a second layer over the first, at a point and a scale.
//
// Shows a layer parameter that a kernel reads at another place. `preRender` asks for the extent of the
// second layer and then requests all of it. `KernelRun::placements` moves it.
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/FrameKernel.hpp>

OFXGRIP_DECLARE_KERNEL(OverlayKernel);

using namespace ofxgrip::aegrip;

namespace {

class FxPictureInPicture final : public Effect {
	static constexpr LayerRequest kPicture{2};
	/*! Asks for no pixels, to learn how large the layer is. */
	static constexpr LayerRequest kExtent{3};

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "FxPictureInPicture (AEGrip)";
		descriptor.matchName = "BELI FxPictureInPicture N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.about = "Places a second layer over the first";
		descriptor.readsTransparentPixels = true;
		descriptor.rendersOnGpu = true;
	}
	void declareParams(ParamDeclarations& params) override
	{
		picture_ = params.layer(1, "Image");
		// Adobe counts y down from the top.
		location_ = params.point(2, "Location").defaultValue(Point2D{100.0 / 3, 100.0 / 3});
		scale_ = params.floatSlider(3, "Scale").range(0, 200.0 / 3).defaultValue(25).display(SliderDisplay::Percent);
	}
	Error preRender(PreRender& pre) const override
	{
		pre.request(kInput, pre.requested());
		const LayerExtent extent = pre.request(kExtent, picture_, {});
		pre.request(kPicture, picture_, extent.largest);
		pre.resultFrom(kInput);
		return Error::none();
	}
	Error render(const RenderFrame& frame) const override
	{
		return kernel_.run(frame, {.layers = {{"picture", kPicture}}, .placements = {{"picture", frame.value(location_), frame.value(scale_) / 100}}});
	}

private:
	FrameKernel kernel_{OFXGRIP_KERNEL(OverlayKernel), KernelAlpha::Premultiplied};
	LayerParam picture_;
	PointParam location_;
	FloatSliderParam scale_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(FxPictureInPicture, "com.belisoful.ofxgrip.examples.aegrip.fxpictureinpicture.adapter")
