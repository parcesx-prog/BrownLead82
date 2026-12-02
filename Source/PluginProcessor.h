#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <mutex>
#include "DSPCore.h"
#include "Parameters.h"
#include "Cabinet.h"
class BrownLeadProcessor final : public juce::AudioProcessor {
public:
 BrownLeadProcessor();
 void prepareToPlay(double,int) override;void releaseResources() override {prepared=false;}
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 bool isBusesLayoutSupported(const BusesLayout& l) const override {return l.getMainInputChannelSet().isDisabled()&&l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();}
 juce::AudioProcessorEditor* createEditor() override;bool hasEditor() const override {return true;}
 const juce::String getName() const override {return "Brown Lead 82";}bool acceptsMidi() const override{return true;}bool producesMidi() const override{return false;}bool isMidiEffect() const override{return false;}
 double getTailLengthSeconds() const override{return 12.;}int getNumPrograms() override{return 1;}int getCurrentProgram() override{return 0;}void setCurrentProgram(int) override{}const juce::String getProgramName(int) override{return "Current";}void changeProgramName(int,const juce::String&) override{}
 void getStateInformation(juce::MemoryBlock&) override;void setStateInformation(const void*,int) override;
 void applyPreset(int);void selectIR(bool,const juce::File&);juce::String irStatus() const;
 juce::AudioProcessorValueTreeState state;std::atomic<float> meter{0};
private:
 bl82::Guitar guitar;bl82::Amp amp;bl82::Gate gate;bl82::Effects fx;bl82::Cabinet cabinet;
 juce::dsp::Oversampling<float> oversampling{1,BL82_OVERSAMPLING==8?3u:2u,juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,true,true};
 juce::AudioBuffer<float> mono;int capacity=0;bool prepared=false;
 std::array<std::atomic<float>*,bl82::paramCount> raw{};std::atomic<float>* pickup=nullptr,*technique=nullptr,*legato=nullptr;
 mutable std::mutex irMutex;juce::File closeFile,roomFile;juce::String status="Synthetic IRs";std::array<float,bl82::paramCount> values{};
 void update();void midi(const juce::MidiMessageMetadata&);
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BrownLeadProcessor)
};
