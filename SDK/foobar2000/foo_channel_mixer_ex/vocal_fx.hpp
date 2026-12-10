#pragma once
#include "spectral.hpp"
#include <cstdint>
namespace cmx {
// Centered block STFT: no additional sample delay. At block edges blend
// toward instantaneous M/S to avoid relying on unavailable adjacent blocks.
class VocalFX {
 std::vector<Complex> l,r,a,b;
 std::vector<double> w,weight;
public:
 std::vector<std::array<double,2>> extract(const float* pcm,size_t frames,unsigned stems,const Settings& s){
  if(!frames||!s.vocalFX||stems<5)return std::vector<std::array<double,2>>(frames);
  return extractStem(pcm+size_t(3)*frames*2,frames,getInstrumentFX(s,3));
 }
 std::vector<std::array<double,2>> extractStem(const float* v,size_t frames,const InstrumentFXConfig& c){
  std::vector<std::array<double,2>> out(frames);
  if(!frames||!c.enabled)return out;
  const auto& q=c.value;
  const size_t n=size_t(1024)<<int(q[1]),hop=n/4;
  if(q[0]!=0){
   l.resize(n);r.resize(n);a.resize(n);b.resize(n);w.resize(n);weight.assign(frames,0.);
   for(size_t j=0;j<n;++j)w[j]=.5-.5*std::cos(2*pi*j/n);
   for(int64_t start=-int64_t(n)+int64_t(hop);start<int64_t(frames);start+=hop){
    for(size_t j=0;j<n;++j){auto k=start+int64_t(j);double x=0,y=0;if(k>=0&&k<int64_t(frames)){x=v[2*k];y=v[2*k+1];}l[j]=x*w[j];r[j]=y*w[j];}
    fft(l,false);fft(r,false);
    for(size_t j=0;j<=n/2;++j){auto m=(l[j]+r[j])*.5;double den=std::norm(l[j])+std::norm(r[j])+1e-24;double sim=std::clamp(2*std::real(l[j]*std::conj(r[j]))/den,0.,1.);double guard=std::pow(sim,1.+3*(1-q[4]));double f=double(j)*sampleRate/n;double pass=f/std::sqrt(f*f+180.*180.);auto u=(l[j]-m*guard)*pass, z=(r[j]-m*guard)*pass; a[j]=u;b[j]=z;if(j&&j<n/2){a[n-j]=std::conj(u);b[n-j]=std::conj(z);}else{a[j]={u.real(),0};b[j]={z.real(),0};}}
    fft(a,true);fft(b,true);
    for(size_t j=0;j<n;++j){auto k=start+int64_t(j);if(k>=0&&k<int64_t(frames)){const auto idx=static_cast<size_t>(k);out[idx][0]+=a[j].real()*w[j];out[idx][1]+=b[j].real()*w[j];weight[idx]+=w[j]*w[j];}}
   }
  }
  for(size_t i=0;i<frames;++i){double side=.5*(v[2*i]-v[2*i+1]);double blend=q[0]==0?0.:q[0]==1?1.:c.extra[0];blend*=std::clamp(double((std::min)(i,frames-1-i))/double(n/2),0.,1.);double norm=q[0]==0?1.:(std::max)(weight[i],1e-12);out[i][0]=(1-blend)*side+blend*out[i][0]/norm;out[i][1]=-(1-blend)*side+blend*out[i][1]/norm;}
  return out;
 }
 unsigned sampleRate;
 explicit VocalFX(unsigned rate):sampleRate(rate){}
};
}
