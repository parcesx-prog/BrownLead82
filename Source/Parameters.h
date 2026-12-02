#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
namespace bl82 {
struct Param {const char* id;const char* label;float lo,hi,def,step;const char* unit;int group;};
inline constexpr Param params[] = {
 {"gain","Gain",0,1,.68f,.001f,"",0},{"bass","Bass",0,1,.45f,.001f,"",0},{"mid","Middle",0,1,.67f,.001f,"",0},{"treble","Treble",0,1,.61f,.001f,"",0},{"presence","Presence",0,1,.56f,.001f,"",0},{"master","Master",0,1,.70f,.001f,"",0},{"variac","Variac",75,120,92,.1f," V",0},
 {"brightness","Brightness",0,1,.65f,.001f,"",1},{"decay","String decay",.3f,8,3.5f,.01f," s",1},{"inharm","Stiffness",0,1,.12f,.001f,"",1},{"bendRange","Bend range",2,24,12,1," st",1},{"vibDepth","Vibrato depth",0,2,.55f,.01f," st",1},{"vibRate","Vibrato rate",2,9,5.5f,.01f," Hz",1},{"slideMs","Slide time",15,300,85,1," ms",1},{"diveDepth","Dive depth",1,24,12,1," st",1},{"diveMs","Dive time",50,1000,280,1," ms",1},{"diveCurve","Dive curve",.3f,3,1.6f,.01f,"",1},{"trillRate","Trill rate",3,16,9,.1f," Hz",1},{"trillInterval","Trill interval",1,4,2,1," st",1},
 {"gate","Gate threshold",-90,-30,-75,.1f," dB",2},{"room","Room IR mix",0,1,.12f,.001f,"",2},{"phaser","Phaser mix",0,1,.12f,.001f,"",2},{"phaseRate","Phaser rate",.05f,3,.35f,.01f," Hz",2},{"flanger","Flanger mix",0,1,0,.001f,"",2},{"flangeRate","Flanger rate",.05f,3,.24f,.01f," Hz",2},{"delay","Delay mix",0,.7f,.15f,.001f,"",2},{"delayMs","Delay time",20,450,115,1," ms",2},{"feedback","Delay feedback",0,.75f,.22f,.001f,"",2},{"reverb","Reverb mix",0,.7f,.12f,.001f,"",2},{"output","Output",-24,6,-7,.1f," dB",2},
 {"eq0","110 Hz",-12,12,0,.1f," dB",3},{"eq1","350 Hz",-12,12,0,.1f," dB",3},{"eq2","900 Hz",-12,12,1,.1f," dB",3},{"eq3","2.6 kHz",-12,12,1,.1f," dB",3},{"eq4","6 kHz",-12,12,-1,.1f," dB",3}};
inline constexpr int paramCount=int(sizeof(params)/sizeof(params[0]));
inline juce::StringArray techniques(){return {"Pick","Legato","Tap","Pinch","Palm mute","Slide","Dive","Trill","Release noise","Auto legato"};}
inline juce::AudioProcessorValueTreeState::ParameterLayout layout(){
 juce::AudioProcessorValueTreeState::ParameterLayout l;
 for(const auto& p:params) l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{p.id,1},p.label,juce::NormalisableRange<float>{p.lo,p.hi,p.step},p.def,juce::AudioParameterFloatAttributes().withLabel(p.unit)));
 l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"pickup",1},"Pickup",juce::StringArray{"Bridge humbucker","Middle position","Neck humbucker"},0));
 l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"technique",1},"Technique",techniques(),0));
 l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"legato",1},"Mono legato",false));return l;
}
inline juce::StringArray presets(){return {"Beat It Solo","Beat It Rhythm Crunch","Brown Sound Lead","Clean Chorus","Heavy Rhythm"};}
} // namespace
