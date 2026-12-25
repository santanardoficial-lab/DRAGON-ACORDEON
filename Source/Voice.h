#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

struct ReedSound : juce::SynthesiserSound {
  bool appliesToNote(int) override { return true; }
  bool appliesToChannel(int) override { return true; }
};

// 4 lenguetas: grave (-1 oct), media, media desafinada (musette), aguda (+1 oct)
struct ReedParams { float lv[4]{0,1,0,0}; float cents=8; int octave=0; juce::ADSR::Parameters env; };

class ReedVoice : public juce::SynthesiserVoice {
public:
  explicit ReedVoice(ReedParams& s) : p(s) {}
  bool canPlaySound(juce::SynthesiserSound* s) override { return dynamic_cast<ReedSound*>(s) != nullptr; }
  void startNote(int n, float v, juce::SynthesiserSound*, int wheel) override {
    note=n; vel=0.35f+0.65f*v; pitchWheelMoved(wheel);
    adsr.setSampleRate(getSampleRate()); adsr.setParameters(p.env); adsr.noteOn();
  }
  void stopNote(float, bool tail) override {
    if (tail) adsr.noteOff(); else { adsr.reset(); clearCurrentNote(); }
  }
  void pitchWheelMoved(int w) override { bend=2.0f*(float)(w-8192)/8192.0f; }
  void controllerMoved(int cc, int v) override { if (cc==1) mod=(float)v/127.0f; }
  void renderNextBlock(juce::AudioBuffer<float>& out, int start, int num) override {
    if (!isVoiceActive()) return;
    adsr.setParameters(p.env);
    const double base=440.0*std::pow(2.0,(note+12*p.octave+bend-69)/12.0);
    const double ratio[4]{0.5,1.0,std::pow(2.0,p.cents/1200.0),2.0};
    for (int i=start;i<start+num;++i) {
      float s=0;
      for (int r=0;r<4;++r) {
        const double dt=base*ratio[r]/getSampleRate();
        if (dt>=0.45 || p.lv[r]<=0) continue;
        ph[r]+=dt; if (ph[r]>=1) ph[r]-=1;
        // lengueta: pulso asimetrico con polyBLEP para reducir aliasing
        const double q=std::fmod(ph[r]+0.68,1.0);
        s+=p.lv[r]*(float)((2*ph[r]-1-blep(ph[r],dt))-(2*q-1-blep(q,dt)));
      }
      lfo+=5.5/getSampleRate(); if (lfo>=1) lfo-=1;
      const float fuelle=1.0f+0.25f*mod*(float)std::sin(juce::MathConstants<double>::twoPi*lfo);
      s*=0.12f*vel*fuelle*adsr.getNextSample();
      for (int c=0;c<out.getNumChannels();++c) out.addSample(c,i,s);
      if (!adsr.isActive()) { clearCurrentNote(); break; }
    }
  }
private:
  static double blep(double t,double dt) {
    if (t<dt) { t/=dt; return t+t-t*t-1; }
    if (t>1-dt) { t=(t-1)/dt; return t*t+t+t+1; }
    return 0;
  }
  ReedParams& p; juce::ADSR adsr; double ph[4]{}, lfo=0; int note=60; float vel=1,bend=0,mod=0;
};
