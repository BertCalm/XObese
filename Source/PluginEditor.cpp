#include "PluginEditor.h"

XObeseEditor::XObeseEditor(XObeseProcessor& p)
    : AudioProcessorEditor(p),
      processor(p),
      notePad(p.apvts),
      fxPad(p.apvts),
      voiceDrawer(p.apvts)
{
    setLookAndFeel(&lnf);
    setSize(900, 600);

    addAndMakeVisible(topBar);
    addAndMakeVisible(notePad);
    addAndMakeVisible(fxPad);
    addAndMakeVisible(voiceDrawer);
    addAndMakeVisible(reactionIcon);

    // Mojo knob
    addAndMakeVisible(mojoSlider);
    mojoSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    mojoSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 16);
    addAndMakeVisible(mojoLabel);
    mojoLabel.setText("MOJO", juce::dontSendNotification);
    mojoLabel.setJustificationType(juce::Justification::centred);
    mojoLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    mojoAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        p.apvts, "p_mojo", mojoSlider);

    // TopBar → NotePad scale wiring
    topBar.onScaleChanged = [this](int idx) { notePad.setScale(idx); };
    topBar.onSnapToggled = [this](bool on) { notePad.setSnapEnabled(on); };

    // Preset navigation
    auto updatePresetDisplay = [this]() {
        topBar.setPresetName(processor.getPresetManager().getCurrentPreset().name);
    };

    topBar.onPresetNext = [this, updatePresetDisplay]() {
        processor.getPresetManager().nextPreset();
        updatePresetDisplay();
    };
    topBar.onPresetPrev = [this, updatePresetDisplay]() {
        processor.getPresetManager().prevPreset();
        updatePresetDisplay();
    };
    topBar.setPresetName(p.getPresetManager().getCurrentPreset().name);

    // Voice drawer expand/collapse triggers re-layout
    voiceDrawer.onExpandedChanged = [this](bool) { layoutComponents(); };

    startTimerHz(30); // UI update for reaction icon drive level
}

XObeseEditor::~XObeseEditor()
{
    setLookAndFeel(nullptr);
}

void XObeseEditor::timerCallback()
{
    // Push drive level to reaction icon for animation
    auto* driveParam = processor.apvts.getRawParameterValue("p_drive");
    if (driveParam)
        reactionIcon.setDriveLevel(driveParam->load());
}

void XObeseEditor::paint(juce::Graphics& g)
{
    g.fillAll(xobese::Colours::background);
}

void XObeseEditor::resized()
{
    layoutComponents();
}

void XObeseEditor::layoutComponents()
{
    auto bounds = getLocalBounds();
    int w = bounds.getWidth();
    int h = bounds.getHeight();

    // Top Bar: 10% height
    int topH = (int)(h * 0.10f);
    topBar.setBounds(0, 0, w, topH);

    // Drawer: handle=5%, expanded=40%
    int drawerH = voiceDrawer.isExpanded() ? (int)(h * 0.40f) : (int)(h * 0.05f);
    voiceDrawer.setBounds(0, h - drawerH, w, drawerH);
    voiceDrawer.resized(); // trigger child visibility update

    // Main body: between topBar and drawer
    int bodyTop = topH;
    int bodyH = h - topH - drawerH;

    // Pad gap in center for reaction icon + mojo knob
    int gapW = 70;

    // Note Pad: left 55% of body (minus half gap)
    int notePadW = (int)((w - gapW) * 0.55f);
    notePad.setBounds(0, bodyTop, notePadW, bodyH);

    // FX Pad: right 45% (minus half gap)
    int fxPadW = w - notePadW - gapW;
    fxPad.setBounds(notePadW + gapW, bodyTop, fxPadW, bodyH);

    // Center column: reaction icon (top) + mojo knob (below)
    int iconSize = juce::jmin(gapW - 4, bodyH / 3);
    reactionIcon.setBounds(notePadW + (gapW - iconSize) / 2,
                           bodyTop + 8,
                           iconSize, iconSize);

    int mojoTop = reactionIcon.getBottom() + 4;
    mojoLabel.setBounds(notePadW, mojoTop, gapW, 16);
    int mojoKnobSize = juce::jmin(bodyH - iconSize - 30, gapW - 8);
    mojoSlider.setBounds(notePadW + 4, mojoTop + 18, gapW - 8, mojoKnobSize);
}
