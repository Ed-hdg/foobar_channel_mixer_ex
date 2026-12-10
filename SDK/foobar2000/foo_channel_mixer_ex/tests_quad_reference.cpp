#include "reference_standard.hpp"
#include "neural_quad.hpp"
#include <cassert>
#include <iostream>
using namespace cmx;
int main(){
 unsigned cases=0;
 for(unsigned rate:{8000u,44100u,48000u,96000u,192000u}){
  for(unsigned n=0;n<=100;n++){
   Settings s;s.headroomDb=0;s.quadVocalSubtract=n/100.;QuadVocalMix m(rate);m.configure(s);
   auto y=m.tick({.5f,.25f,-.125f,.375f},.125);
   assert(std::abs(y[0]-(.5-n/100.*.125))<1e-12);assert(std::abs(y[1]-(.25-n/100.*.125))<1e-12);assert(y[2]==.125&&y[4]==-.125&&y[5]==.375);++cases;
  }
  Settings s;s.headroomDb=0;QuadVocalMix m(rate);m.configure(s);auto y=m.tick({.5,.25,-.125,.375},.125);assert(y[0]==.5);s.quadVocalSubtract=.4;m.configure(s);y=m.tick({.5,.25,-.125,.375},.125);assert(y[0]<.5&&y[0]>.45);for(unsigned i=0;i<rate;i++)y=m.tick({.5,.25,-.125,.375},.125);assert(std::abs(y[0]-.45)<1e-9);++cases;
 }
 for(bool force:{false,true})for(bool autoDetect:{false,true})for(bool sub:{false,true}){
  Settings old;old.quadForce=force;old.quadAuto=autoDetect;old.sub=sub;old.nativeLfe=true;old.bassSources=24;
  auto s=quadReferenceStandard(old);assert(s.neural&&s.neuralQuad&&s.quad&&s.quadFFTHeights&&s.heights&&!s.stereoBypass&&!s.redirect&&s.quadVocalSubtract==0&&presetValues(s).at("neuralProfile")==0);assert(s.quadForce==force&&s.quadAuto==autoDetect&&s.sub==sub&&s.nativeLfe&&s.bassSources==24);assert((s.groupGain==std::array<double,6>{1,.5,1,.45,.45,1}));assert(s.headroomDb==-6);Settings r;assert(importPreset(exportPreset(s),r));assert(presetValues(r)==presetValues(s));++cases;
 }
 for(unsigned n=0;n<=100;n++){Settings s;s.quadVocalSubtract=n/100.;s.neuralQuad=true;Settings r;assert(importPreset(exportPreset(s),r));assert(std::abs(r.quadVocalSubtract-s.quadVocalSubtract)<1e-12);++cases;}
 // Schema 9 accepted only binary subtraction. Legacy false FFT must remain false.
 for(bool b:{false,true}){Settings s;s.neuralQuad=true;s.quadFFTHeights=false;s.quadVocalSubtract=b;auto j=exportPreset(s);auto pos=j.find("\"schema\": 10");assert(pos!=std::string::npos);j.replace(pos,12,"\"schema\": 9");Settings r;assert(importPreset(j,r));assert(r.neuralQuad&&!r.quadFFTHeights&&r.quadVocalSubtract==double(b));++cases;}
 Settings r;assert(importPreset(referenceStandardJSON(),r));assert(!r.neuralQuad);assert(!Settings{}.neuralQuad&&Settings{}.quadFFTHeights);++cases;
 for(double bad:{-.01,1.01}){Settings s;s.quadVocalSubtract=bad;assert(!importPreset(exportPreset(s),r));++cases;}
 std::cout<<cases<<" Quad reference, subtraction, smoothing, JSON compatibility PASS\n";
}
