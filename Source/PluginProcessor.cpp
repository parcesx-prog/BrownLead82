#include "PluginProcessor.h"
#include "PluginEditor.h"
BrownLeadProcessor::BrownLeadProcessor():AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"BROWN82",bl82::layout()){
 for(int i=0;i<bl82::paramCount;++i)raw[i]=state.getRawParameterValue(bl82::params[i].id);pickup=state.getRawParameterValue("pickup");technique=state.getRawParameterValue("technique");legato=state.getRawParameterValue("legato");
}
void BrownLeadProcessor::update(){
 for(int i=0;i<bl82::paramCount;++i)values[i]=raw[i]->load(std::memory_order_relaxed);auto& v=values;
 amp.p={v[0],v[1],v[2],v[3],v[4],v[5],v[6]};auto& g=guitar.p;g.pickup=pickup->load();int nextTechnique=int(technique->load());if(g.technique!=nextTechnique)guitar.ks.fill(-1);g.technique=nextTechnique;g.legato=legato->load();g.brightness=v[7];g.decay=v[8];g.inharm=v[9];g.bendRange=v[10];g.vibDepth=v[11];g.vibRate=v[12];g.slideMs=v[13];g.diveDepth=v[14];g.diveMs=v[15];g.diveCurve=v[16];g.trillRate=v[17];g.trillInterval=v[18];
 auto& f=fx.p;f.gate=v[19];f.room=v[20];f.phaser=v[21];f.phaseRate=v[22];f.flanger=v[23];f.flangeRate=v[24];f.delay=v[25];f.delayMs=v[26];f.feedback=v[27];f.reverb=v[28];f.output=v[29];for(int i=0;i<5;++i)f.eq[i]=v[30+i];
}
void BrownLeadProcessor::prepareToPlay(double sr,int block){
 prepared=false;capacity=std::max(1,block);mono.setSize(1,capacity);update();guitar.prepare(float(sr));gate.prepare(float(sr));oversampling.initProcessing(size_t(capacity));oversampling.reset();amp.prepare(float(sr*BL82_OVERSAMPLING));fx.prepare(float(sr));
 {std::lock_guard<std::mutex> lock(irMutex);bool ok=cabinet.prepare(sr,capacity,closeFile,roomFile,fx.p.room);status=ok?"IRs ready":"Invalid/missing IR: synthetic fallback";}
 setLatencySamples(juce::roundToInt(oversampling.getLatencyInSamples())+cabinet.latency());meter.store(0);prepared=true;
}
void BrownLeadProcessor::midi(const juce::MidiMessageMetadata& m){
 // Parse bytes directly: no MidiMessage allocation for SysEx or long messages.
 if(m.numBytes<1)return;auto* d=m.data;int statusByte=d[0],c=statusByte&15,kind=statusByte&240;if(kind==0xf0||m.numBytes<3)return;int n=d[1]&127,v=d[2]&127;
 if(kind==0x90&&v)guitar.on(c,n,float(v)/127);else if(kind==0x80||kind==0x90)guitar.off(c,n);else if(kind==0xe0){int w=n+128*v-8192;guitar.bend[c]=float(w)/(w<0?8192.f:8191.f);}else if(kind==0xb0){if(n==1)guitar.mod[c]=float(v)/127;if(n==64)guitar.sustain(c,v>=64);if(n==120||n==123)guitar.panic(c,n==120);if(n==121){guitar.bend[c]=guitar.mod[c]=0;guitar.sustain(c,false);}}
}
void BrownLeadProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer& messages){
 juce::ScopedNoDenormals noDenormals;buffer.clear();if(!prepared||buffer.getNumChannels()<2){messages.clear();return;}update();fx.update();
 auto it=messages.cbegin(),end=messages.cend();int total=buffer.getNumSamples();float peak=0;
 for(int offset=0;offset<total;offset+=capacity){int n=std::min(capacity,total-offset);auto* y=mono.getWritePointer(0);
  for(int j=0;j<n;++j){while(it!=end&&(*it).samplePosition<=offset+j){midi(*it);++it;}y[j]=gate.tick(guitar.tick(),fx.p.gate);}
  juce::dsp::AudioBlock<float> all(mono);auto sub=all.getSubBlock(0,size_t(n));auto up=oversampling.processSamplesUp(sub);auto* p=up.getChannelPointer(0);for(size_t j=0;j<up.getNumSamples();++j)p[j]=amp.tick(p[j]);oversampling.processSamplesDown(sub);
  cabinet.process(mono,n,fx.p.room);auto* l=buffer.getWritePointer(0,offset);auto* r=buffer.getWritePointer(1,offset);for(int j=0;j<n;++j){float a=y[j],b=a;fx.tick(a,b);l[j]=a;r[j]=b;peak=std::max(peak,std::max(std::abs(a),std::abs(b)));}
 }
 while(it!=end){midi(*it);++it;}messages.clear();meter.store(std::max(peak,meter.load(std::memory_order_relaxed)*.92f),std::memory_order_relaxed);
}
void BrownLeadProcessor::applyPreset(int index){
 if(index<0||index>=5)return;auto put=[this](const char* id,float value){if(auto* p=state.getParameter(id)){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(value));p->endChangeGesture();}};
 for(const auto& p:bl82::params)put(p.id,p.def);put("pickup",0);put("technique",0);put("legato",index==0||index==2?1.f:0.f);
 if(index==1){put("gain",.49f);put("delay",.03f);put("phaser",.03f);put("reverb",.07f);put("variac",104);}
 if(index==2){put("gain",.79f);put("variac",86);put("mid",.78f);put("delay",.19f);}
 if(index==3){put("gain",.04f);put("master",.20f);put("variac",120);put("flanger",.32f);put("phaser",0);put("pickup",2);put("delay",.09f);}
 if(index==4){put("gain",.88f);put("variac",113);put("mid",.43f);put("bass",.62f);put("delay",0);put("phaser",0);put("gate",-60);put("reverb",.03f);}
}
void BrownLeadProcessor::selectIR(bool isRoom,const juce::File& f){std::lock_guard<std::mutex> lock(irMutex);(isRoom?roomFile:closeFile)=f;status="IR pending: reload plugin or restart audio engine";}
juce::String BrownLeadProcessor::irStatus() const {std::lock_guard<std::mutex> lock(irMutex);return status;}
void BrownLeadProcessor::getStateInformation(juce::MemoryBlock& b){auto tree=state.copyState();{std::lock_guard<std::mutex> lock(irMutex);tree.setProperty("closeIR",closeFile.getFullPathName(),nullptr);tree.setProperty("roomIR",roomFile.getFullPathName(),nullptr);}if(auto xml=tree.createXml())copyXmlToBinary(*xml,b);}
void BrownLeadProcessor::setStateInformation(const void* d,int n){if(auto xml=getXmlFromBinary(d,n)){auto tree=juce::ValueTree::fromXml(*xml);if(tree.hasType(state.state.getType())){state.replaceState(tree);std::lock_guard<std::mutex> lock(irMutex);auto a=tree.getProperty("closeIR").toString(),b=tree.getProperty("roomIR").toString();closeFile=a.isEmpty()?juce::File{}:juce::File(a);roomFile=b.isEmpty()?juce::File{}:juce::File(b);status="State restored; IRs apply on next prepare";}}}
juce::AudioProcessorEditor* BrownLeadProcessor::createEditor(){return new BrownLeadEditor(*this);}juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new BrownLeadProcessor();}
