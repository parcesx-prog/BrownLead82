#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "DSPCore.h"
namespace bl82 {
// Both convolvers are prepared/loaded ONLY while processing is stopped.
// IRs are mono and deliberately capped to 2 seconds; no commercial IRs included.
class Cabinet {
 juce::dsp::Convolution close,room; juce::AudioBuffer<float> roomBuffer; Smooth mix;float c=0;
 static juce::AudioBuffer<float> synthetic(double sr,bool far){
  const int n=int(sr*(far?.14:.045));juce::AudioBuffer<float> b(1,n);b.clear();
  // Damped modal FIR, a synthetic speaker/room approximation, not a measured cabinet.
  constexpr float freq[]={105,240,620,1250,2500,3700,4700};constexpr float amp[]={.13f,.10f,.15f,.24f,.21f,.12f,.05f};
  auto* y=b.getWritePointer(0);for(int i=0;i<n;++i){float t=float(i/sr);for(int j=0;j<7;++j)y[i]+=amp[j]*std::sin(2*pi*freq[j]*t)*std::exp(-t*(95+35*j));}
  if(far){int d=int(sr*.009);for(int i=n-1;i>=0;--i)y[i]=(i>=d?.65f*y[i-d]:0)+(i>=3*d?.22f*y[i-3*d]:0)+(i>=5*d?-.1f*y[i-5*d]:0);}
  float sum=0;for(int i=0;i<n;++i)sum+=std::abs(y[i]);if(sum>0)b.applyGain(2.4f/sum);return b;
 }
 static bool load(juce::dsp::Convolution& conv,const juce::File& file,double sr,bool far){
  juce::AudioFormatManager manager;manager.registerBasicFormats();
  if(file.existsAsFile()&&file.hasFileExtension("wav")){
   std::unique_ptr<juce::AudioFormatReader> reader(manager.createReaderFor(file));
   if(reader&&reader->sampleRate>=8000&&reader->sampleRate<=192000&&reader->lengthInSamples>0&&reader->lengthInSamples<=juce::int64(2*reader->sampleRate)){
    juce::AudioBuffer<float> b(1,int(reader->lengthInSamples));if(reader->read(&b,0,b.getNumSamples(),0,true,false)){
     bool valid=true;float peak=0;for(int i=0;i<b.getNumSamples();++i){float v=b.getSample(0,i);valid=valid&&std::isfinite(v);peak=std::max(peak,std::abs(v));}
     if(valid&&peak>1e-7f){conv.loadImpulseResponse(std::move(b),reader->sampleRate,juce::dsp::Convolution::Stereo::no,juce::dsp::Convolution::Trim::no,juce::dsp::Convolution::Normalise::yes);return true;}
    }
   }
  }
  conv.loadImpulseResponse(synthetic(sr,far),sr,juce::dsp::Convolution::Stereo::no,juce::dsp::Convolution::Trim::no,juce::dsp::Convolution::Normalise::no);return !file.existsAsFile()&&file==juce::File{};
 }
 public:
 bool prepare(double sr,int maxBlock,const juce::File& a,const juce::File& b,float roomMix){
  roomBuffer.setSize(1,maxBlock);juce::dsp::ProcessSpec spec{sr,juce::uint32(maxBlock),1};close.reset();room.reset();bool ok1=load(close,a,sr,false),ok2=load(room,b,sr,true);close.prepare(spec);room.prepare(spec);mix.v=roomMix;c=coeff(30,float(sr));return ok1&&ok2;
 }
 int latency() const noexcept {return close.getLatency();}
 void process(juce::AudioBuffer<float>& mono,int n,float target) noexcept {
  roomBuffer.copyFrom(0,0,mono,0,0,n);juce::dsp::AudioBlock<float> a(mono),b(roomBuffer);auto aa=a.getSubBlock(0,size_t(n));auto bb=b.getSubBlock(0,size_t(n));juce::dsp::ProcessContextReplacing<float> ca(aa),cb(bb);close.process(ca);room.process(cb);auto* y=mono.getWritePointer(0);auto* z=roomBuffer.getReadPointer(0);for(int i=0;i<n;++i){float m=mix.tick(target,c);y[i]=y[i]*(1-m)+z[i]*m;}
 }
};
} // namespace
