#include "DSPCore.h"
#include <iostream>
#include <memory>
#include <chrono>
#include <stdexcept>
#include <cstdlib>
#include <new>
static bool track=false;static size_t allocations=0;
void* operator new(std::size_t n){if(track)++allocations;if(auto* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete(void* p) noexcept {std::free(p);}void operator delete[](void* p) noexcept {std::free(p);}void operator delete(void* p,std::size_t) noexcept {std::free(p);}void operator delete[](void* p,std::size_t) noexcept {std::free(p);}
static void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main(){using namespace bl82;try{
 auto guitar=std::make_unique<Guitar>();auto fx=std::make_unique<Effects>();Amp amp;Gate gate;
 for(float sr:{44100.f,48000.f,88200.f,96000.f}){
  guitar->prepare(sr);guitar->p.legato=0;fx->prepare(sr);amp.prepare(sr*4);gate.prepare(sr);
  for(int n:{40,45,50,55,59,64,69,76})guitar->on(0,n,.85f);
  int active=0;for(auto& v:guitar->voices)active+=v.active;check(active==8,"8 voices");
  float peak=0;double energy=0;auto start=std::chrono::steady_clock::now();track=true;
  for(int i=0;i<int(sr);++i){float x=gate.tick(guitar->tick(),-90),a=0;for(int j=0;j<4;++j)a=amp.tick(x);float b=a;fx->tick(a,b);if(!std::isfinite(a)||!std::isfinite(b)){track=false;throw std::runtime_error("non finite");}peak=std::max(peak,std::abs(a));energy+=a*a;}
  track=false;auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();check(peak>.001f&&peak<=1,"signal/peak");check(allocations==0,"new in render");
  for(int n:{40,45,50,55,59,64,69,76})guitar->off(0,n);for(int i=0;i<int(sr);++i)guitar->tick();for(auto& v:guitar->voices)check(!v.active,"release completed");
  guitar->p.legato=1;guitar->on(0,64,.8f);for(int i=0;i<1000;++i)guitar->tick();guitar->on(0,67,.9f);check(guitar->voices[0].note==67,"legato target");guitar->off(0,67);check(guitar->voices[0].note==64,"legato return");guitar->panic(0,true);
  for(int art=0;art<10;++art){guitar->on(0,24+art,1);guitar->on(0,52,.9f);guitar->bend[0]=-.75f;guitar->mod[0]=1;for(int i=0;i<5000;++i)check(std::isfinite(guitar->tick()),"articulation finite");guitar->panic(0,true);}
  guitar->p.legato=0;guitar->on(0,24,1);guitar->on(0,52,.8f);guitar->sustain(0,true);guitar->off(0,52);check(guitar->voices[0].held,"sustain");guitar->sustain(0,false);check(!guitar->voices[0].held,"pedal release");
  std::cout<<sr<<" Hz | 8 voices | peak "<<peak<<" | RMS "<<std::sqrt(energy/sr)<<" | core ms/audio second "<<ms<<" | allocations "<<allocations<<'\n';
 }
 std::cout<<"PASS core tests (not JUCE, no actual oversampling filters or convolution)\n";return 0;
 }catch(const std::exception& e){track=false;std::cerr<<e.what()<<'\n';return 1;}}
