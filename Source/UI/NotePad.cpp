#include "NotePad.h"
#include <cmath>

namespace xobese {

const std::vector<ScaleInfo>& NotePad::getScales()
{
    static const std::vector<ScaleInfo> scales = {
        {"CHROMATIC",   {0,1,2,3,4,5,6,7,8,9,10,11}},
        {"MAJOR",       {0,2,4,5,7,9,11}},
        {"MINOR",       {0,2,3,5,7,8,10}},
        {"DORIAN",      {0,2,3,5,7,9,10}},
        {"MIXOLYDIAN",  {0,2,4,5,7,9,10}},
        {"PENTATONIC",  {0,2,4,7,9}},
        {"BLUES",       {0,3,5,6,7,10}},
        {"HARMONIC MIN",{0,2,3,5,7,8,11}},
        {"WHOLE TONE",  {0,2,4,6,8,10}},
    };
    return scales;
}

NotePad::NotePad(juce::AudioProcessorValueTreeState& state)
    : apvts(state)
{
    xAttach = std::make_unique<juce::AudioProcessorValueTreeState::ParameterAttachment>(
        *apvts.getParameter("p_pad1_x"), [this](float v) { currentX = v; repaint(); }, nullptr);
    yAttach = std::make_unique<juce::AudioProcessorValueTreeState::ParameterAttachment>(
        *apvts.getParameter("p_pad1_y"), [this](float v) { currentNote = v; repaint(); }, nullptr);
}

void NotePad::setScale(int scaleIndex)
{
    currentScaleIndex = std::clamp(scaleIndex, 0, (int)getScales().size() - 1);
    repaint();
}

float NotePad::snapToScale(float rawNote) const
{
    if (!snapEnabled || currentScaleIndex == 0) // chromatic = no snap
        return std::round(rawNote);

    const auto& scale = getScales()[currentScaleIndex].intervals;
    int noteInt = (int)std::round(rawNote);
    int octave = noteInt / 12;
    int degree = noteInt % 12;
    if (degree < 0) { degree += 12; octave--; }

    // Find nearest scale degree
    int bestDist = 12;
    int bestDegree = degree;
    for (int s : scale) {
        int dist = std::abs(degree - s);
        if (dist > 6) dist = 12 - dist;
        if (dist < bestDist) {
            bestDist = dist;
            bestDegree = s;
        }
    }

    return (float)(octave * 12 + bestDegree);
}

void NotePad::updateFromMouse(const juce::MouseEvent& e)
{
    auto bounds = getLocalBounds().toFloat();
    float normX = std::clamp((e.position.x - bounds.getX()) / bounds.getWidth(), 0.0f, 1.0f);
    float normY = 1.0f - std::clamp((e.position.y - bounds.getY()) / bounds.getHeight(), 0.0f, 1.0f);

    currentX = normX;
    float rawNote = (float)loNote + normY * (float)(hiNote - loNote);
    currentNote = snapToScale(rawNote);

    xAttach->setValueAsCompleteGesture(currentX);
    yAttach->setValueAsCompleteGesture(currentNote);

    repaint();
}

void NotePad::mouseDown(const juce::MouseEvent& e)
{
    isPressed = true;
    xAttach->beginGesture();
    yAttach->beginGesture();
    updateFromMouse(e);
}

void NotePad::mouseDrag(const juce::MouseEvent& e)
{
    updateFromMouse(e);
}

void NotePad::mouseUp(const juce::MouseEvent&)
{
    isPressed = false;
    xAttach->endGesture();
    yAttach->endGesture();
    repaint();
}

void NotePad::drawFretLines(juce::Graphics& g) const
{
    auto bounds = getLocalBounds().toFloat().reduced(Design::inkBorderWidth);
    float h = bounds.getHeight();
    float noteRange = (float)(hiNote - loNote);

    const auto& scale = getScales()[currentScaleIndex].intervals;

    for (int note = loNote; note <= hiNote; ++note) {
        int degree = note % 12;
        if (degree < 0) degree += 12;

        bool inScale = false;
        for (int s : scale) {
            if (s == degree) { inScale = true; break; }
        }
        if (!inScale) continue;

        float normY = (float)(note - loNote) / noteRange;
        float y = bounds.getBottom() - normY * h;

        // Active fret: thicker + brighter when note is snapped here
        bool active = isPressed && std::abs(currentNote - (float)note) < 0.5f;

        g.setColour(active ? Colours::padFretActive : Colours::padFretLine);
        float thickness = active ? Design::fretActiveWidth : Design::fretLineWidth;
        g.drawLine(bounds.getX(), y, bounds.getRight(), y, thickness);

        // Note name label for root notes (C)
        if (degree == 0) {
            int octave = note / 12 - 1;
            g.setColour(Colours::textSecondary);
            g.setFont(juce::FontOptions(10.0f));
            g.drawText("C" + juce::String(octave),
                       (int)bounds.getX() + 4, (int)y - 8, 30, 16,
                       juce::Justification::centredLeft, false);
        }
    }
}

void NotePad::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Background
    g.setColour(Colours::padNoteBg);
    g.fillRoundedRectangle(bounds, Design::padCornerRadius);

    // Fret lines
    drawFretLines(g);

    // Crosshair / touch point
    if (isPressed) {
        float noteRange = (float)(hiNote - loNote);
        float normY = (currentNote - (float)loNote) / noteRange;
        float y = bounds.getBottom() - normY * bounds.getHeight();
        float x = bounds.getX() + currentX * bounds.getWidth();

        // Horizontal line (pitch)
        g.setColour(Colours::accentPink.withAlpha(0.6f));
        g.drawLine(bounds.getX(), y, bounds.getRight(), y, 2.0f);

        // Vertical line (mod)
        g.setColour(Colours::accentYellow.withAlpha(0.4f));
        g.drawLine(x, bounds.getY(), x, bounds.getBottom(), 1.5f);

        // Dot
        g.setColour(Colours::accentPink);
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
    g.drawText("NOTE PAD", bounds.removeFromTop(20.0f).reduced(8.0f, 2.0f),
               juce::Justification::centredLeft, false);
}

void NotePad::resized()
{
    // No child components to lay out
}

} // namespace xobese
