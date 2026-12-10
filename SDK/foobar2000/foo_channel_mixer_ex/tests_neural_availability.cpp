#include "neural_availability.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
using namespace cmx;
namespace fs=std::filesystem;
int main(){
 using A=NeuralAvailability;
 const auto nonce=std::chrono::steady_clock::now().time_since_epoch().count();
 const auto tmp=fs::temp_directory_path()/("cmx_availability_"+std::to_string(nonce));
 assert(fs::create_directory(tmp));
 struct Cleanup{fs::path p;~Cleanup(){std::error_code ec;fs::remove_all(p,ec);}} cleanup{tmp};
 const auto app=tmp/"Local AppData", dir=app/"CMXNeural", reg=dir/"worker_path.txt";
 const auto worker=tmp/fs::path(u8"Worker \u00e9") ;
 unsigned cases=0;
 auto expect=[&](A expected){auto result=inspectNeuralInstallation(app);assert(result.status==expected);assert(neuralAvailabilityText(expected)[0]);assert(neuralAvailabilityDetail(expected)[0]);++cases;return result;};
 auto write=[&](const fs::path& p,const std::string& content){std::ofstream f(p,std::ios::binary);assert(f);f.write(content.data(),content.size());assert(f);};
 auto utf8=worker.u8string();std::string root(utf8.begin(),utf8.end());
 assert(inspectNeuralInstallation({}).status==A::localAppDataUnavailable);++cases;
 expect(A::notRegistered);
 fs::create_directories(dir);expect(A::notRegistered);
 fs::create_directory(reg);expect(A::unreadableRegistration);fs::remove(reg);
 write(reg,"");expect(A::invalidPath);
 write(reg,"\r\n");expect(A::invalidPath);
 write(reg,"relative/path\n");expect(A::invalidPath);
 write(reg,root+std::string("\0invalid",8));expect(A::invalidPath);
 write(reg,root+"\r\n");expect(A::missingPython);
 auto python=worker/".venv"/"Scripts"/"python.exe", script=worker/"bridge_worker.py";
 fs::create_directories(python.parent_path());fs::create_directory(python);expect(A::missingPython);fs::remove(python);
 write(python,"placeholder, never executed");expect(A::missingWorker);
 fs::create_directory(script);expect(A::missingWorker);fs::remove(script);
 write(script,"placeholder, never executed");assert(expect(A::detected).root==worker);
 write(reg,root);assert(expect(A::detected).root==worker);
 write(reg,root+"\nsecond/path\n");expect(A::invalidPath);
 write(reg,root+"\n\n");expect(A::invalidPath);
 write(reg,root+"\rbroken");expect(A::invalidPath);
 write(reg,std::string(128*1024+1,'x'));expect(A::invalidPath);
 write(reg,root+"\r\n");assert(expect(A::detected).root==worker);
 fs::remove(python);expect(A::missingPython);
 write(python,"placeholder");fs::remove(script);expect(A::missingWorker);
 fs::remove(reg);expect(A::notRegistered);
 std::cout<<cases<<" availability cases passed\n";
}
