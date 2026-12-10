#pragma once
#include "mixer.hpp"
#include "vocal_fx.hpp"
#include "channel_fx.hpp"
#include "meter_history.hpp"
#include <vector>
#include <mutex>
#include <chrono>
namespace cmx {
// Stem order in protocol v1: drums, bass, other, vocals, [guitar,piano], residual.
// Fixed conservative routing for the first listening test; no stereo fold-down guarantee.
// Fixed 60 Hz audio-time snapshots, before master trims/limiter.
struct InstrumentMeterSnapshot { InstrumentSends peak{},rms{},directPeak{},directRms{},fxPeak{},fxRms{}; unsigned available=0; };
inline std::mutex instrumentMeterMutex;
inline InstrumentMeterSnapshot instrumentMeterLatest;
inline MeterHistory<InstrumentMeterSnapshot> instrumentMeterQueue;
inline uint64_t instrumentMeterEpoch=0;
inline void clearInstrumentMeters(){std::lock_guard<std::mutex> l(instrumentMeterMutex);instrumentMeterQueue.clear();instrumentMeterLatest={};++instrumentMeterEpoch;}
class NeuralMix {
 ChannelFX channel; bool channelActive=false;
 VocalFX vocal; std::array<std::vector<std::array<double,2>>,7> extracted;
 std::array<InstrumentFXConfig,7> fx{}; std::array<double,7> fxMix{},fast{},slow{};
 std::array<std::array<double,2>,7> hpState{},lpState{};
 std::array<double,7> hpCoef{},lpCoef{};
 double fs,cutoff=0;int slope=0;
 std::array<Filter,7> bass{},fxBass{}; std::array<std::array<double,4>,7> fxLow{}; std::array<std::array<double,4>,7> low{};
 InstrumentSends sends{},fxSendSmooth{}; std::array<double,7> subtractSmooth{},directAudible{},fxAudible{},fxGainSmooth{},fxGainLastDb{},fxGainTarget{}; std::array<double,7> audible{}; InstrumentMeterSnapshot meters{}; InstrumentSends energy{},directEnergy{},fxEnergy{}; unsigned meterSamples=0; double meterNow=0; size_t meterOffset=0;
 std::array<double,10> gain{}; std::array<double,3> widths{{1,1,1}}; bool initial=true;
public:
 explicit NeuralMix(unsigned rate):channel(rate),vocal(rate),fs(rate){}
 void prepare(const float* p,size_t n,unsigned stems,const Settings& s,bool fallback){
  bool active=s.neural&&s.channelFX&&!fallback;if(active!=channelActive){channel.reset();channelActive=active;if(active)widths.fill(1.);}if(active)channel.configure(s);
  unsigned available=fallback?0:stems==7?127u:79u;
  for(unsigned k=0;k<7;k++){
   auto next=getInstrumentFX(s,k);
   if(!next.enabled||!(available&(1u<<k))){extracted[k].clear();fxMix[k]=0;fast[k]=slow[k]=0;hpState[k]={};lpState[k]={};fx[k]=next;continue;}
   if(fx[k].extra[1]!=next.extra[1])hpState[k]={};if(fx[k].extra[2]!=next.extra[2])lpState[k]={};
   fx[k]=next;hpCoef[k]=1-std::exp(-2*pi*(std::min)(next.extra[1],fs*.45)/fs);lpCoef[k]=1-std::exp(-2*pi*(std::min)(next.extra[2],fs*.45)/fs);
   unsigned src=k==6?stems-1:k;extracted[k]=vocal.extractStem(p+size_t(src)*n*2,n,fx[k]);
  }
 }
 void beginMeters(unsigned stems,bool fallback,double now=0){meterNow=now;meterOffset=0;unsigned available=fallback?0:stems==7?127u:79u;if(meters.available!=available){meters={};energy={};directEnergy={};fxEnergy={};meterSamples=0;meters.available=available;}}
 void publishMeters(){} // Partial frames carry over between DSP chunks.
 void finishMeterSample(){++meterOffset;if(++meterSamples<(std::max)(1u,unsigned(fs/60)))return;
  for(unsigned k=0;k<7;k++)for(unsigned j=0;j<10;j++){meters.rms[k][j]=std::sqrt(energy[k][j]/meterSamples);meters.directRms[k][j]=std::sqrt(directEnergy[k][j]/meterSamples);meters.fxRms[k][j]=std::sqrt(fxEnergy[k][j]/meterSamples);}
  {std::lock_guard<std::mutex> l(instrumentMeterMutex);instrumentMeterLatest=meters;instrumentMeterQueue.pushAt(meters,meterNow+(double(meterOffset)-meterSamples)/fs);}
  unsigned available=meters.available;meters={};meters.available=available;energy={};directEnergy={};fxEnergy={};meterSamples=0;
 }
 std::array<double,10> tick(const float* p,size_t n,size_t i,unsigned stems,const Settings& s,bool fallback){
  std::array<double,10> y{};
  double a=1-std::exp(-1/(.05*fs));
  double h=std::pow(10.,s.headroomDb/20.);double g[]={s.front*h,s.front*h,s.center*h,s.sub?std::pow(10.,s.subGainDb/20.)*h:0.,s.rear*h,s.rear*h,s.heightFront*h,s.heightFront*h,s.heightRear*h,s.heightRear*h};
  for(int j=0;j<10;j++){if(initial)gain[j]=g[j];else gain[j]+=a*(g[j]-gain[j]);}
  const double targetWidths[]={s.applyPairWidths&&!channelActive?s.width:1.,s.applyPairWidths&&!channelActive?s.rearWidth:1.,s.applyPairWidths&&!channelActive?s.hWidth:1.};for(int j=0;j<3;j++){if(initial)widths[j]=targetWidths[j];else widths[j]+=a*(targetWidths[j]-widths[j]);}
  if(fallback){y[0]=p[i*2]*gain[0];y[1]=p[i*2+1]*gain[1];}
  else {
   unsigned available=stems==7?127u:79u;unsigned busAvailable=activeBusMask(s,available);
   if(cutoff!=s.cutoff||slope!=s.slope){for(auto& f:bass)f.design(fs,s.cutoff,false,s.slope);for(auto& f:fxBass)f.design(fs,s.cutoff,false,s.slope);cutoff=s.cutoff;slope=s.slope;}
   double hp=1-std::exp(-2*pi*180/fs);
   for(unsigned k=0;k<7;k++)if(available&(1u<<k)){
    unsigned src=k==6?stems-1:k; double l=p[(size_t(src)*n+i)*2],r=p[(size_t(src)*n+i)*2+1],m=(l+r)*.5;
    double target=instrumentAllowed(s,available,k)?1.:0.;
    if(initial||fxGainLastDb[k]!=s.fxGainDb[k]){fxGainLastDb[k]=s.fxGainDb[k];fxGainTarget[k]=std::pow(10.,s.fxGainDb[k]/20.);}if(initial)fxGainSmooth[k]=fxGainTarget[k];else fxGainSmooth[k]+=a*(fxGainTarget[k]-fxGainSmooth[k]);
    if(initial)audible[k]=target;else audible[k]+=a*(target-audible[k]);
    std::array<double,10> z{},e{};
    auto busTarget=[&](unsigned bit){return busAllowed(s,busAvailable,bit)?1.:0.;};
    double da=busTarget(1u<<k),ea=busTarget(1u<<(k+7));if(initial){directAudible[k]=da;fxAudible[k]=ea;subtractSmooth[k]=s.fxSubtract[k];fxSendSmooth[k]=s.fxSends[k];}else{directAudible[k]+=a*(da-directAudible[k]);fxAudible[k]+=a*(ea-fxAudible[k]);subtractSmooth[k]+=a*(s.fxSubtract[k]-subtractSmooth[k]);for(unsigned j=0;j<10;j++)fxSendSmooth[k][j]+=a*(s.fxSends[k][j]-fxSendSmooth[k][j]);}
    for(int j=0;j<10;j++){if(initial)sends[k][j]=s.instrumentSends[k][j];else sends[k][j]+=a*(s.instrumentSends[k][j]-sends[k][j]);double w=j<2?widths[0]:j<6?widths[1]:widths[2];z[j]=sends[k][j]*(j==2||j==3?m:w==1?(j%2?r:l):m+(j%2?-1.:1.)*(l-r)*.5*w);}
    if(fx[k].enabled&&i<extracted[k].size()){
     const auto& c=fx[k];const auto& q=c.value;fxMix[k]+=a*(1-fxMix[k]);double mix=fxMix[k];
     auto direct=z;double u=extracted[k][i][0],v=extracted[k][i][1];
     if(c.extra[1]>0){hpState[k][0]+=hpCoef[k]*(u-hpState[k][0]);hpState[k][1]+=hpCoef[k]*(v-hpState[k][1]);u-=hpState[k][0];v-=hpState[k][1];}
     if(c.extra[2]>0){lpState[k][0]+=lpCoef[k]*(u-lpState[k][0]);lpState[k][1]+=lpCoef[k]*(v-lpState[k][1]);u=lpState[k][0];v=lpState[k][1];}
     double protect=1.;if(c.extra[4]>0){double e=(std::max)(std::abs(l),std::abs(r));fast[k]+=(1-std::exp(-1/(.005*fs)))*(e-fast[k]);slow[k]+=a*(e-slow[k]);protect-=c.extra[4]*std::clamp((fast[k]-slow[k])/(fast[k]+1e-12),0.,1.);}
     double mid=(u+v)*.5,d=(u-v)*.5*q[10];u=(mid+d)*q[3]*mix;v=(mid-d)*q[3]*mix;if(c.extra[4]>0){u*=protect;v*=protect;}
     if(s.dualBus[k]){
      // Complementary subtraction operates before routing, from the same filtered FX signal.
      double dl=l-subtractSmooth[k]*u,dr=r-subtractSmooth[k]*v,dm=(dl+dr)*.5,em=(u+v)*.5;
      for(unsigned j=0;j<10;j++){double w=j<2?widths[0]:j<6?widths[1]:widths[2];if(subtractSmooth[k]!=0)z[j]=sends[k][j]*(j==2||j==3?dm:w==1?(j%2?dr:dl):dm+(j%2?-1.:1.)*(dl-dr)*.5*w);e[j]=fxSendSmooth[k][j]*(j==2||j==3?em:j%2?v:u)*fxGainSmooth[k];}
     }else{
     double removal=q[5]*((s.heights||q[6]>0)?1.:0.);
     if(k==3){ // Preserve the established vocal algorithm exactly with neutral extras.
      z[0]+=sends[k][0]*(l*(q[2]-1)*mix-u*removal);z[1]+=sends[k][1]*(r*(q[2]-1)*mix-v*removal);z[2]+=sends[k][2]*m*(q[2]-1)*mix;
     }else{
      for(auto& x:z)x*=1+(q[2]-1)*mix;
      z[0]-=sends[k][0]*u*removal;z[1]-=sends[k][1]*v*removal;
     }
     z[2]+=m*c.extra[3]*mix;
     z[4]+=u*q[6]*fxGainSmooth[k];z[5]+=v*q[6]*fxGainSmooth[k];z[6]+=u*q[7]*fxGainSmooth[k];z[7]+=v*q[7]*fxGainSmooth[k];z[8]+=(u+q[9]*v)*q[8]*fxGainSmooth[k];z[9]+=(v+q[9]*u)*q[8]*fxGainSmooth[k];
     if(c.delta)for(unsigned j=0;j<10;j++)z[j]-=direct[j];
     }
    }
    z[3]=bass[k].tick(z[3]);for(int j=0;j<4;j++){low[k][j]+=hp*(z[6+j]-low[k][j]);if(!channelActive)z[6+j]-=low[k][j];}
    e[3]=fxBass[k].tick(e[3]);for(int j=0;j<4;j++){fxLow[k][j]+=hp*(e[6+j]-fxLow[k][j]);if(!channelActive)e[6+j]-=fxLow[k][j];}
    for(int j=0;j<10;j++){double d=z[j]*audible[k]*gain[j]*directAudible[k],f=s.dualBus[k]?e[j]*audible[k]*gain[j]*fxAudible[k]:0.,v=d+f;y[j]+=v;if(j<6||s.heights){meters.peak[k][j]=(std::max)(meters.peak[k][j],std::abs(v));energy[k][j]+=v*v;meters.directPeak[k][j]=(std::max)(meters.directPeak[k][j],std::abs(d));directEnergy[k][j]+=d*d;meters.fxPeak[k][j]=(std::max)(meters.fxPeak[k][j],std::abs(f));fxEnergy[k][j]+=f*f;}}
   }
  }
  if(channelActive)channel.tick(y);
  finishMeterSample();initial=false;return y;
 }
};
}
