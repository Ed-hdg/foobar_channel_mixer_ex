// Real Streaming and mapped-file bridge; synthetic worker, no CUDA needed.
#include "neural_buffer.hpp"
#include "neural_quad.hpp"
#include <cassert>
#include <iostream>
#include <atomic>
using namespace cmx;using namespace cmxbridge;
int main(){unsigned cases=0;for(unsigned rate:{8000u,44100u,96000u}){
 auto dir=std::filesystem::temp_directory_path()/("cmx_quad_test_"+std::to_string(rate)+"_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));std::filesystem::create_directory(dir);
 {Client c(dir);std::atomic<bool> done{false};std::thread worker([&]{std::fstream m(dir/"pcm.bin",std::ios::binary|std::ios::in|std::ios::out);std::ofstream(dir/"ready.json")<<"{}";while(!done.load()){if(!std::filesystem::exists(dir/"request.txt")){std::this_thread::sleep_for(std::chrono::milliseconds(1));continue;}size_t id,n;unsigned fs;{std::ifstream r(dir/"request.txt");r>>id>>n>>fs;assert(r);}std::filesystem::remove(dir/"request.txt");std::vector<float> pcm(n*2),out(n*2*5,0);m.seekg(0);m.read(reinterpret_cast<char*>(pcm.data()),pcm.size()*4);assert(m);for(size_t j=0;j<pcm.size();j++){out[3*pcm.size()+j]=pcm[j]*.5f;out[4*pcm.size()+j]=pcm[j]*.5f;}m.seekp(inputBytes);m.write(reinterpret_cast<char*>(out.data()),out.size()*4);m.flush();assert(m);{std::ofstream r(dir/"response.tmp");r<<id<<" 0 5 .1\n";}std::filesystem::rename(dir/"response.tmp",dir/"response.txt");}});
 for(unsigned pass=0;pass<2;pass++){
  NeuralBuffer b(c,rate,5,0);QuadSourceQueue q;size_t total=rate*7+37,entered=0,emitted=0;auto sample=[&](size_t i){float a=float(int(i%1024)-512)/1024;return QuadSample{a,a*.5f,-a,a*.25f};};
  auto poll=[&](){std::vector<float> out;size_t n=0;if(!b.poll(out,n))return false;auto raw=q.take(n);for(size_t i=0;i<n;i++){assert(raw[i]==sample(emitted+i));double v=quadVocalMid(out.data(),n,i);assert(std::abs(v-(double(raw[i][0])+raw[i][1])*.25)<1e-7);}emitted+=n;assert(q.size()==b.frames());return true;};
  while(entered<total){size_t n=std::min({b.capacity(),total-entered,size_t(8192)});if(n){std::vector<float> block(n*2);for(size_t i=0;i<n;i++){auto a=sample(entered+i);q.push(a);block[i*2]=a[0];block[i*2+1]=a[1];}b.push(block.data(),n);entered+=n;}if(!poll()&&!n)std::this_thread::sleep_for(std::chrono::milliseconds(1));}
  b.end();while(!b.done()){if(!poll())std::this_thread::sleep_for(std::chrono::milliseconds(1));}assert(emitted==total&&q.size()==0);++cases;
 }
 done=true;worker.join();}
 std::filesystem::remove_all(dir);
 }std::cout<<cases<<" real streaming / mapped protocol cases, exact original Quad alignment, vocal alignment and tail PASS\n";
}
