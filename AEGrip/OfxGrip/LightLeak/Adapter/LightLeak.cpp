// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Light Leak: a model that makes a whole clip, once, in a file.
//
// Shows the `GeneratedClips` feature: a click starts the run, the renders that follow read the file, and the
// project keeps its name.
#include "ExampleModels.hpp"

#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/features/Inference.hpp>
#include <ofxgrip/adapters/aegrip/SystemServices.hpp>

#include <memory>

using namespace ofxgrip::aegrip;

namespace {

class LightLeak final : public Effect {
public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Light Leak (AEGrip)";
		descriptor.matchName = "BELI LightLeak N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.variesOverTime = true;
		clips_ = &descriptor.add<GeneratedClips>();
	}
	void declareParams(ParamDeclarations& params) override { make_ = params.button(1, "").label("Make Clip"); }
	Error paramChanged(ParamChange& change) const override
	{
		if (!change.is(make_)) {
			return Error::none();
		}
		return clips_->begin(change, model_, [this] {
			InferenceRequest request;
			request.inputs["path"] = InferenceItem(Value((paths_->cacheDirectory() / "LightLeak.raw").string()));
			return request;
		});
	}
	Error render(const RenderFrame& frame) const override
	{
		const std::filesystem::path& file = GeneratedClips::file(frame.snapshot());
		if (file.empty()) {
			return frame.copy(kInput);
		}
		std::shared_ptr<ImageBuffer> leak;
		if (Error error = models::readLeak(file, frame.info().frame(), leak)) {
			return error;
		}
		const ImageView from = leak->view();
		const RenderInfo& info = frame.info();
		return frame.forEachPixel(kInput, [&](const PixelF& in, int x, int y) {
			// A model's image runs up, and the frame down.
			const examples::Pixel light = models::leakAt(from, (x + 0.5) / info.layerWidth, 1 - (y + 0.5) / info.layerHeight);
			return PixelF{in.r + light[0], in.g + light[1], in.b + light[2], in.a};
		});
	}

private:
	std::shared_ptr<PathService> paths_{std::make_shared<SystemPaths>("org.belisoful.aegrip.examples.lightleak")};
	std::shared_ptr<InferenceBackend> model_{std::make_shared<models::FunctionBackend>("example.leak", &models::makeLeak)};
	const GeneratedClips* clips_{nullptr};
	ButtonParam make_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(LightLeak, "com.belisoful.ofxgrip.examples.aegrip.lightleak.adapter")
