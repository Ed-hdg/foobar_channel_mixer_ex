#pragma once
#include "mixer.hpp"
#include "vocal_fx.hpp"
#include <deque>
#include <vector>
#include <stdexcept>
namespace cmx {
using QuadSample=std::array<float,4>; // FL, FR, original rear L/R
class QuadSourceQueue {
 std::deque<QuadSample> samples;
public:
 void push(QuadSample x){samples.push_back(x);}
 size_t size()const{return samples.size();}
 void clear(){samples.clear();}
 std::vector<QuadSample> take(size_t n){if(n>samples.size())throw std::logic_error("Quad source underrun");std::vector<QuadSample> v;v.reserve(n);while(n--){v.push_back(samples.front());samples.pop_front();}return v;}
};
// Protocol v1: drums, bass, other, vocals, residual. One inference on FL/FR.
inline double quadVocalMid(const float* p,size_t n,size_t i){return .5*(double(p[(3*n+i)*2])+double(p[(3*n+i)*2+1]));}
inline Frame quadHeightBed(Frame y){double d=.5*(y[4]-y[5]);y[4]=d;y[5]=-d;return y;}
class QuadVocalMix {
 VocalFX fft;
 double fs,alpha,head=1,headTarget=1,subtraction=0,subtractTarget=0,cutoff=0;int slope=0;bool initial=true,sub=false;unsigned bassSources=3;Filter low;
public:
 explicit QuadVocalMix(unsigned rate):fft(rate),fs(rate),alpha(1-std::exp(-1/(.05*fs))){}
 double headroom()const{return head;}
 // Existing centered block STFT, 2048-point, independently on each native pair.
 // No additional sample delay; edge blend falls back to M/S.
 std::vector<std::array<double,4>> extractHeights(const std::vector<QuadSample>& raw){
  std::vector<std::array<double,4>> out(raw.size());std::vector<float> pair(raw.size()*2);
  InstrumentFXConfig c;c.enabled=true;c.value[0]=1;c.value[1]=1;c.value[4]=1;
  for(unsigned p=0;p<2;p++){for(size_t i=0;i<raw.size();++i){pair[2*i]=raw[i][2*p];pair[2*i+1]=raw[i][2*p+1];}auto a=fft.extractStem(pair.data(),raw.size(),c);for(size_t i=0;i<raw.size();++i){out[i][2*p]=a[i][0];out[i][2*p+1]=a[i][1];}}
  return out;
 }
 void configure(const Settings& s){headTarget=std::pow(10.,s.headroomDb/20);subtractTarget=std::clamp(s.quadVocalSubtract,0.,1.);sub=s.sub;bassSources=s.bassSources;if(cutoff!=s.cutoff||slope!=s.slope){low.design(fs,s.cutoff,false,s.slope);cutoff=s.cutoff;slope=s.slope;}if(initial){head=headTarget;subtraction=subtractTarget;initial=false;}}
 Frame tick(const QuadSample& q,double voice){head+=alpha*(headTarget-head);subtraction+=alpha*(subtractTarget-subtraction);double sum=0;unsigned n=0;double sources[]={q[0],q[1],voice,q[2],q[3]};for(unsigned j=0;j<5;j++)if(bassSources&(1u<<j)){sum+=sources[j];++n;}double bass=low.tick(n?sum/n:0.);return {head*(q[0]-subtraction*voice),head*(q[1]-subtraction*voice),head*voice,sub?head*bass:0.,head*q[2],head*q[3]};}
};
}
