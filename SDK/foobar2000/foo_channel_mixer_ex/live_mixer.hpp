#pragma once
#include "mixer.hpp"
#include <optional>
namespace cmx {
// Fixed-duration crossfade. At steady state only one original DSP runs.
// Rapid updates replace the queued destination, never interrupt a fade.
class LiveMixer {
 Mixer current;
 std::optional<Mixer> next;
 std::optional<Settings> queued;
 unsigned length, pos=0;
 void start(Settings s){next.emplace(current);next->reconfigure(s);pos=0;}
public:
 explicit LiveMixer(double fs,Settings s={}):current(fs,s),length((std::max)(2u,static_cast<unsigned>(std::lround(fs*.05)))){}
 void set(Settings s){if(next)queued=s;else start(s);}
 bool transitioning() const noexcept {return next.has_value();}
 Frame tick(double l,double r,bool quad=false,double ql=0,double qr=0){
  auto a=current.tick(l,r,quad,ql,qr);
  if(!next)return a;
  auto b=next->tick(l,r,quad,ql,qr);
  double w=double(pos)/double(length-1);
  for(size_t i=0;i<a.size();++i)a[i]+=(b[i]-a[i])*w;
  if(++pos==length){current=*next;next.reset();if(queued){auto s=*queued;queued.reset();start(s);}}
  return a;
 }
};
}
