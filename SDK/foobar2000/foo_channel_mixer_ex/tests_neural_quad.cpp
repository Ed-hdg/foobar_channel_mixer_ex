#include "neural_quad.hpp"
#include "height.hpp"
#include "quad_detect.hpp"
#include "reference_standard.hpp"
#include <cassert>
#include <iostream>
#include <chrono>
using namespace cmx;
static bool near(double a,double b,double e=1e-7){return std::abs(a-b)<e;}
int main(){
 unsigned cases=0;
 for(unsigned rate:{8000u,44100u,48000u,96000u,192000u}){
  for(bool subtract:{false,true}){
   Settings s;s.headroomDb=0;s.quadVocalSubtract=subtract;s.sub=false;
   QuadVocalMix m(rate);m.configure(s);QuadSample x{.5f,.25f,-.125f,.375f};double v=.125;auto y=m.tick(x,v);
   assert(near(y[0],x[0]-(subtract?v:0)));assert(near(y[1],x[1]-(subtract?v:0)));assert(near(y[2],v));assert(y[3]==0&&near(y[4],x[2])&&near(y[5],x[3]));
   auto h=quadHeightBed(y);assert(near(h[4],-.25)&&near(h[5],.25));assert(near(y[0]-y[1],.25));
   auto f=m.tick(x,0);assert(near(f[0],x[0])&&near(f[1],x[1])&&near(f[4],x[2])&&near(f[5],x[3]));++cases;
  }
  for(unsigned mask:{quadBackMask,quadSideMask,0x37u,0x607u,0x3fu,0x60fu}){
   assert(channelIndex(mask,mask&0x600?512:16)==(mask==quadBackMask||mask==quadSideMask?2u:mask==0x37||mask==0x607?3u:4u));
   assert(channelIndex(mask,mask&0x600?1024:32)==channelIndex(mask,mask&0x600?512:16)+1);++cases;
  }
  // Irregular enqueue, output, tail and seek invalidation.
  QuadSourceQueue q;for(size_t i=0;i<12345;i++)q.push({float(i),float(-double(i)),float(i+1),float(i+2)});
  size_t pos=0;for(size_t n:{1u,4096u,7u,8000u,241u}){auto out=q.take(n);for(auto x:out){assert(x[0]==float(pos)&&x[2]==float(pos+1)&&x[3]==float(pos+2));++pos;}}assert(q.size()==0&&pos==12345);
  q.push({1,2,3,4});q.clear();q.push({5,6,7,8});assert(q.take(1)[0][0]==5);bool err=false;try{q.take(1);}catch(const std::logic_error&){err=true;}assert(err);++cases;
  std::vector<float> stems(5*2*13,0);for(size_t i=0;i<13;i++){stems[(3*13+i)*2]=.25f;stems[(3*13+i)*2+1]=.5f;}assert(near(quadVocalMid(stems.data(),13,12),.375));++cases;
  // Spectral extraction only from the selected pair. Coherent mono attenuated, opposite-polarity retained.
  size_t n=rate/2+23;std::vector<QuadSample> raw(n);for(size_t i=0;i<n;i++){float a=float(.2*sin(2*pi*1000*i/rate));raw[i]={a,a,a,-a};}
  QuadVocalMix mix(rate);auto z=mix.extractHeights(raw);assert(z.size()==n);double front=0,rear=0;for(auto x:z){for(double v:x)assert(std::isfinite(v));front+=x[0]*x[0]+x[1]*x[1];rear+=x[2]*x[2]+x[3]*x[3];}assert(front<1e-10&&rear>0);++cases;
  Settings s;s.headroomDb=0;s.sub=true;s.bassSources=24;QuadVocalMix bass(rate);bass.configure(s);Frame y{};for(unsigned i=0;i<rate;i++)y=bass.tick({0,0,.5f,.5f},0);assert(near(y[3],.5,1e-5));assert(y[4]==.5&&y[5]==.5);++cases;
 }
 Settings s; s.neuralQuad=true;s.quadVocalSubtract=true;s.quadFFTHeights=true;auto json=exportPreset(s);Settings out;assert(importPreset(json,out)&&out.neuralQuad&&out.quadVocalSubtract&&out.quadFFTHeights);assert(!referenceStandard().neuralQuad);assert(referenceStandard(s).neuralQuad&&referenceStandard(s).quadFFTHeights);assert(importPreset(referenceStandardJSON(),out)&&!out.neuralQuad);++cases;
 std::cout<<cases<<" Quad routing, queue, seek clear, masks, vocal indexing, FFT pair isolation, LFE, JSON migration cases PASS\n";
}
