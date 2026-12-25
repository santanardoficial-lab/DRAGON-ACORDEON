#pragma once
#include "PluginProcessor.h"

struct DragonLook : juce::LookAndFeel_V4 {
  DragonLook();
  void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
};
class DragonEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
  explicit DragonEditor(DragonProcessor&);
  ~DragonEditor() override;
  void resized() override;
private:
  struct Canvas : juce::Component { juce::Image bg; void paint(juce::Graphics&) override; } canvas;
  void timerCallback() override;
  void knob(const char* id,juce::Rectangle<int>,bool vertical=false);
  void button(juce::TextButton&,const char*,juce::Rectangle<int>,std::function<void()>);
  void file(bool save);
  DragonProcessor& proc; DragonLook look;
  juce::OwnedArray<juce::Slider> sliders;
  juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> links;
  juce::MidiKeyboardComponent keyboard;
  juce::Label name,total; juce::TextButton prev,next,save,load,reset; juce::ComboBox list;
  std::unique_ptr<juce::FileChooser> chooser; juce::TooltipWindow tips{this};
};
