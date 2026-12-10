#pragma once
#include "input_route.hpp"
#include <cmath>
#include <cstddef>
namespace cmx {
inline unsigned channelIndex(unsigned mask,unsigned bit){unsigned i=0;for(unsigned b=1;b&&b<bit;b<<=1)if(mask&b)++i;return i;}
inline bool quadContainer(unsigned mask){return mask==0x37||mask==0x607||mask==0x3f||mask==0x60f;}
// Conservative: only qualify a near-silent center/LFE during active program material.
struct QuadDetector { unsigned long long frames=0; bool rejected=false; void reset(){frames=0;rejected=false;}
 template<class T> bool inspect(const T* p,size_t n,unsigned count,unsigned mask,unsigned fs){if(!quadContainer(mask)||rejected)return false;bool active=false;for(size_t i=0;i<n;i++){auto f=p+i*count;for(unsigned b=1;b&&b<=mask;b<<=1)if(mask&b){double x=std::abs(double(f[channelIndex(mask,b)]));if(b==4||b==8){if(x>1e-5){rejected=true;return false;}}else if(x>0.001)active=true;}}if(active)frames+=n;return frames>=3ull*fs;}
};
}
