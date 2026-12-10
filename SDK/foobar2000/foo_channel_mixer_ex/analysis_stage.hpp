#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <chrono>
#include <mutex>
#include "meter_history.hpp"


namespace cmx {
struct AnalysisSnapshot { unsigned mask=0,rate=0,count=0,inputMask=0,generated=0,processed=0; std::array<double,32> peak{},rms{},hold{}; double correlation=0, reduction=0,load=0,latency=0; uint64_t clips=0; std::chrono::steady_clock::time_point stamp{}; };
// One producer snapshot; UI never touches DSP instance. Multiple instances: latest publisher wins.
inline std::mutex analysisMutex;
inline AnalysisSnapshot latestAnalysis;
// Fixed-capacity queue: no heap allocation in the audio thread.
inline MeterHistory<AnalysisSnapshot> analysisFrames;
inline uint64_t meterEpoch=0;
// UI-side ballistics: fast attack, visible decay, independent RMS envelope.
struct MeterBallistics {
 double peak=0,rms=0,hold=0,holdTime=0;
 void update(double p,double r,double dt){
  dt=std::clamp(dt,0.,.25);
  peak=(std::max)(p,peak*std::pow(10.,-24.*dt/20.));
  rms+=(r-rms)*(1-std::exp(-dt/(r>rms?.045:.30)));
  if(p>=hold&&p>0){hold=p;holdTime=.65;}else if(holdTime>0)holdTime=(std::max)(0.,holdTime-dt);else hold=(std::max)(peak,hold*std::pow(10.,-18.*dt/20.));
 }
};
class AnalysisStage {

 AnalysisSnapshot a; std::array<double,32> energy{},p{}; double ll=0,rr=0,lr=0,gain=1; unsigned samples=0;
public:
 void reset(){{std::lock_guard<std::mutex> lock(analysisMutex);analysisFrames.clear();latestAnalysis={};++meterEpoch;}a={};energy={};p={};ll=rr=lr=0;gain=1;samples=0;}
 template<class T> void process(T* data,size_t n,unsigned count,unsigned mask,unsigned fs,bool limit,double ceiling,double release,double latency,double meterNow=0){
 if(!count||count>32||!fs)return;
 if(a.mask!=mask||a.rate!=fs){auto input=a.inputMask,generated=a.generated,processed=a.processed;reset();provenance(input,generated,processed);a.mask=mask;a.rate=fs;a.count=count;}
 const double cap=std::pow(10.,ceiling/20.),rel=std::exp(-1./(fs*release*.001));
 for(size_t i=0;i<n;++i){auto* f=data+i*count;double maxp=0;for(unsigned j=0;j<count;j++){double x=std::abs(double(f[j]));maxp=(std::max)(maxp,x);if(x>1)++a.clips;}
 if(limit){double target=maxp>cap?cap/maxp:1.;gain=(std::min)(target,1.-(1.-gain)*rel);for(unsigned j=0;j<count;j++)f[j]=T(double(f[j])*gain);}else gain=1;

 for(unsigned j=0;j<count;j++){double x=f[j];p[j]=(std::max)(p[j],std::abs(x));energy[j]+=x*x;}
 if(count>=2&&(mask&3)==3){double l=f[0],r=f[1];ll+=l*l;rr+=r*r;lr+=l*r;}
 if(++samples>=(std::max)(1u,fs/60)){for(unsigned j=0;j<count;j++){a.peak[j]=p[j];a.rms[j]=std::sqrt(energy[j]/samples);a.hold[j]=(std::max)(p[j],a.hold[j]*.98);}a.correlation=ll*rr>1e-24?lr/std::sqrt(ll*rr):0;a.reduction=-20*std::log10((std::max)(gain,1e-12));a.latency=latency; const double frameTime=meterNow+(double(i+1)-samples)/fs; samples=0;p={};energy={};ll=rr=lr=0;a.stamp=std::chrono::steady_clock::now();{std::lock_guard<std::mutex> lock(analysisMutex);analysisFrames.pushAt(a,frameTime);}}
 }
 }
 void provenance(unsigned input,unsigned generated,unsigned processed){a.inputMask=input;a.generated=generated;a.processed=processed;}
 void publish(double load){a.load=load;a.stamp=std::chrono::steady_clock::now();std::unique_lock<std::mutex> lock(analysisMutex,std::try_to_lock);if(lock.owns_lock())latestAnalysis=a;}
};
}
