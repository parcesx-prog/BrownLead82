#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
namespace bl82 {
constexpr float pi=3.14159265358979323846f;
inline float clamp(float v,float a,float b) noexcept {return std::max(a,std::min(b,v));}
inline float db(float x) noexcept {return std::pow(10.f,x/20.f);}
inline float hz(float n) noexcept {return 440.f*std::exp2((n-69.f)/12.f);}
inline float coeff(float f,float sr) noexcept {return 1.f-std::exp(-2.f*pi*std::min(f,sr*.45f)/sr);}
struct Smooth {float v=0; float tick(float target,float c) noexcept {return v+=(target-v)*c;}};
struct LP {float z=0; float tick(float x,float c) noexcept {return z+=(x-z)*c;}};
struct AP {float z=0; float tick(float x,float a) noexcept {float y=z-a*x; z=x+a*y;return y;}};
struct Rng {uint32_t s=0x12345678u; float next() noexcept {s^=s<<13;s^=s>>17;s^=s<<5;return float(s>>8)*(2.f/16777216.f)-1.f;}};
template<size_t N> struct Ring {
 static_assert((N&(N-1))==0,"power of two"); std::array<float,N> a{}; size_t w=0;
 void clear() noexcept {a.fill(0);w=0;}
 void push(float x) noexcept {a[w]=x;w=(w+1)&(N-1);}
 float read(float d) const noexcept {d=clamp(d,1.f,float(N-2)); auto k=size_t(d);float f=d-float(k);return a[(w-k)&(N-1)]*(1-f)+a[(w-k-1)&(N-1)]*f;}
};
enum class Art {pick,legato,tap,pinch,palm,slide,dive,trill,release,automatic};
struct GuitarParams {float pickup=0,legato=0,bendRange=12,vibDepth=.55f,vibRate=5.5f,slideMs=85,diveDepth=12,diveMs=280,diveCurve=1.6f,trillRate=9,trillInterval=2,brightness=.65f,decay=3.5f,inharm=.12f; int technique=0;};
struct Voice {
 Ring<8192> line; LP loss, pickupLP, dc, releaseLP; AP dispersion; Rng rng;
 bool active=false,held=false; int note=40,ch=0; uint64_t age=0; Art art=Art::pick;
 float pickupIC1=0,pickupIC2=0; float sr=48000,pitch=40,vel=0,env=0,elapsed=0,burst=0,phase=0,last=0,steal=0,releaseNoise=0,pluck=0;
 void start(int n,int c,float v,Art a,uint64_t stamp,float sampleRate) noexcept {
  steal=active?last:0; line.clear();loss={};pickupLP={};dc={};releaseLP={};dispersion={};
  sr=sampleRate;note=n;ch=c;age=stamp;art=a;vel=v;active=held=true;env=1;elapsed=phase=0;last=0;releaseNoise=0;pluck=0;pickupIC1=pickupIC2=0;
  pitch=float(n)-(a==Art::slide?5.f:0.f);burst=sr/hz(float(n));
 }
 void retarget(int n,float v,Art a,uint64_t stamp) noexcept {note=n;vel=.6f*vel+.4f*v;age=stamp;held=true;art=a;elapsed=0;env=std::max(env,.55f);burst=(a==Art::tap?.55f:.19f)*sr/hz(float(n));}
 void off() noexcept {held=false;releaseNoise=(art==Art::release?.16f:.035f)*vel;}
 float tick(const GuitarParams& p,float bend,float mod) noexcept {
  if(!active)return 0; elapsed+=1.f/sr; float target=float(note)+bend*p.bendRange;
  if(art==Art::dive)target-=p.diveDepth*std::pow(clamp(elapsed/(p.diveMs*.001f),0,1),p.diveCurve);
  if(art==Art::trill)target+=std::sin(2*pi*p.trillRate*elapsed)>0?p.trillInterval:0;
  phase+=p.vibRate/sr;if(phase>=1)phase-=1;
  target+=std::sin(2*pi*phase)*mod*p.vibDepth;
  float glide=art==Art::slide?p.slideMs:art==Art::legato?14.f:3.f;
  pitch+=(target-pitch)*(1-std::exp(-1.f/(.001f*glide*sr)));
  float f=hz(pitch); float cutoff=art==Art::palm?1800.f:3300.f+10000.f*p.brightness;
  float c=coeff(cutoff,sr), a=.35f*p.inharm;
  // Approximate low-frequency group delay of loop filters, to improve tuning.
  float d=clamp(sr/f-(1-c)/c-(1+a)/(1-a),2.f,8189.f);
  float t60=art==Art::palm?.13f:p.decay*(.85f+.3f*p.inharm);float g=std::pow(.001f,1.f/(std::max(1.f,f*t60)));
  float excitation=0;
  if(burst>0){float n=rng.next(); pluck+=.58f*(n-pluck);float strength=(art==Art::tap?.55f:art==Art::legato?.23f:1.f);
   excitation=.56f*vel*strength*(n-.38f*pluck);
   if(art==Art::pinch) excitation=.35f*vel*(.14f*n+std::sin(2*pi*3.f*f*elapsed));
   --burst;
  }
  float loop=dispersion.tick(loss.tick(line.read(d),c),a);
  line.push(clamp(g*loop+excitation,-2,2));
  // Two spatially separated coils, plus resonant electrical response below.
  float pos=p.pickup<.5f?.12f:p.pickup<1.5f?.23f:.34f;
  float s1=line.read(std::max(1.f,d*(pos-.025f))),s2=line.read(std::max(1.f,d*(pos+.025f)));
  float raw=.5f*(s1+s2)-.35f*line.read(std::max(1.f,d*.5f));
  // Lumped pickup RLC approximation: L and cable C set the resonance; Q models resistive loading.
  float L=p.pickup<.5f?4.5f:p.pickup<1.5f?3.5f:5.5f,C=470e-12f;
  float resonance=1.f/(2*pi*std::sqrt(L*C));float q=p.pickup<.5f?1.35f:1.05f;
  float gg=std::tan(pi*resonance/sr), k=1.f/q, a1=1.f/(1.f+gg*(gg+k));
  float v1=a1*(pickupIC1+gg*(raw-pickupIC2)),v2=pickupIC2+gg*v1;
  pickupIC1=2*v1-pickupIC1;pickupIC2=2*v2-pickupIC2;
  float signal=v2;signal-=dc.tick(signal,coeff(45,sr));
  if(!held){env*=std::exp(-1.f/(sr*.065f));releaseNoise*=std::exp(-1.f/(sr*.012f));}
  float rn=releaseLP.tick(rng.next(),.36f)*releaseNoise;
  steal*=.99f;last=signal*env+rn+steal;
  if(!held && env<.0001f && std::abs(steal)<.0001f){active=false;last=0;}
  return last;
 }
};
class Guitar {
 public:
 std::array<Voice,8> voices{}; GuitarParams p; float sr=48000; uint64_t clock=0;
 std::array<float,16> bend{},mod{};std::array<bool,16> pedal{}; std::array<int,16> ks{};
 std::array<std::array<uint64_t,128>,16> held{};
 void prepare(float r) noexcept {sr=r;clock=0;bend.fill(0);mod.fill(0);pedal.fill(false);ks.fill(-1);for(auto& h:held)h.fill(0);for(size_t i=0;i<voices.size();++i){auto& v=voices[i];v.active=false;v.held=false;v.last=0;v.rng.s=0x12345678u+uint32_t(i)*0x9e3779b9u;}}
 Art current(int c) const noexcept {return Art(ks[c]>=0?ks[c]:p.technique);}
 void on(int c,int n,float v) noexcept {
  if(c<0||c>15)return; if(n>=24&&n<=33){ks[c]=n-24;return;}if(n<40||n>88)return;
  held[c][n]=++clock; Art a=current(c); Voice* chosen=nullptr;
  bool mono=p.legato>.5f||a==Art::legato||a==Art::automatic;
  if(!mono)for(auto& x:voices)if(x.active&&x.ch==c&&x.note==n){x.start(n,c,v,a==Art::automatic?Art::pick:a,clock,sr);return;}
  if(mono)for(auto& x:voices)if(x.active&&x.held&&x.ch==c&&(!chosen||x.age>chosen->age))chosen=&x;
  if(chosen){chosen->retarget(n,v,a==Art::pick||a==Art::automatic?Art::legato:a,clock);return;}
  if(a==Art::automatic)a=Art::pick;
  for(auto& x:voices)if(!x.active){chosen=&x;break;}
  if(!chosen){chosen=&voices[0];for(auto& x:voices)if((!x.held&&chosen->held)||(x.held==chosen->held&&x.age<chosen->age))chosen=&x;}
  chosen->start(n,c,v,a,clock,sr);
 }
 void off(int c,int n) noexcept {
  if(c<0||c>15||n<40||n>88)return;held[c][n]=0;
  for(auto& x:voices)if(x.active&&x.ch==c&&x.note==n){
   if(p.legato>.5f||current(c)==Art::legato||current(c)==Art::automatic){int prev=-1;uint64_t best=0;for(int i=40;i<=88;++i)if(held[c][i]>best){best=held[c][i];prev=i;}if(prev>=0){x.retarget(prev,x.vel,Art::legato,++clock);continue;}}
   if(!pedal[c])x.off();
  }
 }
 void sustain(int c,bool down) noexcept {pedal[c]=down;if(!down)for(auto& x:voices)if(x.active&&x.ch==c&&!held[c][x.note])x.off();}
 void panic(int c,bool hard) noexcept {held[c].fill(0);pedal[c]=false;for(auto& x:voices)if(x.ch==c){if(hard){x.active=false;x.last=0;}else x.off();}}
 float tick() noexcept {float y=0;for(auto& x:voices)if(x.active)y+=x.tick(p,bend[x.ch],mod[x.ch]);return y*.75f;}
};
struct Biquad {float b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;float tick(float x) noexcept {float y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;}
 void peak(float sr,float f,float q,float gain) noexcept {float A=std::pow(10.f,gain/40),w=2*pi*std::min(f,sr*.45f)/sr,c=std::cos(w),a=std::sin(w)/(2*q),d=1+a/A;b0=(1+a*A)/d;b1=-2*c/d;b2=(1-a*A)/d;a1=b1;a2=(1-a/A)/d;}
};
struct AmpParams {float gain=.68f,bass=.45f,mid=.67f,treble=.61f,presence=.56f,master=.7f,variac=92;};
class Amp {
 float sr=192000; LP hp,dc1,dc2,lo,hi,powLP,xfHP,xfLP; Smooth g,b,m,t,pr,vol,volt; float hist=0,sag=0;float smoothC=0,cHP=0,cDC=0,cLo=0,cHi=0,cPow=0,cXHP=0,cXLP=0,attack=0,release=0,cHist=0;
 public: AmpParams p;
 void prepare(float rate) noexcept {sr=rate;hp=dc1=dc2=lo=hi=powLP=xfHP=xfLP={};hist=sag=0;g.v=p.gain;b.v=p.bass;m.v=p.mid;t.v=p.treble;pr.v=p.presence;vol.v=p.master;volt.v=p.variac;smoothC=coeff(35,sr);cHP=coeff(95,sr);cDC=coeff(26,sr);cLo=coeff(320,sr);cHi=coeff(2300,sr);cPow=coeff(11000,sr);cXHP=coeff(65,sr);cXLP=coeff(7800,sr);attack=coeff(14,sr);release=coeff(1.5f,sr);cHist=coeff(110,sr);}
 float tick(float x) noexcept {
  float v=volt.tick(p.variac,smoothC)/120.f,drive=g.tick(p.gain,smoothC);x-=hp.tick(x,cHP);
  // Phenomenological asymmetric triode curves, dynamic memory, not a circuit solver.
  hist+=(std::abs(x)-hist)*cHist;float bias=.13f+.18f*hist;
  float y=std::tanh((1.2f+7.f*drive)*(.75f+.25f*v)*x+bias)-std::tanh(bias);y-=dc1.tick(y,cDC);
  float low=lo.tick(y,cLo), high=y-hi.tick(y,cHi),middle=y-low-high;
  y=low*(.25f+1.1f*b.tick(p.bass,smoothC))+middle*(.32f+1.35f*m.tick(p.mid,smoothC))+high*(.3f+1.25f*t.tick(p.treble,smoothC));
  y=std::tanh(y*(1.05f+2.9f*drive)*v-.09f)+std::tanh(.09f);y-=dc2.tick(y,cDC);
  float e=std::abs(y);sag+=(e-sag)*(e>sag?attack:release);
  float rail=std::max(.42f,v-(.10f+.46f*(1-v))*sag);
  y=rail*std::tanh(y*(.7f+2.6f*vol.tick(p.master,smoothC))/rail);
  y=powLP.tick(y,cPow);float bright=y-xfLP.tick(y,cXLP);y+=bright*(pr.tick(p.presence,smoothC)-.25f);y-=xfHP.tick(y,cXHP);return y;
 }
};
struct FxParams {float gate=-75,phaser=.12f,phaseRate=.35f,flanger=0,flangeRate=.24f,delay=.15f,delayMs=115,feedback=.22f,reverb=.12f,room=.12f,output=-7;std::array<float,5> eq{0,0,1,1,-1};};
struct Gate {float env=0,gain=1,sr=48000;void prepare(float r) noexcept {sr=r;env=0;gain=1;}float tick(float x,float th) noexcept {float e=std::abs(x);env+=(e-env)*(e>env?coeff(200,sr):coeff(5,sr));float target=env>db(th)?1.f:0.f;gain+=(target-gain)*(target>gain?coeff(200,sr):coeff(3,sr));return gain*x;}};
class Effects {
 struct Channel {std::array<AP,4> phase{};Ring<2048> flange;Ring<65536> delay;std::array<Ring<8192>,4> comb;std::array<LP,4> damp;std::array<Ring<2048>,2> diffuse;std::array<Biquad,5> eq;float fb=0;};
 std::array<Channel,2> c{}; float sr=48000,phase=0,flPhase=0;Smooth phMix,flMix,deMix,rvMix,out,delayTime;float sm=0;float combC=0;float delayFB=.22f,outputTarget=.45f;
 public: FxParams p;
 void prepare(float r) noexcept {sr=r;phase=flPhase=0;for(auto& ch:c){ch.phase={};ch.flange.clear();ch.delay.clear();for(auto& a:ch.comb)a.clear();ch.damp={};for(auto& a:ch.diffuse)a.clear();ch.eq={};ch.fb=0;}sm=coeff(30,sr);combC=coeff(3600,sr);phMix.v=p.phaser;flMix.v=p.flanger;deMix.v=p.delay;rvMix.v=p.reverb;out.v=db(p.output);delayTime.v=p.delayMs;update();}
 void update() noexcept {constexpr float f[5]={110,350,900,2600,6000};for(auto& ch:c)for(int i=0;i<5;++i)ch.eq[i].peak(sr,f[i],.85f,p.eq[i]);delayFB=p.feedback;outputTarget=db(p.output);}
 void tick(float& l,float& r) noexcept {
  phase+=p.phaseRate/sr;flPhase+=p.flangeRate/sr;if(phase>=1)phase-=1;if(flPhase>=1)flPhase-=1;
  float pm=phMix.tick(p.phaser,sm),fm=flMix.tick(p.flanger,sm),dm=deMix.tick(p.delay,sm),rm=rvMix.tick(p.reverb,sm),o=out.tick(outputTarget,sm),dt=delayTime.tick(p.delayMs,sm);
  float in[2]={l,r};for(int k=0;k<2;++k){auto& ch=c[k];float x=in[k];float lfo=.5f+.5f*std::sin(2*pi*(phase+.22f*k));float f=300.f+2200.f*lfo;float q=std::tan(pi*f/sr);float a=(1-q)/(1+q);float y=x;for(auto& ap:ch.phase)y=ap.tick(y,a);x=x*(1-pm)+.5f*pm*(x+y);
   float fd=sr*(.0012f+.0022f*(.5f+.5f*std::sin(2*pi*(flPhase+.35f*k))));float z=ch.flange.read(fd);ch.flange.push(x+.24f*z*fm);x=x*(1-fm)+.5f*fm*(x+z);
   float echo=ch.delay.read(sr*.001f*(dt+(k?13.f:0.f)));ch.delay.push(x+delayFB*echo);x+=dm*echo;
   float wet=0;constexpr float ms[4]={29.7f,37.1f,41.1f,43.7f};for(int j=0;j<4;++j){float d=sr*.001f*(ms[j]+k*1.7f);float v=ch.comb[j].read(d);ch.comb[j].push(x+.77f*ch.damp[j].tick(v,combC));wet+=v*.25f;}
   for(int j=0;j<2;++j){float v=ch.diffuse[j].read(sr*.001f*(j?6.1f:4.7f));float u=wet+.5f*v;ch.diffuse[j].push(u);wet=v-.5f*u;}
   x+=rm*wet;for(auto& e:ch.eq)x=e.tick(x);in[k]=clamp(x*o,-1.f,1.f);
  }l=in[0];r=in[1];
 }
};
} // namespace bl82
