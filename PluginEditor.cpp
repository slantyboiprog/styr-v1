#include "PluginEditor.h"

StyrEditor::StyrEditor(StyrProcessor& p) : juce::AudioProcessorEditor(p), rig(p)
{
    setLookAndFeel(&lnf);
    addAndMakeVisible(rig);
    setResizable(true, true);
    setResizeLimits(600, 560, 1600, 1494);
    getConstrainer()->setFixedAspectRatio((double) ui::kW / (double) ui::kH);
    setSize(940, 878);
}

StyrEditor::~StyrEditor() { setLookAndFeel(nullptr); }

void StyrEditor::resized()
{
    // the whole UI is laid out on a fixed 1000 x 934 canvas and scaled to the window
    rig.setBounds(0, 0, ui::kW, ui::kH);
    rig.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) ui::kW));
}
