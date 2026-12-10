#pragma once
#include "mixer.hpp"
namespace cmx {
// Post-sum neural channel FX. No sample buffering. The three-band EQ uses
// complementary first-order crossover bands (250 Hz / 2500 Hz), not peaking filters.
class ChannelFX {
 struct Params {double width=1,hp=0,lp=1,low=1,mid=1,high=1,decor=0,hpMix=0;};
 struct State {double hp=0,lp=0,lo=0,hi=0,apIn=0,apOut=0;};
 double fs,alpha,loCoef,hiCoef; bool initialized=false;
 std::array<Params,5> current{},target{}; std::array<State,10> state{};
 double coef(double hz)const{return 1-std::exp(-2*pi*(std::min)(hz,fs*.45)/fs);}
 static double db(double d){return std::pow(10.,d/20.);}
 double filter(double x,State& st,const Params& p,bool right){
  st.hp+=p.hp*(x-st.hp); x-=st.hp*p.hpMix;
  if(p.lp==1)st.lp=x;else st.lp+=p.lp*(x-st.lp);x=st.lp;
  st.lo+=loCoef*(x-st.lo);st.hi+=hiCoef*(x-st.hi);
  if(p.low!=1||p.mid!=1||p.high!=1)x=st.lo*p.low+(st.hi-st.lo)*p.mid+(x-st.hi)*p.high;
  if(right){double ap=-.6*x+st.apIn+.6*st.apOut;st.apIn=x;st.apOut=ap;x+=p.decor*(ap-x);}
  return x;
 }
public:
 explicit ChannelFX(double rate):fs(rate),alpha(1-std::exp(-1/(.05*rate))),loCoef(coef(250)),hiCoef(coef(2500)){}
 void configure(const Settings& s){for(unsigned k=0;k<5;k++){auto c=s.channelFXGroupsConfig[k];target[k]={c[0]/100,coef(c[1]),c[2]==0?1.:coef(c[2]),db(c[3]),db(c[4]),db(c[5]),c[6]/100,c[1]>0?1.:0.};}if(!initialized){current=target;initialized=true;}}
 void reset(){initialized=false;state={};}
 void tick(std::array<double,10>& y){constexpr unsigned left[]={0,4,6,8,2},right[]={1,5,7,9,2};for(unsigned k=0;k<5;k++){auto& p=current[k];const auto& t=target[k];auto smooth=[&](double& v,double x){v+=alpha*(x-v);if(std::abs(v-x)<1e-12)v=x;};smooth(p.width,t.width);smooth(p.hp,t.hp);smooth(p.lp,t.lp);smooth(p.low,t.low);smooth(p.mid,t.mid);smooth(p.high,t.high);smooth(p.decor,t.decor);smooth(p.hpMix,t.hpMix);
  unsigned l=left[k],r=right[k];if(k!=4){double m=(y[l]+y[r])*.5,d=(y[l]-y[r])*.5*p.width;if(p.width!=1){y[l]=m+d;y[r]=m-d;}}y[l]=filter(y[l],state[l],p,false);if(k!=4)y[r]=filter(y[r],state[r],p,true);
 }}
};
}
