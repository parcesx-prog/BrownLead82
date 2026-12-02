#pragma once
#include "PluginProcessor.h"
class BrownLeadEditor final : public juce::AudioProcessorEditor,private juce::Timer {
 using SA=juce::AudioProcessorValueTreeState::SliderAttachment;using CA=juce::AudioProcessorValueTreeState::ComboBoxAttachment;using BA=juce::AudioProcessorValueTreeState::ButtonAttachment;
 struct Knob : juce::Component {juce::Slider slider;juce::Label label;std::unique_ptr<SA> attachment;Knob(BrownLeadProcessor&,const bl82::Param&);void resized() override;};
 struct Page : juce::Component {std::vector<std::unique_ptr<Knob>> knobs;void resized() override;};
 BrownLeadProcessor& proc;juce::LookAndFeel_V4 skin;juce::TabbedComponent tabs{juce::TabbedButtonBar::TabsAtTop};std::array<Page,4> pages;
 juce::ComboBox preset,pickup,technique;juce::ToggleButton legato{"Mono legato"};juce::TextButton closeIR{"Close IR WAV"},roomIR{"Room IR WAV"},resetIR{"Default IRs"};juce::Label status;
 std::unique_ptr<CA> pa,ta;std::unique_ptr<BA> la;std::unique_ptr<juce::FileChooser> chooser;float level=0;
 void timerCallback() override;void choose(bool);public:explicit BrownLeadEditor(BrownLeadProcessor&);~BrownLeadEditor() override;void paint(juce::Graphics&) override;void resized() override;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BrownLeadEditor)
};
