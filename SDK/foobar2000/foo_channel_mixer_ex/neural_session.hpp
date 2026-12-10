#pragma once
#include "stream_reuse.hpp"
#include "idle_worker_cache.hpp"
#include "neural_availability.hpp"
#include <atomic>
#include <memory>
#include <system_error>
#include <iterator>
#include <vector>
#include <fstream>
#include <filesystem>
namespace cmx {
enum class NeuralStatus:int {idle,starting,ready,processing,fallback,unsupported,nativeQuad,nativeMultichannel,retained,quadProcessing,quadFallback};
inline std::atomic<NeuralStatus> neuralStatus{NeuralStatus::idle};
inline std::atomic<unsigned> neuralInferenceMs{0};
inline std::atomic<unsigned> neuralBufferedMs{0};
inline const wchar_t* neuralStatusText(){switch(neuralStatus.load()){case NeuralStatus::starting:return L"Starting CUDA worker...";case NeuralStatus::ready:return L"Worker ready";case NeuralStatus::retained:return L"Worker retained - waiting for input";case NeuralStatus::processing:return L"Neural processing";case NeuralStatus::quadProcessing:return L"Quad: 4 stems, vocal center + conventional heights";case NeuralStatus::quadFallback:return L"Quad: worker unavailable - original bed + Matrix heights";case NeuralStatus::fallback:return L"Worker unavailable - front-only fallback";case NeuralStatus::nativeQuad:return L"Quad input - conventional route (Neural inactive)";case NeuralStatus::nativeMultichannel:return L"Native input - Neural inactive";case NeuralStatus::unsupported:return L"Neural: unsupported input format or rate";default:return L"Worker inactive";}}
// Share the exact registration/file checks with the Engine UI.
inline NeuralInstallation registeredNeuralInstallation(){
 wchar_t app[32768];DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",app,DWORD(std::size(app)));
 if(!n||n>=std::size(app))return {NeuralAvailability::localAppDataUnavailable,{}};
 return inspectNeuralInstallation(std::filesystem::path(app));
}
// Owns one Python subprocess and one mapping. No worker is started unless Neural is used.
class NeuralSession {
 std::filesystem::path dir;
 std::atomic<bool> cancelled{false};
 HANDLE process=nullptr,job=nullptr;
 std::unique_ptr<cmxbridge::Client> client;
 std::unique_ptr<cmxbridge::StreamReuse> streams;
 unsigned count;
 static std::filesystem::path workerRoot(){
  auto installation=registeredNeuralInstallation();
  if(installation.status==NeuralAvailability::localAppDataUnavailable)throw std::runtime_error("LOCALAPPDATA unavailable");
  if(installation.status==NeuralAvailability::notRegistered)throw std::runtime_error("Run REGISTER_NEURAL_WORKER.cmd first");
  if(installation.status!=NeuralAvailability::detected)throw std::runtime_error("Registered worker path invalid or incomplete");
  return std::move(installation.root);
 }
 static std::wstring quote(const std::filesystem::path& p){return L"\""+p.wstring()+L"\"";}
 void cleanup()noexcept{
  cancelled.store(true);streams.reset();
  if(process){if(WaitForSingleObject(process,0)==WAIT_TIMEOUT){TerminateProcess(process,1);WaitForSingleObject(process,1000);}CloseHandle(process);process=nullptr;}
  if(job){CloseHandle(job);job=nullptr;}
  client.reset();if(!dir.empty()){std::error_code ec;std::filesystem::remove_all(dir,ec);dir.clear();}
 }
public:
 explicit NeuralSession(bool six):count(six?7:5){try{
  auto root=workerRoot();auto python=root/L".venv"/L"Scripts"/L"python.exe";
  static std::atomic<unsigned> seq{0};auto tmp=std::filesystem::temp_directory_path();
  for(unsigned attempt=0;attempt<16;++attempt){auto candidate=tmp/(L"cmx_neural_"+std::to_wstring(GetCurrentProcessId())+L"_"+std::to_wstring(GetTickCount64())+L"_"+std::to_wstring(++seq));if(std::filesystem::create_directory(candidate)){dir=std::move(candidate);break;}}
  if(dir.empty())throw std::runtime_error("Cannot create worker session");
  client=std::make_unique<cmxbridge::Client>(dir,[this]{return cancelled.load()||(process&&WaitForSingleObject(process,0)!=WAIT_TIMEOUT);});
  streams=std::make_unique<cmxbridge::StreamReuse>(*client,count);
  std::wstring cmd=quote(python)+L" "+quote(root/L"bridge_worker.py")+L" "+quote(dir)+L" --model "+(six?L"htdemucs_6s":L"htdemucs")+L" --device cuda";
  STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
  if(!CreateProcessW(python.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW|CREATE_SUSPENDED,nullptr,root.c_str(),&si,&pi))throw std::runtime_error("Cannot launch Python worker");
  process=pi.hProcess;job=CreateJobObjectW(nullptr,nullptr);if(job){JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim{};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;if(!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&lim,sizeof(lim))||!AssignProcessToJobObject(job,process)){CloseHandle(job);job=nullptr;}}
  DWORD resumed=ResumeThread(pi.hThread);CloseHandle(pi.hThread);if(resumed==DWORD(-1))throw std::runtime_error("Cannot resume worker");
  neuralStatus.store(NeuralStatus::starting);neuralInferenceMs.store(0);
 }catch(...){cleanup();throw;}}
 ~NeuralSession(){cleanup();}
 NeuralSession(const NeuralSession&)=delete;NeuralSession& operator=(const NeuralSession&)=delete;
 bool start(unsigned rate,unsigned profile){return streams->start(rate,profile);}
 bool reap(){return streams->reap();}
 void retire(){streams->retire();}
 cmxbridge::NeuralBuffer* get()const{return streams->get();}
 unsigned stems()const{return count;}
 bool healthy()const noexcept{try{if(cancelled.load()||!process||WaitForSingleObject(process,0)!=WAIT_TIMEOUT)return false;std::error_code ec;bool error=std::filesystem::exists(dir/"error.json",ec);return !error&&!ec;}catch(...){return false;}}
 void finish(){streams->finish();neuralStatus.store(NeuralStatus::ready);}
 std::vector<float> abandon(){cancelled.store(true);return streams?streams->abandon():std::vector<float>{};}
};
inline IdleWorkerCache<NeuralSession> neuralWorkerCache;
}
