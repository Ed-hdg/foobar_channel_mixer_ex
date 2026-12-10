#pragma once
#include "spectral.hpp"
#include "live_mixer.hpp"
#include "height.hpp"
namespace cmx {
// Both paths have identical sample timestamps. Channel-specific linear blends
// are applied before the shared output trims and monitor.
class Hybrid {
 Spectral fftEngine;
 LiveMixer matrix;
 OutputStage height;
 std::vector<std::array<double,10>> delay;
 size_t pos=0; unsigned remaining=0,length;
 std::array<double,4> weights{},target{},step{};
 Settings last;
 static Settings neutral(Settings s){s.trimFL=s.trimFR=s.trimC=s.trimLFE=s.trimSL=s.trimSR=s.trimTFL=s.trimTFR=s.trimTRL=s.trimTRR=0;s.soloMask=s.muteMask=0;s.groupGain.fill(1.);return s;}
 static std::array<double,4> mix(const Settings&s){return s.hybrid?std::array<double,4>{s.hyCenter,s.hyRear,s.hyFront,s.hyTopRear}:std::array<double,4>{1,1,1,1};}
public:
 Hybrid(double fs,Settings s):fftEngine(fs,s),matrix(fs,neutral(s)),height(fs),delay(fftEngine.latency()),length((std::max)(2u,unsigned(fs*.05))),weights(mix(s)),target(weights),last(s){height.configure(neutral(s),surroundMask(),false,true);}
 static unsigned surroundMask(){return 0x60f|heightMask;}
 size_t latency()const{return delay.size();}
 void configure(Settings s){fftEngine.configure(s);matrix.set(neutral(s));height.configure(neutral(s),surroundMask(),false);auto t=mix(s);if(t!=target){target=t;remaining=length;for(int j=0;j<4;j++)step[j]=(target[j]-weights[j])/length;}last=s;}
 std::array<double,10> tick(double l,double r){auto f=fftEngine.tick(l,r);auto y=matrix.tick(l,r);height.advance();std::array<double,10> m{};if(last.heights){auto z=height.process(y);for(int j=0;j<4;j++){m[6+j]=z.top[j];y[j<2?j:j+2]-=z.removed[j];}}for(int j=0;j<6;j++)m[j]=y[j];auto old=delay[pos];delay[pos]=m;if(++pos==delay.size())pos=0;if(remaining){for(int j=0;j<4;j++)weights[j]+=step[j];if(!--remaining)weights=target;}const int group[]={0,0,0,0,1,1,2,2,3,3};for(int j=0;j<10;j++)f[j]=old[j]+(f[j]-old[j])*weights[group[j]];return f;}
};
}
