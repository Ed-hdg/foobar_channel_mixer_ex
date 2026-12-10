#include "reference_standard.hpp"
#include "hybrid.hpp"
#include <cassert>
#include <iostream>
using namespace cmx;
int main(){
 unsigned cases=0;
 for(int layout:{2,6,10}){
  auto fresh=factoryLayout(layout);assert(fresh.hybrid&&fresh.spectral&&!fresh.neural);assert(fresh.stereoBypass==(layout==2));assert(fresh.heights==(layout==10));++cases;
  for(int mode=0;mode<4;mode++){
   Settings s;s.spectral=mode==1||mode==2;s.hybrid=mode==2;s.neural=mode==3;
   auto p=factoryLayout(layout,s);assert(p.neural==s.neural&&p.hybrid==s.hybrid&&p.spectral==s.spectral);
   Settings r;assert(importPreset(exportPreset(p),r));assert(presetValues(p)==presetValues(r));++cases;
  }
 }
 // The two conventional buttons never activate Neural, and keep input policy.
 for(int layout:{6,10})for(int mode=0;mode<4;++mode){
  Settings s;s.spectral=mode==1||mode==2;s.hybrid=mode==2;s.neural=mode==3;s.stereoBypass=true;
  s.neuralQuad=true;s.quadVocalSubtract=.37;s.quadFFTHeights=false;s.quad=false;s.quadAuto=true;s.quadForce=true;s.nativeLfe=true;s.heightNative=true;s.bassSources=24;
  auto p=conventionalFactoryLayout(layout,s);assert(!p.neural&&!p.stereoBypass&&p.heights==(layout==10));assert(p.hybrid==(mode>=2)&&p.spectral==(mode>=1));
  auto check=[&](const Settings& r){assert(r.neuralQuad==s.neuralQuad&&r.quadVocalSubtract==s.quadVocalSubtract&&r.quadFFTHeights==s.quadFFTHeights&&r.quad==s.quad&&r.quadAuto==s.quadAuto&&r.quadForce==s.quadForce&&r.nativeLfe==s.nativeLfe&&r.heightNative==s.heightNative&&r.bassSources==s.bassSources);};check(p);
  auto n=referenceStandard(p);assert(n.neural&&n.neuralSix&&n.heights&&!n.stereoBypass);check(n);
  Settings r;assert(importPreset(exportPreset(p),r));assert(presetValues(p)==presetValues(r));++cases;
 }
 auto stereo=referenceStandard();assert(stereo.neural&&!stereo.hybrid&&!stereo.spectral);
 auto quad=quadReferenceStandard();assert(quad.neural&&!quad.hybrid&&!quad.spectral&&quad.neuralQuad&&quad.quadFFTHeights&&quad.quadVocalSubtract==0);cases+=2;
 for(unsigned rate:{44100u,48000u,96000u,192000u}){
  auto s=factoryLayout(10);Hybrid h(rate,s);double e=0;for(unsigned i=0;i<20000;++i){auto y=h.tick(.1*sin(i*.03),.12*cos(i*.07));for(auto x:y){assert(std::isfinite(x));e+=x*x;}}assert(e>0);++cases;
 }
 std::cout<<cases<<" factory default / explicit engine / preset / Hybrid finite-output cases PASS\n";
}
