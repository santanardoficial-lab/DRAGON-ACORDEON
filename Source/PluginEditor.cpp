#include "PluginEditor.h"
#include "BinaryData.h"

DragonLook::DragonLook() {
  setColour(juce::Slider::thumbColourId,juce::Colour(0xffd0141c));
  setColour(juce::Slider::trackColourId,juce::Colour(0xff222222));
  setColour(juce::TextButton::buttonColourId,juce::Colour(0xff190405));
  setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff190405));
}
void DragonLook::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float a0,float a1,juce::Slider&) {
  auto r=juce::Rectangle<int>(x,y,w,h).toFloat().reduced(3); auto c=r.getCentre(); float rad=r.getWidth()*0.5f;
  g.setColour(juce::Colour(0xffd0141c)); g.fillEllipse(r);
  g.setColour(juce::Colour(0xff121212)); g.fillEllipse(r.reduced(7));
  float a=a0+pos*(a1-a0);
  g.setColour(juce::Colours::white);
  g.drawLine({c,c.getPointOnCircumference(rad-10,a)},4.0f);
}
void DragonEditor::Canvas::paint(juce::Graphics& g) {
  g.drawImage(bg,getLocalBounds().toFloat());
  g.setColour(juce::Colours::white);
  for (int x : {712,801,889,977}) g.fillRect(x,297,58,200);   // tapa faders pintados
  g.fillRect(40,765,180,115);
}
DragonEditor::DragonEditor(DragonProcessor& p) : AudioProcessorEditor(p), proc(p),
  keyboard(p.keys,juce::MidiKeyboardComponent::horizontalKeyboard) {
  setLookAndFeel(&look); addAndMakeVisible(canvas);
  canvas.bg=juce::ImageCache::getFromMemory(BinaryData::interfaz_png,BinaryData::interfaz_pngSize);
  const char* env[4]{"attack","decay","sustain","release"};
  for (int i=0;i<4;++i) knob(env[i],{712+i*88,297,58,200},true);
  knob("volume",{1232,292,126,126}); knob("pan",{1130,430,88,88}); knob("gain",{1368,430,88,88});
  knob("reverb",{770,610,100,100}); knob("cutoff",{948,610,100,100}); knob("high",{1143,610,100,100}); knob("low",{1333,610,100,100});
  knob("detune",{45,768,55,55}); knob("chorus",{120,768,55,55}); knob("drive",{45,826,55,55}); knob("octave",{120,826,55,55});
  canvas.addAndMakeVisible(keyboard); keyboard.setBounds(232,770,1266,134); keyboard.setAvailableRange(36,96); keyboard.setKeyWidth(1266.0f/36.0f);
  for (auto* l : {&name,&total}) { canvas.addAndMakeVisible(l); l->setJustificationType(juce::Justification::centred);
    l->setColour(juce::Label::backgroundColourId,juce::Colour(0xff190405)); l->setColour(juce::Label::textColourId,juce::Colours::white); }
  name.setBounds(130,668,432,48); name.setFont(juce::FontOptions(30.0f,juce::Font::bold));
  total.setBounds(230,718,230,24); total.setText("Total: 50 Presets",juce::dontSendNotification);
  auto step=[this](int d){ proc.setCurrentProgram((proc.getCurrentProgram()+d+numPresets)%numPresets); };
  button(prev,"<",{72,668,48,48},[step]{step(-1);}); button(next,">",{574,668,48,48},[step]{step(1);});
  button(save,"GUARDAR",{760,930,180,66},[this]{file(true);});
  button(load,"CARGAR",{966,930,178,66},[this]{file(false);});
  button(reset,"RESTAURAR",{1163,930,173,66},[this]{proc.setCurrentProgram(proc.getCurrentProgram());});
  canvas.addAndMakeVisible(list); list.setBounds(40,930,698,66);
  for (int i=0;i<numPresets;++i) list.addItem(juce::String(i+1)+". "+proc.getProgramName(i),i+1);
  list.onChange=[this]{ if (list.getSelectedId()-1!=proc.getCurrentProgram()) proc.setCurrentProgram(list.getSelectedId()-1); };
  timerCallback(); startTimerHz(10);
  setResizable(true,true); setResizeLimits(768,512,1536,1024); getConstrainer()->setFixedAspectRatio(1.5);
  setSize(1152,768);
}
DragonEditor::~DragonEditor() { setLookAndFeel(nullptr); }
void DragonEditor::knob(const char* id,juce::Rectangle<int> r,bool vertical) {
  auto* s=sliders.add(new juce::Slider(vertical?juce::Slider::LinearVertical:juce::Slider::RotaryHorizontalVerticalDrag,juce::Slider::NoTextBox));
  canvas.addAndMakeVisible(s); s->setBounds(r); s->setPopupDisplayEnabled(true,true,this);
  links.add(new juce::AudioProcessorValueTreeState::SliderAttachment(proc.apvts,id,*s));
  s->setTooltip(proc.apvts.getParameter(id)->getName(32));
}
void DragonEditor::button(juce::TextButton& b,const char* t,juce::Rectangle<int> r,std::function<void()> f) {
  canvas.addAndMakeVisible(b); b.setButtonText(t); b.setBounds(r); b.onClick=std::move(f);
}
void DragonEditor::file(bool saving) {
  auto dir=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Dragon Acordeon Presets");
  dir.createDirectory();
  chooser=std::make_unique<juce::FileChooser>(saving?"Guardar preset":"Cargar preset",dir,"*.xml");
  int flags=juce::FileBrowserComponent::canSelectFiles|(saving?juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::warnAboutOverwriting:juce::FileBrowserComponent::openMode);
  chooser->launchAsync(flags,[this,saving](const juce::FileChooser& fc) {
    auto f=fc.getResult(); if (f==juce::File()) return;
    if (saving) { if (auto x=proc.apvts.copyState().createXml()) x->writeTo(f.withFileExtension("xml")); }
    else if (auto x=juce::parseXML(f)) if (x->hasTagName("DRAGON")) proc.apvts.replaceState(juce::ValueTree::fromXml(*x));
  });
}
void DragonEditor::timerCallback() {
  int i=proc.getCurrentProgram();
  name.setText(juce::String(i+1)+". "+proc.getProgramName(i),juce::dontSendNotification);
  list.setSelectedId(i+1,juce::dontSendNotification);
}
void DragonEditor::resized() {
  canvas.setBounds(0,0,1536,1024);
  canvas.setTransform(juce::AffineTransform::scale((float)getWidth()/1536.0f));
}
