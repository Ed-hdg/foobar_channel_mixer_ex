#pragma once
#include <filesystem>
#include <functional>
#include <string>
#include <utility>
#include <fstream>
#include <vector>
#include <chrono>
#include <thread>
#include <stdexcept>
#include <cstring>
#include <cstdint>
#include <cmath>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#endif
namespace cmxbridge {
namespace fs=std::filesystem;
constexpr size_t maxFrames=6*192000, inputBytes=maxFrames*2*4, sizeBytes=inputBytes+maxFrames*7*2*4;
static_assert(sizeof(float)==4);
struct Mapping {
 void* ptr=nullptr;
#ifdef _WIN32
 HANDLE file=INVALID_HANDLE_VALUE,map=nullptr;
#else
 int file=-1;
#endif
 explicit Mapping(const fs::path& p){
#ifdef _WIN32
 file=CreateFileW(p.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(file!=INVALID_HANDLE_VALUE){map=CreateFileMappingW(file,nullptr,PAGE_READWRITE,0,DWORD(sizeBytes),nullptr);if(map)ptr=MapViewOfFile(map,FILE_MAP_ALL_ACCESS,0,0,sizeBytes);}
#else
 file=open(p.c_str(),O_RDWR|O_CREAT|O_EXCL,0600);if(file>=0&&ftruncate(file,sizeBytes)==0){ptr=mmap(nullptr,sizeBytes,PROT_READ|PROT_WRITE,MAP_SHARED,file,0);if(ptr==MAP_FAILED)ptr=nullptr;}
#endif
 if(!ptr){close();throw std::runtime_error("Cannot create PCM mapping");}}
 void close(){
#ifdef _WIN32
 if(ptr)UnmapViewOfFile(ptr);if(map)CloseHandle(map);if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
#else
 if(ptr)munmap(ptr,sizeBytes);if(file>=0)::close(file);
#endif
 ptr=nullptr;}
 ~Mapping(){close();} Mapping(const Mapping&)=delete;Mapping& operator=(const Mapping&)=delete;
};
struct Result {unsigned stems;double inference;std::vector<float> pcm;};
// Single caller on a background thread only. New session required after timeout.
class Client {
 fs::path dir; Mapping mem; uint64_t seq=0; bool failed=false; std::function<bool()> cancelled;
 void wait(const char* name,int ms){auto end=std::chrono::steady_clock::now()+std::chrono::milliseconds(ms);for(;;){if(cancelled&&cancelled())throw std::runtime_error("Worker stopped or cancelled");if(fs::exists(dir/name))return;if(fs::exists(dir/"error.json"))throw std::runtime_error("Worker initialization failed; see error.json");if(std::chrono::steady_clock::now()>=end)throw std::runtime_error("Worker timeout");std::this_thread::sleep_for(std::chrono::milliseconds(2));}}
public:
 explicit Client(fs::path d,std::function<bool()> cancel={}):dir(std::move(d)),mem(dir/"pcm.bin"),cancelled(std::move(cancel)){}
 void ready(int ms=60000){wait("ready.json",ms);}
 Result process(const std::vector<float>& x,unsigned rate,int timeout=10000){if(failed)throw std::runtime_error("Session invalid; restart worker");if(x.empty()||x.size()%2||rate<8000||rate>192000||x.size()/2>maxFrames||x.size()/2>6u*rate)throw std::invalid_argument("Invalid PCM dimensions");for(float v:x)if(!std::isfinite(v))throw std::invalid_argument("Nonfinite PCM");try{
 auto frames=x.size()/2;std::memcpy(mem.ptr,x.data(),x.size()*4);++seq;{std::ofstream f(dir/"request.tmp");f<<seq<<' '<<frames<<' '<<rate<<'\n';if(!f)throw std::runtime_error("Request write failed");}fs::rename(dir/"request.tmp",dir/"request.txt");wait("response.txt",timeout);uint64_t id=0;int status=-1;unsigned count=0;double elapsed=0;{std::ifstream f(dir/"response.txt");if(!(f>>id>>status>>count>>elapsed))throw std::runtime_error("Malformed response");}fs::remove(dir/"response.txt");if(id!=seq||status!=0||(count!=5&&count!=7))throw std::runtime_error("Invalid worker response");Result r{count,elapsed,std::vector<float>(count*x.size())};std::memcpy(r.pcm.data(),static_cast<char*>(mem.ptr)+inputBytes,r.pcm.size()*4);return r;
 }catch(...){failed=true;throw;}}
 void stop(){std::ofstream(dir/"stop");}
};
}
