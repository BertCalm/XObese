#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace xobese {

// Pop-Art Design System — "The Graduation Ruleset"
// Inspired by KAWS/Murakami: flat colors, heavy ink-line borders, UPPERCASE type.
namespace Colours {
    // Backgrounds
    static const juce::Colour background      { 0xFF1C1C1E }; // Dark Grey
    static const juce::Colour surface          { 0xFF2C2C2E }; // Slightly lighter surface
    static const juce::Colour drawerBg         { 0xFF252528 };

    // Accents
    static const juce::Colour accentPink       { 0xFFFF2D87 }; // Hot pink (pads, active)
    static const juce::Colour accentYellow     { 0xFFFFD60A }; // Electric yellow
    static const juce::Colour accentCyan       { 0xFF00E5FF }; // Neon cyan (FX pad)
    static const juce::Colour accentOrange     { 0xFFFF6B35 }; // Warm orange (drive/sat)
    static const juce::Colour accentGreen      { 0xFF39FF14 }; // Neon green

    // Ink-line borders
    static const juce::Colour inkBlack         { 0xFF000000 };

    // Text
    static const juce::Colour textPrimary      { 0xFFFFFFFF };
    static const juce::Colour textSecondary    { 0xFFA0A0A0 };
    static const juce::Colour textDim          { 0xFF606060 };

    // Pads
    static const juce::Colour padNoteBg        { 0xFF2A1A2E }; // Dark purple-tinted
    static const juce::Colour padFXBg          { 0xFF1A2A2E }; // Dark teal-tinted
    static const juce::Colour padFretLine      { 0x40FFFFFF }; // Faint white
    static const juce::Colour padFretActive    { 0xFFFFFFFF }; // Full white when snapped

    // Reaction icon
    static const juce::Colour iconFace         { 0xFFFFD60A }; // Yellow face
    static const juce::Colour iconFaceDrive    { 0xFFFF2D87 }; // Pink when drive > 0.5
}

// Design constants
namespace Design {
    static constexpr float inkBorderWidth = 3.0f;
    static constexpr float cornerRadius = 8.0f;
    static constexpr float padCornerRadius = 12.0f;
    static constexpr float sliderThumbSize = 20.0f;
    static constexpr float knobSize = 48.0f;
    static constexpr float fretLineWidth = 2.0f;
    static constexpr float fretActiveWidth = 4.0f;
    static constexpr float minTouchTarget = 44.0f; // Apple HIG
}

class LookAndFeel_XObese : public juce::LookAndFeel_V4 {
public:
    LookAndFeel_XObese();

    // Slider
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider&) override;

    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle, juce::Slider&) override;

    // Buttons
    void drawButtonBackground(juce::Graphics&, juce::Button&,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics&, juce::TextButton&,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    // ComboBox
    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox&) override;

    // Label
    void drawLabel(juce::Graphics&, juce::Label&) override;

private:
    juce::Font getUppercaseFont(float height) const;
};

} // namespace xobese
