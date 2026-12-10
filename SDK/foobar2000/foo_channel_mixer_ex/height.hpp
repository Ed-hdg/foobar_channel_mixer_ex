#pragma once
#include "mixer.hpp"
#include <optional>
namespace cmx {
constexpr unsigned heightMask=0x2d000;
constexpr int slot(unsigned bit,unsigned mask){switch(bit){case 1:return 0;case 2:return 1;case 4:return 2;case 8:return 3;case 16:return (mask&0x600)?10:4;case 32:return (mask&0x600)?11:5;case 512:return 4;case 1024:return 5;case 4096:return 6;case 16384:return 7;case 32768:return 8;case 131072:return 9;default:return -1;}}
inline double groupOutputGain(const Settings& s,int i){
 constexpr int group[]={0,0,1,5,2,2,3,3,4,4,2,2};
 return i>=0&&i<12?s.groupGain[group[i]]:1.;
}
inline double trim(const Settings&s,int i){const double d[]={s.trimFL,s.trimFR,s.trimC,s.trimLFE,s.trimSL,s.trimSR,s.trimTFL,s.trimTFR,s.trimTRL,s.trimTRR,s.trimBL,s.trimBR};return i<0?1:std::pow(10.,d[i]/20);}
inline double monitor(const Settings&s,int i,unsigned present){return i<0?1:((s.muteMask&(1u<<i))||((s.soloMask&present)&&!(s.soloMask&(1u<<i))))?0:1;}
inline unsigned slots(unsigned mask){unsigned p=0;for(unsigned b=1;b&&b<=mask;b<<=1){if(mask&b){int i=slot(b,mask);if(i>=0)p|=1u<<i;}}return p;}
// Height processing has independent state; original v0.2.1 path is retained.
struct HeightResult { std::array<double,4> top{},removed{}; };
class HeightEngine {
 double fs; Settings s; std::array<Allpass,4> ap{}; std::array<double,4> low{},upper{};
 std::array<SurroundBank,2> banks; std::array<double,2> ll{},rr{},lr{},fast{},slow{};
 double alpha=0,beta=0,cor=0,fa=0,sa=0;
public:
 explicit HeightEngine(double rate,Settings cfg={}):fs(rate),banks{SurroundBank(rate),SurroundBank(rate)}{const double f[]={350,730,1200,2300};for(int i=0;i<4;i++)ap[i].design(fs,f[i]);cor=1-std::exp(-1/(.05*fs));fa=1-std::exp(-1/(.003*fs));sa=1-std::exp(-1/(.08*fs));configure(cfg);}
 void configure(Settings cfg){s=cfg;alpha=1-std::exp(-2*pi*(s.heightAdvanced?s.hHP:180)/fs);beta=1-std::exp(-2*pi*(std::min)(s.hLP,fs*.45)/fs);}
 HeightResult tick(const Frame& y){HeightResult out;double d=(y[0]-y[1])*.5;double x[]={d,-d,y[4],y[5]};
 if(!s.heightAdvanced){for(int i=0;i<4;i++){low[i]+=alpha*(x[i]-low[i]);out.top[i]=ap[i].tick(x[i]-low[i])*(i<2?s.heightFront:s.heightRear);}return out;}
 for(int j=0;j<2;j++){double l=y[j?4:0],r=y[j?5:1];ll[j]+=cor*(l*l-ll[j]);rr[j]+=cor*(r*r-rr[j]);lr[j]+=cor*(l*r-lr[j]);double sim=std::clamp(2*lr[j]/(ll[j]+rr[j]+1e-20),0.,1.);double env=(std::abs(l)+std::abs(r))*.5;fast[j]+=fa*(env-fast[j]);slow[j]+=sa*(env-slow[j]);double protect=1-s.hTransient*std::clamp((fast[j]-slow[j])/(fast[j]+1e-12),0.,1.);
 double a=x[2*j],b=x[2*j+1];a+=(l-a)*s.hSeparation;b+=(r-b)*s.hSeparation;double m=(a+b)*.5*(1-s.hAmbience*(s.heightAdaptive?sim:1.)),side=(a-b)*.5*s.hWidth;a=m+side;b=m-side;
 Settings weights; if(s.heightMultiband){weights.steer0=s.hBand0;weights.steer1=s.hBand1;weights.steer2=s.hBand2;weights.steer3=s.hBand3;weights.steer4=s.hBand4;weights.steer5=s.hBand5;}auto z=banks[j].tick(a,b,weights);
 double send=(j?s.heightRear:s.heightFront)*s.hExtract*(1-(j?(std::max)(0.,-s.hBalance):(std::max)(0.,s.hBalance)))*protect;
 for(int k=0;k<2;k++){int i=2*j+k;low[i]+=alpha*(z[k]-low[i]);double hp=z[k]-low[i];upper[i]+=beta*(hp-upper[i]);double filtered=s.hLP>=20000?hp:upper[i];double raw=filtered*send;double decor=ap[i].tick(filtered);out.top[i]=(filtered+(decor-filtered)*s.hDecorrelation)*send;out.removed[i]=raw*s.hRemoval;}}
 return out;}
};
class OutputStage {
 std::array<double,12> gain{},target{},step{};unsigned remaining=0,length; HeightEngine current;std::optional<HeightEngine> next;std::optional<Settings> queued;unsigned pos=0;
 void start(const Settings&s){next=current;next->configure(s);pos=0;}
public:
 explicit OutputStage(double fs):length((std::max)(2u,unsigned(fs*.05))),current(fs){gain.fill(1);target.fill(1);}
 void configure(const Settings&s,unsigned mask,bool native,bool initial=false){unsigned p=slots(mask);for(int i=0;i<12;i++){double g=trim(s,i)*monitor(s,i,p);if(!native&&i<6)g=monitor(s,i,p);g*=groupOutputGain(s,i);target[i]=g;step[i]=(g-gain[i])/length;}remaining=length;if(initial){gain=target;current.configure(s);next.reset();queued.reset();remaining=0;}else if(next)queued=s;else start(s);}
 void advance(){if(remaining){for(int i=0;i<12;i++)gain[i]+=step[i];if(!--remaining)gain=target;}}
 double apply(double x,int i)const{return i<0?x:x*gain[i];}
 HeightResult process(const Frame& y){auto a=current.tick(y);if(next){auto b=next->tick(y);double w=double(pos)/double(length-1);for(int i=0;i<4;i++){a.top[i]+=(b.top[i]-a.top[i])*w;a.removed[i]+=(b.removed[i]-a.removed[i])*w;}if(++pos==length){current=*next;next.reset();if(queued){auto s=*queued;queued.reset();start(s);}}}for(int i=0;i<4;i++)a.top[i]=apply(a.top[i],6+i);return a;}
 std::array<double,4> heights(const Frame& y){return process(y).top;}
};
}
