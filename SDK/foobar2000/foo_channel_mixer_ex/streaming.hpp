#pragma once
#include "bridge_client.hpp"
#include "stream_profiles.hpp"
#include <algorithm>
#include <future>
#include <deque>
namespace cmxbridge {
// Single producer; worker owns bridge calls. At most one in-flight window.
// Output callback receives planar-by-stem, interleaved stereo, exactly hop frames (tail may be shorter).
class Streaming {
 Client& client; unsigned rate, count; size_t hop, window, received=0, emitted=0;
 std::vector<float> input, weights, accum; std::future<Result> pending; bool finished=false;
 size_t valid=0; double lastInference=0;
 void launch(){ auto block=input; block.resize(window*2,0); valid=(std::min)(hop,received-emitted); pending=std::async(std::launch::async,[this,b=std::move(block)]{client.ready();return client.process(b,rate);}); }
public:
 Streaming(Client& c,unsigned r,unsigned stems,unsigned profile=0):client(c),rate(r),count(stems),hop(profileFrames(r,streamProfile(profile).hopMs)),window(profileFrames(r,streamProfile(profile).windowMs)),weights(window),accum(window*2*stems){if(r<8000||r>192000||(stems!=5&&stems!=7))throw std::invalid_argument("stream settings");input.reserve(window*2);}
 bool busy()const{return pending.valid();}
 // Only discard a completed request. Never start another bridge call until this one has finished.
 bool discardReady(){if(!busy())return true;if(!ready())return false;(void)pending.get();return true;}
 bool ready()const{return busy()&&pending.wait_for(std::chrono::seconds(0))==std::future_status::ready;}
 size_t capacity()const{return finished||busy()?0:window-input.size()/2;}
 void push(const float* pcm,size_t frames){if(frames>capacity())throw std::logic_error("stream backpressure");input.insert(input.end(),pcm,pcm+frames*2);received+=frames;if(input.size()==window*2)launch();}
 void end(){finished=true;if(!busy()&&received>emitted)launch();}
 bool done()const{return finished&&!busy()&&received==emitted;}
 double inference()const{return lastInference;}
 // Poll on non-real-time controller. No waiting unless result is ready.
 bool poll(std::vector<float>& out,size_t& frames){if(!ready())return false;auto r=pending.get();if(r.stems!=count||r.pcm.size()!=count*window*2)throw std::runtime_error("Invalid stream response");lastInference=r.inference;
 for(size_t i=0;i<window;++i){float w=float((std::min)(i+1,window-i))/float(hop);w=(std::min)(w,1.f);weights[i]+=w;for(unsigned s=0;s<count;++s)for(unsigned ch=0;ch<2;++ch)accum[(s*window+i)*2+ch]+=w*r.pcm[(s*window+i)*2+ch];}
 frames=valid;out.resize(count*frames*2);for(unsigned s=0;s<count;++s){auto a=accum.begin()+s*window*2;for(size_t i=0;i<frames;++i)for(unsigned ch=0;ch<2;++ch)out[(s*frames+i)*2+ch]=a[i*2+ch]/weights[i];std::move(a+hop*2,a+window*2,a);std::fill(a+(window-hop)*2,a+window*2,0.f);}
 std::move(weights.begin()+hop,weights.end(),weights.begin());std::fill(weights.end()-hop,weights.end(),0.f);emitted+=frames;input.erase(input.begin(),input.begin()+(std::min)(input.size(),hop*2));if(finished&&received>emitted)launch();return true;}
};
}
