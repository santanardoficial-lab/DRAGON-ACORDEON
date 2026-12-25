#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Voice.h"
#include "Presets.h"

class DragonProcessor : public juce::AudioProcessor {
public:
  DragonProcessor();
  void prepareToPlay(double, int) override;
  void releaseResources() override {}
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo(); }
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "Dragon Acordeon PRO"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 4.0; }
  int getNumPrograms() override { return numPresets; }
  int getCurrentProgram() override { return program; }
  void setCurrentProgram(int) override;
  const juce::String getProgramName(int i) override { return juce::String::fromUTF8(presets[juce::jlimit(0,numPresets-1,i)].name); }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&) override;
  void setStateInformation(const void*, int) override;
  juce::AudioProcessorValueTreeState apvts;
  juce::MidiKeyboardState keys;
private:
  static juce::AudioProcessorValueTreeState::ParameterLayout layout();
  float get(const char* id) const { return apvts.getRawParameterValue(id)->load(); }
  ReedParams reeds; juce::Synthesiser synth; juce::Reverb reverb;
  juce::dsp::Chorus<float> chorus; juce::dsp::StateVariableTPTFilter<float> filter;
  juce::IIRFilter low[2], high[2]; float lastGain=0; int program=0;
};
