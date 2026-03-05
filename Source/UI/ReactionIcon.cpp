#include "ReactionIcon.h"
#include <cmath>

namespace xobese {

ReactionIcon::ReactionIcon()
{
    startTimerHz(60); // 60fps animation
}

void ReactionIcon::setDriveLevel(float d)
{
    driveLevel = d;
    bool wasActive = driveActive;
    driveActive = (d > 0.5f);

    if (driveActive != wasActive)
        targetScale = driveActive ? 1.1f : 1.0f;
}

void ReactionIcon::timerCallback()
{
    // Smooth scale animation
    float diff = targetScale - displayScale;
    if (std::abs(diff) > 0.001f) {
        displayScale += diff * 0.15f;
        repaint();
    }
}

void ReactionIcon::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto centre = bounds.getCentre();
    float size = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.8f * displayScale;
    float radius = size * 0.5f;

    auto faceColour = driveActive ? Colours::iconFaceDrive : Colours::iconFace;

    // Face circle
    g.setColour(faceColour);
    g.fillEllipse(centre.x - radius, centre.y - radius, size, size);

    // Ink border
    g.setColour(Colours::inkBlack);
    g.drawEllipse(centre.x - radius, centre.y - radius, size, size, Design::inkBorderWidth);

    // Eyes
    float eyeY = centre.y - radius * 0.2f;
    float eyeSpacing = radius * 0.35f;
    float eyeSize = radius * 0.2f;

    if (driveActive) {
        // X eyes
        g.setColour(Colours::inkBlack);
        float stroke = 3.0f;
        for (float side : {-1.0f, 1.0f}) {
            float ex = centre.x + side * eyeSpacing;
            g.drawLine(ex - eyeSize, eyeY - eyeSize, ex + eyeSize, eyeY + eyeSize, stroke);
            g.drawLine(ex + eyeSize, eyeY - eyeSize, ex - eyeSize, eyeY + eyeSize, stroke);
        }
    } else {
        // Dot eyes
        g.setColour(Colours::inkBlack);
        g.fillEllipse(centre.x - eyeSpacing - eyeSize * 0.5f, eyeY - eyeSize * 0.5f,
                       eyeSize, eyeSize);
        g.fillEllipse(centre.x + eyeSpacing - eyeSize * 0.5f, eyeY - eyeSize * 0.5f,
                       eyeSize, eyeSize);
    }

    // Mouth
    float mouthY = centre.y + radius * 0.25f;
    float mouthW = radius * 0.5f;

    if (driveActive) {
        // Wavy/open mouth
        g.setColour(Colours::inkBlack);
        g.fillEllipse(centre.x - mouthW * 0.4f, mouthY - mouthW * 0.2f,
                       mouthW * 0.8f, mouthW * 0.5f);
    } else {
        // Simple smile arc
        juce::Path smile;
        smile.addCentredArc(centre.x, mouthY, mouthW, mouthW * 0.4f,
                            0.0f, 0.0f, (float)M_PI, true);
        g.setColour(Colours::inkBlack);
        g.strokePath(smile, juce::PathStrokeType(2.5f));
    }
}

} // namespace xobese
