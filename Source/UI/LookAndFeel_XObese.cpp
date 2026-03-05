#include "LookAndFeel_XObese.h"

namespace xobese {

LookAndFeel_XObese::LookAndFeel_XObese()
{
    setColour(juce::Slider::thumbColourId, Colours::accentPink);
    setColour(juce::Slider::rotarySliderFillColourId, Colours::accentPink);
    setColour(juce::Slider::rotarySliderOutlineColourId, Colours::surface);
    setColour(juce::Slider::trackColourId, Colours::accentPink);
    setColour(juce::Slider::backgroundColourId, Colours::surface);

    setColour(juce::TextButton::buttonColourId, Colours::surface);
    setColour(juce::TextButton::buttonOnColourId, Colours::accentPink);
    setColour(juce::TextButton::textColourOffId, Colours::textPrimary);
    setColour(juce::TextButton::textColourOnId, Colours::textPrimary);

    setColour(juce::ComboBox::backgroundColourId, Colours::surface);
    setColour(juce::ComboBox::textColourId, Colours::textPrimary);
    setColour(juce::ComboBox::outlineColourId, Colours::inkBlack);

    setColour(juce::Label::textColourId, Colours::textPrimary);

    setColour(juce::PopupMenu::backgroundColourId, Colours::surface);
    setColour(juce::PopupMenu::textColourId, Colours::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Colours::accentPink);
}

juce::Font LookAndFeel_XObese::getUppercaseFont(float height) const
{
    return juce::Font(juce::FontOptions(height, juce::Font::bold));
}

void LookAndFeel_XObese::drawRotarySlider(juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPos,
                                           float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float>((float)x, (float)y, (float)width, (float)height);
    auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f - Design::inkBorderWidth;
    auto centre = bounds.getCentre();
    auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Background circle
    g.setColour(Colours::surface);
    g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    // Arc (value)
    juce::Path arc;
    arc.addCentredArc(centre.x, centre.y, radius * 0.85f, radius * 0.85f,
                      0.0f, rotaryStartAngle, angle, true);
    g.setColour(Colours::accentPink);
    g.strokePath(arc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));

    // Pointer line
    auto pointerLength = radius * 0.6f;
    auto lineEnd = centre.getPointOnCircumference(pointerLength, angle);
    g.setColour(Colours::textPrimary);
    g.drawLine(centre.x, centre.y, lineEnd.x, lineEnd.y, 2.0f);

    // Ink border
    g.setColour(Colours::inkBlack);
    g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f,
                  Design::inkBorderWidth);
}

void LookAndFeel_XObese::drawLinearSlider(juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
                                           juce::Slider::SliderStyle style,
                                           juce::Slider& slider)
{
    bool isVertical = (style == juce::Slider::LinearVertical);
    auto bounds = juce::Rectangle<float>((float)x, (float)y, (float)width, (float)height);

    if (isVertical) {
        float trackX = bounds.getCentreX();
        float trackTop = bounds.getY() + 8.0f;
        float trackBottom = bounds.getBottom() - 8.0f;

        // Track background
        g.setColour(Colours::surface);
        g.fillRoundedRectangle(trackX - 3.0f, trackTop, 6.0f, trackBottom - trackTop, 3.0f);

        // Track fill
        g.setColour(Colours::accentPink);
        g.fillRoundedRectangle(trackX - 3.0f, sliderPos, 6.0f, trackBottom - sliderPos, 3.0f);

        // Thumb
        g.setColour(Colours::textPrimary);
        g.fillEllipse(trackX - Design::sliderThumbSize * 0.5f,
                      sliderPos - Design::sliderThumbSize * 0.5f,
                      Design::sliderThumbSize, Design::sliderThumbSize);
        g.setColour(Colours::inkBlack);
        g.drawEllipse(trackX - Design::sliderThumbSize * 0.5f,
                      sliderPos - Design::sliderThumbSize * 0.5f,
                      Design::sliderThumbSize, Design::sliderThumbSize,
                      Design::inkBorderWidth);
    } else {
        float trackY = bounds.getCentreY();
        float trackLeft = bounds.getX() + 8.0f;
        float trackRight = bounds.getRight() - 8.0f;

        g.setColour(Colours::surface);
        g.fillRoundedRectangle(trackLeft, trackY - 3.0f, trackRight - trackLeft, 6.0f, 3.0f);

        g.setColour(Colours::accentPink);
        g.fillRoundedRectangle(trackLeft, trackY - 3.0f, sliderPos - trackLeft, 6.0f, 3.0f);

        g.setColour(Colours::textPrimary);
        g.fillEllipse(sliderPos - Design::sliderThumbSize * 0.5f,
                      trackY - Design::sliderThumbSize * 0.5f,
                      Design::sliderThumbSize, Design::sliderThumbSize);
        g.setColour(Colours::inkBlack);
        g.drawEllipse(sliderPos - Design::sliderThumbSize * 0.5f,
                      trackY - Design::sliderThumbSize * 0.5f,
                      Design::sliderThumbSize, Design::sliderThumbSize,
                      Design::inkBorderWidth);
    }
}

void LookAndFeel_XObese::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                const juce::Colour& backgroundColour,
                                                bool isHighlighted, bool isDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    auto bgColour = button.getToggleState() ? Colours::accentPink : Colours::surface;

    if (isDown) bgColour = bgColour.brighter(0.15f);
    else if (isHighlighted) bgColour = bgColour.brighter(0.08f);

    g.setColour(bgColour);
    g.fillRoundedRectangle(bounds, Design::cornerRadius);

    g.setColour(Colours::inkBlack);
    g.drawRoundedRectangle(bounds, Design::cornerRadius, Design::inkBorderWidth);
}

void LookAndFeel_XObese::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                         bool /*isHighlighted*/, bool /*isDown*/)
{
    auto font = getUppercaseFont(14.0f);
    g.setFont(font);
    g.setColour(button.findColour(button.getToggleState()
        ? juce::TextButton::textColourOnId
        : juce::TextButton::textColourOffId));

    auto text = button.getButtonText().toUpperCase();
    g.drawText(text, button.getLocalBounds().reduced(4), juce::Justification::centred, false);
}

void LookAndFeel_XObese::drawComboBox(juce::Graphics& g,
                                       int width, int height, bool isButtonDown,
                                       int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                       juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0.0f, 0.0f, (float)width, (float)height);

    g.setColour(Colours::surface);
    g.fillRoundedRectangle(bounds, Design::cornerRadius);
    g.setColour(Colours::inkBlack);
    g.drawRoundedRectangle(bounds, Design::cornerRadius, Design::inkBorderWidth);

    // Down arrow
    auto arrowArea = bounds.removeFromRight(24.0f).reduced(8.0f);
    juce::Path arrow;
    arrow.addTriangle(arrowArea.getX(), arrowArea.getY(),
                      arrowArea.getRight(), arrowArea.getY(),
                      arrowArea.getCentreX(), arrowArea.getBottom());
    g.setColour(Colours::textPrimary);
    g.fillPath(arrow);
}

void LookAndFeel_XObese::drawLabel(juce::Graphics& g, juce::Label& label)
{
    g.setColour(label.findColour(juce::Label::textColourId));
    g.setFont(getUppercaseFont(label.getFont().getHeight()));

    auto text = label.getText().toUpperCase();
    g.drawText(text, label.getLocalBounds(), label.getJustificationType(), false);
}

} // namespace xobese
