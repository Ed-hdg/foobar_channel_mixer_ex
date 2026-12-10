#pragma once
#include "mixer.hpp"
#include <complex>
#include <vector>
namespace cmx {
using Complex=std::complex<double>;
inline void fft(std::vector<Complex>& a,bool inv){size_t n=a.size();for(size_t i=1,j=0;i<n;i++){size_t b=n>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j)std::swap(a[i],a[j]);}for(size_t len=2;len<=n;len*=2){Complex root=std::polar(1.,(inv?2:-2)*pi/len);for(size_t i=0;i<n;i+=len){Complex w=1;for(size_t j=0;j<len/2;j++){auto u=a[i+j],v=a[i+j+len/2]*w;a[i+j]=u+v;a[i+j+len/2]=u-v;w*=root;}}}if(inv)for(auto& x:a)x/=double(n);}
// Causal STFT, periodic Hann, 75% overlap; fixed delay N samples.
class Spectral {
 size_t n,hop,t=0; double fs; Settings s,target; std::vector<double> l,r,w,pl,pr; std::vector<Complex> cross,L,R; std::array<std::vector<Complex>,9> bins; std::array<std::vector<double>,10> ola; std::array<Filter,6> low,high; double outputGain=1,subGain=1; double cutoff=-1;int slope=0; bool subPrev=false,redirectPrev=false;
 static double blend(double a,double b,double k){return a+(b-a)*k;}
 void gains(){outputGain=std::pow(10.,s.headroomDb/20);subGain=std::pow(10.,s.subGainDb/20);}
 void filters(){if(cutoff==s.cutoff&&slope==s.slope&&subPrev==s.sub&&redirectPrev==s.redirect)return;cutoff=s.cutoff;slope=s.slope;subPrev=s.sub;redirectPrev=s.redirect;for(int i=0;i<6;i++){low[i].design(fs,cutoff,false,slope);high[i].design(fs,cutoff,true,slope);}}
 void frame(){
  // Smooth mask/level controls in frame time; no resetting overlap history.
  double k=1-std::exp(-double(hop)/(fs*.05));
#define SM(x) s.x=blend(s.x,target.x,k)
  SM(width);SM(front);SM(center);SM(centerRemoval);SM(rear);SM(headroomDb);SM(frontInRear);SM(rearInFront);SM(rearWidth);SM(heightFront);SM(heightRear);SM(hRemoval);s.hWidth=blend(s.hWidth,target.applyPairWidths?target.hWidth:1.,k);SM(hHP);SM(hLP);SM(spCenter);SM(spRear);SM(spTopFront);SM(spTopRear);SM(spDirect);SM(spSmooth);SM(residualFront);SM(residualRear);SM(residualGuard);SM(subGainDb);SM(band0);SM(band1);SM(band2);SM(band3);SM(band4);SM(band5);SM(remove0);SM(remove1);SM(remove2);SM(remove3);SM(remove4);SM(remove5);SM(steer0);SM(steer1);SM(steer2);SM(steer3);SM(steer4);SM(steer5);SM(hBand0);SM(hBand1);SM(hBand2);SM(hBand3);SM(hBand4);SM(hBand5);
#undef SM
  s.multiband=target.multiband;s.heightMultiband=target.heightMultiband;s.invertRear=target.invertRear;s.heights=target.heights;s.sub=target.sub;s.redirect=target.redirect;s.cutoff=target.cutoff;s.slope=target.slope;s.delta=target.delta;filters();gains();
  for(size_t i=0;i<n;i++){size_t j=(t+i)%n;L[i]=l[j]*w[i];R[i]=r[j]*w[i];}fft(L,false);fft(R,false);
  double alpha=1-std::exp(-double(hop)/(fs*(.015+.25*s.spSmooth)));
  for(size_t i=0;i<=n/2;i++){
   auto m=(L[i]+R[i])*.5,d=(L[i]-R[i])*.5*s.width;auto a=m+d,b=m-d;
   double pa=std::norm(a),pb=std::norm(b);pl[i]=blend(pl[i],pa,alpha);pr[i]=blend(pr[i],pb,alpha);cross[i]+=(a*std::conj(b)-cross[i])*alpha;
   double den=pl[i]+pr[i]+1e-24,sim=std::clamp(2*cross[i].real()/den,0.,1.);double coh=std::clamp(std::abs(cross[i])/std::sqrt(pl[i]*pr[i]+1e-48),0.,1.);double pan=std::clamp((pl[i]-pr[i])/den,-1.,1.);
   double centerMask=std::pow(sim,1.+3*s.spCenter), lateral=1-centerMask;
   double f=double(i)*fs/n;int band=f<60?0:f<250?1:f<500?2:f<2000?3:f<5000?4:5;
   const double cw[]={s.band0,s.band1,s.band2,s.band3,s.band4,s.band5}, cr[]={s.remove0,s.remove1,s.remove2,s.remove3,s.remove4,s.remove5}, rw[]={s.steer0,s.steer1,s.steer2,s.steer3,s.steer4,s.steer5}, hw[]={s.hBand0,s.hBand1,s.hBand2,s.hBand3,s.hBand4,s.hBand5};
   auto c=m*centerMask;auto u=a-c,v=b-c; c*=s.multiband?cw[band]:1.;double removal=s.centerRemoval*(s.multiband?cr[band]:1.);
   // Direct panned material is kept preferentially in surrounds / front heights;
   // low coherence or diffuse material is favored in rear heights.
   double direct=coh*std::abs(pan), diffuse=1-coh;
   auto sl=(u*(.35+.65*(1-s.spRear)*lateral)+d*s.spRear+s.frontInRear*a)*s.rear;
   auto sr=(v*(.35+.65*(1-s.spRear)*lateral)-d*s.spRear+s.frontInRear*b)*s.rear;
   auto rm=(sl+sr)*.5,rd=(sl-sr)*.5*s.rearWidth;sl=(rm+rd)*rw[band]*(s.invertRear?-1.:1.);sr=(rm-rd)*rw[band]*(s.invertRear?-1.:1.);
   double hp=f/std::sqrt(f*f+s.hHP*s.hHP);double lp=s.hLP>=19999?1:s.hLP/std::sqrt(f*f+s.hLP*s.hLP);double pass=hp*lp*(s.heightMultiband?hw[band]:1.);
   double mf=s.spDirect*direct+(1-s.spDirect)*lateral;
   double mr=s.spDirect*diffuse+(1-s.spDirect)*lateral;
   // Recovery uses the missing part of a broad lateral reference, not a new stem.
   // Guard reduces recovery near the coherent center; zero recovery is exact legacy.
   double guard=1-s.residualGuard*centerMask;
   mf+=s.residualFront*guard*(std::max)(0.,lateral-mf);
   mr+=s.residualRear*guard*(std::max)(0.,lateral-mr);
   double tf=s.heightFront*s.spTopFront*pass*mf;
   double tr=s.heightRear*s.spTopRear*pass*mr;
   Complex tl=s.heights?u*tf:Complex{},tt=s.heights?v*tf:Complex{},bl=s.heights?u*tr:Complex{},br=s.heights?v*tr:Complex{};
   if(s.hWidth!=1.){auto mid=(tl+tt)*.5,side=(tl-tt)*.5*s.hWidth;tl=mid+side;tt=mid-side;mid=(bl+br)*.5;side=(bl-br)*.5*s.hWidth;bl=mid+side;br=mid-side;}
   Complex fl=s.front*(a-removal*c-s.rearInFront*d)-s.hRemoval*(tl+bl),fr=s.front*(b-removal*c+s.rearInFront*d)-s.hRemoval*(tt+br);
   if(s.delta){fl=a-fl;fr=b-fr; c=sl=sr=tl=tt=bl=br=0;}
   Complex values[]={fl,fr,c*s.center,sl,sr,tl,tt,bl,br};
   for(int j=0;j<9;j++){bins[j][i]=values[j];if(i==0||i==n/2)bins[j][i]=Complex(values[j].real(),0);else bins[j][n-i]=std::conj(values[j]);}
  }
  for(int j=0;j<9;j++){fft(bins[j],true);for(size_t i=0;i<n;i++)ola[j<3?j:j+1][(t+i)%(2*n)]+=bins[j][i].real()*w[i]/1.5;}
  // Original mid for independent subwoofer generation, with identical latency.
  for(size_t i=0;i<n;i++){size_t j=(t+i)%n;ola[3][(t+i)%(2*n)]+=(l[j]+r[j])*.5*w[i]*w[i]/1.5;}
 }
public:
 explicit Spectral(double rate,Settings cfg):n(size_t(1024)<<int(cfg.spSize)),hop(n/4),fs(rate),s(cfg),target(cfg),l(n),r(n),w(n),pl(n/2+1),pr(n/2+1),cross(n/2+1),L(n),R(n){s.hWidth=cfg.applyPairWidths?cfg.hWidth:1.;for(size_t i=0;i<n;i++)w[i]=.5-.5*std::cos(2*pi*i/n);for(auto& b:bins)b.resize(n);for(auto& b:ola)b.resize(2*n);filters();gains();}
 size_t latency()const{return n;}
 void configure(Settings cfg){target=cfg;}
 std::array<double,10> tick(double a,double b){std::array<double,10> y{};for(int j=0;j<10;j++){y[j]=ola[j][t%(2*n)];ola[j][t%(2*n)]=0;}l[t%n]=a;r[t%n]=b;++t;if(t%hop==0)frame();double mid=y[3];y[3]=0;if(s.sub&&!s.delta){if(s.redirect){for(int i:{0,1,2,4,5}){double x=y[i];y[3]+=low[i].tick(x);y[i]=high[i].tick(x)*(s.slope==12?-1:1);}}else y[3]=low[3].tick(mid);y[3]*=subGain;}for(auto& x:y)x*=outputGain;return y;}
};
}
