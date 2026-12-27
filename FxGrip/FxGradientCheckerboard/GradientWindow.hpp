// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// The gradient editor both ports show in the plug-in's window. An OpenFX host has no gradient control.
#pragma once

#include <ofxgrip/core/GradientEditor.hpp>
#include <ofxgrip/core/InstanceWindow.hpp>

#include <functional>
#include <memory>
#include <string>

namespace gradient_checkerboard {

/*! The gradient's ID in CheckerKernel.slang. */
constexpr ofxgrip::ParameterId kGradient = 4;

class GradientWindow {
public:
	/*! Writes the gradient's parameter. */
	std::function<ofxgrip::Error(const std::string&)> write;

	ofxgrip::Error show(ofxgrip::InstanceWindow& window, const std::string& text)
	{
		constexpr ofxgrip::WindowSize kSize{360, 200};
		editor();
		update(text);
		window.setContentView(ofxgrip::makeContentView(editor_, kSize));
		return window.present(kSize, {kSize.width * 3, kSize.height * 2});
	}
	/*! Shows what an undo or a paste changed. Empty text is the default gradient. */
	void update(const std::string& text)
	{
		ofxgrip::GradientData gradient = ofxgrip::GradientData::blackToWhite();
		if (editor_ != nullptr && (text.empty() || !ofxgrip::GradientData::fromText(text, gradient))) {
			editor_->setGradient(gradient);
		}
	}
	ofxgrip::GradientEditor& editor()
	{
		if (editor_ == nullptr) {
			editor_ = std::make_shared<ofxgrip::GradientEditor>();
			editor_->onCommit = [this](const ofxgrip::GradientData& gradient) { static_cast<void>(write(gradient.toText())); };
		}
		return *editor_;
	}

private:
	std::shared_ptr<ofxgrip::GradientEditor> editor_;
};

}  // namespace gradient_checkerboard
