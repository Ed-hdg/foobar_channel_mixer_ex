#pragma once
#include "streaming.hpp"
#include <memory>
namespace cmxbridge {
// Controller owns this object. Retains exactly the not-yet-emitted stereo PCM.
// Destroy only after cancelling any in-flight request, or after a successful drain.
class NeuralBuffer {
 std::unique_ptr<Streaming> stream;
 std::vector<float> raw;
 unsigned count;
public:
 NeuralBuffer(Client& c,unsigned rate,unsigned stems,unsigned profile=0):stream(std::make_unique<Streaming>(c,rate,stems,profile)),count(stems){raw.reserve(size_t(rate)*12);}
 size_t frames()const{return raw.size()/2;}
 size_t capacity()const{return stream?stream->capacity():0;}
 bool busy()const{return stream&&stream->busy();}
 bool discardReady(){return !stream||stream->discardReady();}
 bool done()const{return stream&&stream->done();}
 double inference()const{return stream?stream->inference():0;}
 void push(const float* p,size_t n){if(!stream||n>capacity())throw std::logic_error("Neural input backpressure");raw.insert(raw.end(),p,p+2*n);stream->push(p,n);}
 void end(){if(stream)stream->end();}
 bool poll(std::vector<float>& out,size_t& n,std::vector<float>* original=nullptr){if(!stream||!stream->poll(out,n))return false;if(n>frames()||out.size()!=size_t(count)*n*2)throw std::runtime_error("Neural output dimensions");if(original)original->assign(raw.begin(),raw.begin()+n*2);raw.erase(raw.begin(),raw.begin()+n*2);return true;}
 // Caller must cancel client before destroying a failed/in-flight stream.
 std::vector<float> abandon(){stream.reset();return std::move(raw);}
};
}
