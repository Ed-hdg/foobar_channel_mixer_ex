#include "mixer.hpp"
#include <iostream>
#include <cassert>
using namespace cmx;
void near(double a,double b,double e=1e-8){if(std::abs(a-b)>e){std::cerr<<a<<" != "<<b<<"\n";std::exit(1);}}
int main(){Settings s;s.headroomDb=0;s.center=1;s.rear=1;Mixer m(48000,s);auto a=m.tick(1,1);near(a[0],1);near(a[2],1);near(a[4],0);a=m.tick(1,-1);near(a[2],0);near(a[4],1);near(a[5],-1);a=m.tick(1,0);near(a[0],1);near(a[1],0);near(a[4],.5);near(a[5],-.5);std::cout<<"PASS matrix mono, antiphase, left only\n";
s.adaptive=true;s.selectivity=1;Mixer ad(48000,s);for(int i=0;i<48000;i++)a=ad.tick(1,0);near(a[2],0);std::cout<<"PASS adaptive center rejects hard-panned signal\n";
for(int slope:{12,24}){Filter lo,hi;lo.design(48000,80,false,slope);hi.design(48000,80,true,slope);double x2=0,l2=0,h2=0,sum2=0;for(int i=0;i<96000;i++){double x=sin(2*pi*80*i/48000),l=lo.tick(x),h=hi.tick(x)*(slope==12?-1:1);if(i>=48000){x2+=x*x;l2+=l*l;h2+=h*h;sum2+=(l+h)*(l+h);}}near(sqrt(l2/x2),.5,1e-6);near(sqrt(h2/x2),.5,1e-6);near(sqrt(sum2/x2),1,1e-6);std::cout<<"PASS LR"<<slope<<" crossover: -6.02 dB each, unity summed magnitude at cutoff\n";}
s.sub=true;s.redirect=false;s.adaptive=false;Mixer sub(48000,s);for(int i=0;i<48000;i++)a=sub.tick(1,1);near(a[3],1,1e-6);near(a[0],1);std::cout<<"PASS sub addition preserves front\n";s.redirect=true;Mixer red(48000,s);for(int i=0;i<48000;i++)a=red.tick(1,1);near(a[0],0,1e-6);near(a[3],3,1e-6);std::cout<<"PASS bass redirect sums low bands\n";
for(double fs:{44100,48000,96000,192000}){Mixer t(fs,s);for(int i=0;i<10000;i++){a=t.tick(sin(i*.1),cos(i*.17));for(double v:a)assert(std::isfinite(v));}}std::cout<<"PASS finite output at 44.1/48/96/192 kHz\n";}
