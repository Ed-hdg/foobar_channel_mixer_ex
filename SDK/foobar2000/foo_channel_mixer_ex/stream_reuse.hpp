#pragma once
#include "neural_buffer.hpp"
namespace cmxbridge {
// Controller-thread only. One active or retired buffer, never two bridge callers.
// Retire on a discontinuity; do not block flush waiting for an outstanding inference.
// Owner must cancel the Client before destroying this object if an inference is pending.
class StreamReuse {
 Client& client; unsigned count;
 std::unique_ptr<NeuralBuffer> active,retired;
public:
 StreamReuse(Client& c,unsigned stems):client(c),count(stems){}
 NeuralBuffer* get()const{return active.get();}
 bool reap(){if(retired){if(!retired->discardReady())return false;retired.reset();}return true;}
 bool start(unsigned rate,unsigned profile){if(active)return true;if(!reap())return false;active=std::make_unique<NeuralBuffer>(client,rate,count,profile);return true;}
 void retire(){if(active){if(active->busy())retired=std::move(active);else active.reset();}}
 void finish(){active.reset();}
 std::vector<float> abandon(){return active?active->abandon():std::vector<float>{};}
};
}
