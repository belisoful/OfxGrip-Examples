// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Follow: darkens everything but an object it follows.
//
// Shows object tracking with the native parts:
// - `Analysis` lends each frame of the clip to a `TrackerPass`.
// - A custom parameter keeps the samples in the project, and a window edits the options.
// - The render asks the samples where the object is. No keyframes are written.
//
// The Mac's Vision framework does the tracking. Windows and Linux need an engine (`setTrackerEngineFactory`).
#include <ofxgrip/core/Overlay.hpp>
#include <ofxgrip/core/TrackerOptionsEditor.hpp>
#include <ofxgrip/ofx/archetypes/FilterEffect.hpp>
#include <ofxgrip/ofx/effect/FramePixels.hpp>
#include <ofxgrip/ofx/effect/Registration.hpp>
#include <ofxgrip/ofx/features/EffectWindow.hpp>
#include <ofxgrip/ofx/features/TrackerPass.hpp>

#include <cmath>

using namespace ofxgrip;

namespace {

class Follow final : public FilterEffect {
public:
	Error changed(const InstanceChangedArgs& change) override
	{
		if (!change.isClip && change.name == track_.name) {
			return track(change.time);
		}
		if (!change.isClip && change.name == options_.name) {
			return showOptions();
		}
		// A track and an undo change what an open window shows.
		if (editor_ != nullptr) {
			editor_->setData(tracker());
		}
		return Error::none();
	}
	std::unique_ptr<OverlayControl> createOverlay(OverlayParameters& parameters) override
	{
		auto control = std::make_unique<OverlayControl>(parameters);
		addTrackerRegionParts(*control, lowerLeft_.id, upperRight_.id);
		return control;
	}

protected:
	void configure(EffectDescriptor& effect) override
	{
		effect.label = "Follow (Native)";
		effect.grouping = "OfxGrip Examples/AEGrip";
		effect.overlay = true;
		effect.temporalAccess = true;
	}
	void declare(ContextDescriptor& context) override
	{
		ParamSetDescriptor& params = context.params();
		tracker_ = params.addCustom("tracker").label("Tracker").animates(false).defaultValue(ObjectTrackerData().toText());
		lowerLeft_ = params.addDouble2D("lowerLeft").label("Region Lower Left").doubleType(DoubleType::XYAbsolute).defaultCoordinates(CoordinateSystem::Normalised).defaultValue({0.45, 0.4});
		upperRight_ = params.addDouble2D("upperRight").label("Region Upper Right").doubleType(DoubleType::XYAbsolute).defaultCoordinates(CoordinateSystem::Normalised).defaultValue({0.55, 0.6});
		track_ = params.addPushButton("track").label("Track");
		options_ = params.addPushButton("options").label("Tracker Options");
		darkness_ = params.addDouble("darkness").label("Darkness").range(0, 1).displayRange(0, 1).defaultValue(0.75);
		analysis_ = &context.add<Analysis>();
		window_ = &context.add<EffectWindow>();
	}
	Error filter(RenderFrame& frame, const InputImage& source) override
	{
		const RenderSnapshot& snapshot = frame.snapshot;
		ObjectTrackerData data;
		static_cast<void>(ObjectTrackerData::fromText(tracker_.in(snapshot), data));
		const Point2D low = lowerLeft_.in(snapshot);
		const Point2D high = upperRight_.in(snapshot);
		const RectD extent = clip(kClipSource).regionOfDefinition(frame.args.time).value_or(RectD{});
		Point2D center{(low.x + high.x) / 2, (low.y + high.y) / 2};
		if (const std::optional<RectD> seen = data.boxAt(static_cast<int>(std::lround(frame.args.time)))) {
			center = {extent.x1 + (seen->x1 + seen->x2) / 2 * extent.width(), extent.y1 + (seen->y1 + seen->y2) / 2 * extent.height()};
		}
		// The light keeps the size of the region the user placed.
		const Point2D reach{std::abs(high.x - low.x) / 2, std::abs(high.y - low.y) / 2};
		const Point2D scale = frame.args.renderScale;
		const float outside = 1 - static_cast<float>(darkness_.in(snapshot));
		return forEachPixel(frame, [&](int x, int y) {
			const bool lit = std::abs((x + 0.5) / scale.x - center.x) < reach.x && std::abs((y + 0.5) / scale.y - center.y) < reach.y;
			PixelF pixel = readPixel(source.view, x, y);
			const float light = lit ? 1 : outside;
			return PixelF{pixel.r * light, pixel.g * light, pixel.b * light, pixel.a};
		});
	}

private:
	ObjectTrackerData tracker() const
	{
		ObjectTrackerData data;
		static_cast<void>(ObjectTrackerData::fromText(params().get(tracker_), data));
		return data;
	}
	Error track(Time time)
	{
		ObjectTrackerData data = tracker();
		const std::optional<RectD> extent = clip(kClipSource).regionOfDefinition(time);
		if (!extent) {
			return Error::make(ErrorCode::Unsupported, "The source has no frames to track.");
		}
		data.initialBox = trackerRegion(params().get(lowerLeft_), params().get(upperRight_), *extent);
		TrackerPass pass(std::move(data));
		if (Error e = analysis_->run(*this, AnalysisRequest{}, pass).error) {
			// The host shows no error of an effect, so the user would see a button that does nothing.
			if (!e.isCancellation()) {
				host().feedback().message(MessageKind::Error, "track", e.message());
			}
			return e;
		}
		return params().set(tracker_, pass.data().toText());
	}
	Error showOptions()
	{
		if (editor_ == nullptr) {
			editor_ = std::make_shared<TrackerOptionsEditor>();
			editor_->onCommit = [this](const TrackerOptions& options) {
				ObjectTrackerData data = tracker();
				options.applyTo(data);
				// The window writes outside any action, so it holds an edit open. The edit is one undo step.
				const ParamSet::Edit undo(params(), "Tracker Options");
				static_cast<void>(params().set(tracker_, data.toText()));
			};
			window_->setContentView(makeContentView(editor_, TrackerOptionsEditor::kPreferredSize));
		}
		editor_->setData(tracker());
		return window_->present(TrackerOptionsEditor::kPreferredSize);
	}

	StringParam tracker_;
	Double2DParam lowerLeft_;
	Double2DParam upperRight_;
	ParamHandle track_;
	ParamHandle options_;
	DoubleParam darkness_;
	Analysis* analysis_{nullptr};
	EffectWindow* window_{nullptr};
	std::shared_ptr<TrackerOptionsEditor> editor_;
};

void registerEffects()
{
	registerEffect<Follow>({.identifier = "com.belisoful.ofxgrip.examples.aegrip.follow.native"});
}

}  // namespace

OFXGRIP_BUNDLE(registerEffects)
