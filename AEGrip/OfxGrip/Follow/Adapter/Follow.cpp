// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Follow: darkens everything but an object it follows.
//
// Shows object tracking with AEGrip's own parts:
// - `runAnalysis` lends each frame of the layer to a pass, which feeds an `ObjectTracker`.
// - A tracker parameter keeps the samples in the project, and its row edits the options.
// - The render asks the parameter where the object is. No keyframes are written.
//
// The Mac's Vision framework does the tracking. Windows needs an engine (`setTrackerEngineFactory`).
#include <ofxgrip/adapters/aegrip/EntryPoint.hpp>
#include <ofxgrip/adapters/aegrip/Effect.hpp>
#include <ofxgrip/adapters/aegrip/features/Analysis.hpp>
#include <ofxgrip/adapters/aegrip/SystemServices.hpp>
#include <ofxgrip/adapters/aegrip/EffectControl.hpp>
#include <ofxgrip/adapters/aegrip/ValueControls.hpp>
#include <ofxgrip/core/ObjectTracker.hpp>

#include <algorithm>
#include <cmath>
#include <memory>

using namespace ofxgrip::aegrip;

namespace {

/*! Follows the object from the region the user placed. */
class TrackPass final : public AnalysisPass {
public:
	explicit TrackPass(ObjectTrackerData data) : data_(std::move(data)), tracker_(TrackerLevel::Accurate)
	{
		data_.removeAllSamples();
		tracker_.tracksRotation = data_.shape == TrackerShape::Quadrilateral;
		tracker_.halfResolution = data_.resolution == TrackerResolution::Half;
	}
	Error analyze(const ImageView& frame, Time, long frameIndex, Bytes&, bool&) override
	{
		const auto index = static_cast<int>(frameIndex);
		if (!tracker_.lastSample()) {
			if (!tracker_.start(frame, data_.initialBox)) {
				return Error::make(ErrorCode::Unsupported, tracker_.available() ? "The tracker cannot start with this region." : "This system has no object tracker.");
			}
			data_.setSample(index, {data_.initialBox, tracker_.lastSample()->rotation, 1});
			return Error::none();
		}
		if (const std::optional<TrackerSample> sample = tracker_.track(frame)) {
			data_.setSample(index, *sample);
		}
		return Error::none();
	}
	const ObjectTrackerData& data() const noexcept { return data_; }

private:
	ObjectTrackerData data_;
	ObjectTracker tracker_;
};

class Follow final : public Effect {
	static constexpr ParameterId kLowerLeft = 2;
	static constexpr ParameterId kUpperRight = 3;

public:
	void setup(EffectDescriptor& descriptor) override
	{
		descriptor.name = "Follow (AEGrip)";
		descriptor.matchName = "BELI Follow N";
		descriptor.category = "OfxGrip Examples/AEGrip";
		descriptor.variesOverTime = true;
		descriptor.drawsOverlay = true;
		analysis_ = &descriptor.add<Analysis>(std::make_shared<SystemPaths>("org.belisoful.aegrip.examples.follow"));
	}
	void declareParams(ParamDeclarations& params) override
	{
		tracker_ = params.arbitrary<TrackerValue>(1, "Tracker").notAnimated().control(static_cast<int>(kTrackerRow.width), static_cast<int>(kTrackerRow.height));
		lowerLeft_ = params.point(kLowerLeft, "Region Lower Left").defaultValue(Point2D{45, 60});
		upperRight_ = params.point(kUpperRight, "Region Upper Right").defaultValue(Point2D{55, 40});
		track_ = params.button(5, "").label("Track");
		darkness_ = params.floatSlider(7, "Darkness").range(0, 100).defaultValue(75).display(SliderDisplay::Percent);
	}
	Error paramChanged(ParamChange& change) const override
	{
		if (!change.is(track_)) {
			return Error::none();
		}
		ObjectTrackerData data = change.value(tracker_).data;
		data.initialBox = regionOf(change.value(lowerLeft_), change.value(upperRight_), change.layerSize());
		TrackPass pass(std::move(data));
		if (Error error = analysis_->run(change, {.title = "Tracking"}, pass).error) {
			return error;
		}
		return change.set(tracker_, TrackerValue{pass.data()});
	}
	Error render(const RenderFrame& frame) const override
	{
		const RenderInfo& info = frame.info();
		const Point2D size{static_cast<double>(info.layerWidth), static_cast<double>(info.layerHeight)};
		const RectD placed = regionOf(frame.value(lowerLeft_), frame.value(upperRight_), size);
		// The light keeps the size of the region the user placed.
		const RectD seen = frame.value(tracker_).data.boxAt(static_cast<int>(info.frame())).value_or(placed);
		const Point2D center{(seen.x1 + seen.x2) / 2 * size.x, (1 - (seen.y1 + seen.y2) / 2) * size.y};
		const Point2D reach{placed.width() / 2 * size.x, placed.height() / 2 * size.y};
		const float outside = 1 - static_cast<float>(frame.value(darkness_) / 100);
		return frame.forEachPixel(kInput, [&](const PixelF& in, int x, int y) {
			const bool lit = std::abs(x + 0.5 - center.x) < reach.x && std::abs(y + 0.5 - center.y) < reach.y;
			const float level = lit ? 1 : outside;
			return PixelF{in.r * level, in.g * level, in.b * level, in.a};
		});
	}
	std::unique_ptr<EffectControl> createControl(ParameterId id, UiParameters& params) const override
	{
		return id == tracker_.id ? makeTrackerControl(params, access(params, tracker_)) : nullptr;
	}
	std::unique_ptr<EffectControl> createOverlay(UiParameters& params) const override
	{
		auto control = std::make_unique<EffectControl>(params);
		addTrackerRegionParts(*control, kLowerLeft, kUpperRight);
		return control;
	}

private:
	/*! Two corners in pixels, y down, as the part of the layer a tracker counts, y up. */
	static RectD regionOf(Point2D a, Point2D b, Point2D size)
	{
		return {std::min(a.x, b.x) / size.x, 1 - std::max(a.y, b.y) / size.y, std::max(a.x, b.x) / size.x, 1 - std::min(a.y, b.y) / size.y};
	}

	const Analysis* analysis_{nullptr};
	TrackerParam tracker_;
	PointParam lowerLeft_;
	PointParam upperRight_;
	ButtonParam track_;
	FloatSliderParam darkness_;
};

}  // namespace

OFXGRIP_AEGRIP_EFFECT(Follow, "com.belisoful.ofxgrip.examples.aegrip.follow.adapter")
