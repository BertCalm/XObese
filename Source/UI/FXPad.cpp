#include "FXPad.h"
#include <cmath>

namespace xobese {

FXPad::FXPad(juce::AudioProcessorValueTreeState& state)
    : apvts(state)
{
    xAttach = std::make_unique<juce::AudioProcessorValueTreeState::ParameterAttachment>(
        *apvts.getParameter("p_pad2_x"), [this](float v) { currentX = v; repaint(); }, nullptr);
    yAttach = std::make_unique<juce::AudioProcessorValueTreeState::ParameterAttachment>(
        *apvts.getParameter("p_pad2_y"), [this](float v) { currentY = v; repaint(); }, nullptr);
}

void FXPad::updateFromMouse(const juce::MouseEvent& e)
{
    auto bounds = getLocalBounds().toFloat();
    currentX = std::clamp((e.position.x - bounds.getX()) / bounds.getWidth(), 0.0f, 1.0f);
    currentY = 1.0f - std::clamp((e.position.y - bounds.getY()) / bounds.getHeight(), 0.0f, 1.0f);

    xAttach->setValueAsCompleteGesture(currentX);
    yAttach->setValueAsCompleteGesture(currentY);

    repaint();
}

void FXPad::mouseDown(const juce::MouseEvent& e)
{
    isPressed = true;
    xAttach->beginGesture();
    yAttach->beginGesture();
    updateFromMouse(e);
}

void FXPad::mouseDrag(const juce::MouseEvent& e)
{
    updateFromMouse(e);
}

void FXPad::mouseUp(const juce::MouseEvent&)
{
    isPressed = false;
    xAttach->endGesture();
    yAttach->endGesture();
    repaint();
}

void FXPad::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Background
    g.setColour(Colours::padFXBg);
    g.fillRoundedRectangle(bounds, Design::padCornerRadius);

    // Grid lines (subtle)
    g.setColour(Colours::padFretLine);
    for (int i = 1; i < 4; ++i) {
        float xLine = bounds.getX() + bounds.getWidth() * (float)i / 4.0f;
        float yLine = bounds.getY() + bounds.getHeight() * (float)i / 4.0f;
        g.drawLine(xLine, bounds.getY(), xLine, bounds.getBottom(), 1.0f);
        g.drawLine(bounds.getX(), yLine, bounds.getRight(), yLine, 1.0f);
    }

    // Center crosshair (faint)
    g.setColour(Colours::textDim);
    g.drawLine(bounds.getCentreX(), bounds.getY(), bounds.getCentreX(), bounds.getBottom(), 1.0f);
    g.drawLine(bounds.getX(), bounds.getCentreY(), bounds.getRight(), bounds.getCentreY(), 1.0f);

    // Touch point
    if (isPressed) {
        float x = bounds.getX() + currentX * bounds.getWidth();
        float y = bounds.getBottom() - currentY * bounds.getHeight();

        // Glow ring
        for (int r = 3; r >= 0; --r) {
            float radius = 10.0f + (float)r * 6.0f;
            float alpha = 0.15f - (float)r * 0.03f;
            g.setColour(Colours::accentCyan.withAlpha(alpha));
            g.fillEllipse(x - radius, y - radius, radius * 2.0f, radius * 2.0f);
        }

        // Crosshair
        g.setColour(Colours::accentCyan.withAlpha(0.5f));
        g.drawLine(bounds.getX(), y, bounds.getRight(), y, 1.5f);
        g.drawLine(x, bounds.getY(), x, bounds.getBottom(), 1.5f);

        // Dot
        g.setColour(Colours::accentCyan);
        g.fillEllipse(x - 8.0f, y - 8.0f, 16.0f, 16.0f);
        g.setColour(Colours::inkBlack);
        g.drawEllipse(x - 8.0f, y - 8.0f, 16.0f, 16.0f, 2.0f);
    }

    // Ink border
    g.setColour(Colours::inkBlack);
    g.drawRoundedRectangle(bounds, Design::padCornerRadius, Design::inkBorderWidth);

    // Label
    g.setColour(Colours::textSecondary);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText("FX PAD", bounds.removeFromTop(20.0f).reduced(8.0f, 2.0f),
               juce::Justification::centredLeft, false);
}

void FXPad::resized()
{
    // No child components
}

} // namespace xobese
