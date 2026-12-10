#include "reference_standard.hpp"
#include "idle_worker_cache.hpp"
#include "stream_profiles.hpp"
#include <cassert>
#include <iostream>
#include <atomic>
#include <thread>
using namespace cmx;
struct Worker {static inline std::atomic<int> alive{0};unsigned n;bool ok;Worker(unsigned s,bool good=true):n(s),ok(good){++alive;}~Worker(){--alive;}unsigned stems()const{return n;}bool healthy()const{return ok;}void retire(){} };
static std::string replaceProfile(std::string s,const std::string& val){auto key=s.find("\"neuralProfile\"");assert(key!=std::string::npos);auto colon=s.find(':',key);auto a=s.find_first_not_of(" \t",colon+1), b=s.find_first_of(",\r\n}",a);assert(a!=std::string::npos&&b!=std::string::npos);s.replace(a,b-a,val);return s;}
int main(){unsigned cases=0;
 for(int mode=0;mode<4;++mode){Settings s;s.neural=mode==3;s.spectral=mode==1||mode==2;s.hybrid=mode==2;s.neuralQuad=true;s.quadFFTHeights=true;s.quadVocalSubtract=.37;s.groupGain[2]=.81;auto json=exportPreset(s);for(int id=0;id<4;++id){Settings r;assert(importPreset(replaceProfile(json,std::to_string(id)),r));assert(presetValues(r)==presetValues(s));assert(presetValues(r).at("neuralProfile")==0);++cases;}for(auto invalid:{"-1","4","1.5","999999"}){Settings r;assert(!importPreset(replaceProfile(json,invalid),r));++cases;}}
 for(unsigned i=0;i<4;++i){assert(cmxbridge::validLegacyStreamProfile(i));++cases;}assert(!cmxbridge::validLegacyStreamProfile(4));assert(!cmxbridge::validLegacyStreamProfile(0xffffffffu));++cases;
 for(unsigned r:{8000u,44100u,48000u,96000u,192000u}){auto p=cmxbridge::streamProfile(0);assert(cmxbridge::profileFrames(r,p.windowMs)==6*r);assert(cmxbridge::profileFrames(r,p.hopMs)==2*r);++cases;}for(unsigned i=1;i<4;++i){bool threw=false;try{(void)cmxbridge::streamProfile(i);}catch(const std::invalid_argument&){threw=true;}assert(threw);++cases;}
 {IdleWorkerCache<Worker> c;auto lease=c.generation();assert(c.put(std::make_unique<Worker>(7),lease));auto w=c.take(7);assert(w&&Worker::alive==1);assert(c.put(std::move(w),lease));c.clear();assert(Worker::alive==0&&!c.take(7));++cases;
 auto w2=std::make_unique<Worker>(5);lease=c.generation();c.clear();assert(!c.put(std::move(w2),lease));assert(Worker::alive==0);++cases;
 lease=c.generation();assert(c.put(std::make_unique<Worker>(5),lease));assert(!c.take(7));assert(Worker::alive==0);++cases;
 assert(!c.put(std::make_unique<Worker>(5,false),lease));assert(Worker::alive==0);++cases;
 assert(c.put(std::make_unique<Worker>(5),lease));assert(c.put(std::make_unique<Worker>(7),lease));assert(Worker::alive==1);c.shutdown();assert(Worker::alive==0);assert(!c.put(std::make_unique<Worker>(7),lease));assert(Worker::alive==0&&!c.take(7));++cases;}
 for(int i=0;i<100;++i){IdleWorkerCache<Worker> c;auto lease=c.generation();std::thread t([&]{c.put(std::make_unique<Worker>(7),lease);});c.clear();t.join();assert(!c.take(7));assert(Worker::alive==0);++cases;}
 std::cout<<cases<<" profile migration, invalid inputs, fixed Reference and cache lifetime cases PASS\n";
}
