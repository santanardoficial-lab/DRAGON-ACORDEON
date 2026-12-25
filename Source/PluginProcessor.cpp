#include "PluginProcessor.h"
#include "PluginEditor.h"

static const char* presetIds[11]{"grave","media","musette","aguda","detune","attack","release","reverb","cutoff","chorus","drive"};

juce::AudioProcessorValueTreeState::ParameterLayout DragonProcessor::layout() {
  juce::AudioProcessorValueTreeState::ParameterLayout l;
  auto add=[&](const char* id,const char* name,float lo,float hi,float def,float skew=1.0f) {
    l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},juce::String::fromUTF8(name),
          juce::NormalisableRange<float>(lo,hi,0.0f,skew),def)); };
  add("grave","Lengüeta grave",0,1,.3f); add("media","Lengüeta media",0,1,1); add("musette","Musette",0,1,.6f);
  add("aguda","Lengüeta aguda",0,1,.1f); add("detune","Detune",0,30,7); add("octave","Octava",-2,2,0);
  add("attack","Ataque",.001f,2,.03f,.4f); add("decay","Decay",.01f,2,.2f,.4f); add("sustain","Sostener",0,1,.9f);
  add("release","Liberación",.01f,3,.15f,.4f); add("volume","Volumen",0,1,.8f); add("gain","Ganancia",-12,12,0);
  add("pan","Panorama",-1,1,0); add("reverb","Reverb",0,1,.2f); add("cutoff","Corte",300,18000,7000,.35f);
  add("high","Agudos",-12,12,0); add("low","Graves",-12,12,0); add("chorus","Chorus",0,1,.05f); add("drive","Distorsión",0,1,0);
  return l;
}
DragonProcessor::DragonProcessor()
  : AudioProcessor(BusesProperties().withOutput("Salida",juce::AudioChannelSet::stereo(),true)),
    apvts(*this,nullptr,"DRAGON",layout()) {
  for (int i=0;i<16;++i) synth.addVoice(new ReedVoice(reeds));
  synth.addSound(new ReedSound());
  setCurrentProgram(0);
}
void DragonProcessor::setCurrentProgram(int i) {
  program=juce::jlimit(0,numPresets-1,i);
  for (int k=0;k<11;++k)
    if (auto* q=apvts.getParameter(presetIds[k])) q->setValueNotifyingHost(q->convertTo0to1(presets[program].v[k]));
}
void DragonProcessor::prepareToPlay(double sr,int block) {
  synth.setCurrentPlaybackSampleRate(sr);
  juce::dsp::ProcessSpec spec{sr,(juce::uint32)block,2};
  chorus.prepare(spec); filter.prepare(spec); reverb.setSampleRate(sr);
  for (int c=0;c<2;++c) { low[c].reset(); high[c].reset(); }
}
void DragonProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi) {
  juce::ScopedNoDenormals nd; b.clear();
  const int n=b.getNumSamples();
  keys.processNextMidiBuffer(midi,0,n,true);
  reeds.lv[0]=get("grave"); reeds.lv[1]=get("media"); reeds.lv[2]=get("musette"); reeds.lv[3]=get("aguda");
  reeds.cents=get("detune"); reeds.octave=juce::roundToInt(get("octave"));
  reeds.env={get("attack"),get("decay"),get("sustain"),get("release")};
  synth.renderNextBlock(b,midi,0,n);
  const float drive=get("drive");
  if (drive>0.001f) for (int c=0;c<2;++c) { auto* d=b.getWritePointer(c);
    for (int i=0;i<n;++i) d[i]+=drive*(std::tanh(d[i]*6.0f)*0.5f-d[i]); }
  juce::dsp::AudioBlock<float> ab(b); juce::dsp::ProcessContextReplacing<float> ctx(ab);
  filter.setCutoffFrequency(juce::jmin(get("cutoff"),(float)getSampleRate()*0.45f)); filter.process(ctx);
  chorus.setRate(1.2f); chorus.setDepth(0.25f); chorus.setCentreDelay(9.0f); chorus.setMix(get("chorus")); chorus.process(ctx);
  auto lo=juce::IIRCoefficients::makeLowShelf(getSampleRate(),250,0.7,juce::Decibels::decibelsToGain(get("low")));
  auto hi=juce::IIRCoefficients::makeHighShelf(getSampleRate(),4000,0.7,juce::Decibels::decibelsToGain(get("high")));
  for (int c=0;c<2;++c) { low[c].setCoefficients(lo); high[c].setCoefficients(hi);
    low[c].processSamples(b.getWritePointer(c),n); high[c].processSamples(b.getWritePointer(c),n); }
  juce::Reverb::Parameters r; r.roomSize=0.6f; r.wetLevel=get("reverb")*0.5f; r.dryLevel=0.8f; reverb.setParameters(r);
  reverb.processStereo(b.getWritePointer(0),b.getWritePointer(1),n);
  const float g=get("volume")*juce::Decibels::decibelsToGain(get("gain")), pan=get("pan");
  b.applyGainRamp(0,n,lastGain,g); lastGain=g;
  b.applyGain(0,0,n,juce::jmin(1.0f,1-pan)); b.applyGain(1,0,n,juce::jmin(1.0f,1+pan));
  for (int c=0;c<2;++c) { auto* d=b.getWritePointer(c);
    for (int i=0;i<n;++i) if (std::abs(d[i])>0.8f) d[i]=std::copysign(0.8f+0.2f*std::tanh((std::abs(d[i])-0.8f)*5.0f),d[i]); }
}
void DragonProcessor::getStateInformation(juce::MemoryBlock& m) {
  auto s=apvts.copyState(); s.setProperty("program",program,nullptr);
  if (auto x=s.createXml()) copyXmlToBinary(*x,m);
}
void DragonProcessor::setStateInformation(const void* data,int size) {
  if (auto x=getXmlFromBinary(data,size)) if (x->hasTagName("DRAGON")) {
    auto s=juce::ValueTree::fromXml(*x); program=s.getProperty("program",0); apvts.replaceState(s); }
}
juce::AudioProcessorEditor* DragonProcessor::createEditor() { return new DragonEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DragonProcessor(); }
