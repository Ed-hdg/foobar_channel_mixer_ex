#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <stdexcept>
#include <utility>
namespace cmx {
// File detection only: no Python process, imports, GPU initialization or model downloads.
enum class NeuralAvailability { localAppDataUnavailable, notRegistered, unreadableRegistration, invalidPath, missingPython, missingWorker, inaccessibleFiles, detected };
struct NeuralInstallation {
 NeuralAvailability status;
 std::filesystem::path root;
};
inline NeuralInstallation inspectNeuralInstallation(const std::filesystem::path& localAppData) {
 namespace fs=std::filesystem;
 using A=NeuralAvailability;
 if(localAppData.empty())return {A::localAppDataUnavailable,{}};
 auto registration=localAppData/"CMXNeural"/"worker_path.txt";
 std::error_code ec;
 auto regStatus=fs::status(registration,ec);
 if(ec&&ec!=std::errc::no_such_file_or_directory&&ec!=std::errc::not_a_directory)return {A::unreadableRegistration,{}};
 if(!fs::exists(regStatus))return {A::notRegistered,{}};
 if(!fs::is_regular_file(regStatus))return {A::unreadableRegistration,{}};
 std::ifstream f(registration,std::ios::binary);
 std::string line;
 if(!f)return {A::unreadableRegistration,{}};
 // Bound malformed registrations before allocating or probing a path.
 // Windows extended paths can contain up to 32767 UTF-16 code units.
 // 128 KiB leaves room for their UTF-8 representation and line ending.
 constexpr size_t maxRegistrationBytes=128*1024;
 line.reserve(256);
 for(char ch;f.get(ch);){
  if(line.size()==maxRegistrationBytes)return {A::invalidPath,{}};
  line.push_back(ch);
 }
 if(f.bad()||!f.eof())return {A::unreadableRegistration,{}};
 if(!line.empty()&&line.back()=='\n')line.pop_back();
 if(!line.empty()&&line.back()=='\r')line.pop_back();
 if(line.empty()||line.find('\0')!=std::string::npos||line.find('\r')!=std::string::npos||line.find('\n')!=std::string::npos)return {A::invalidPath,{}};
 fs::path root;
 try{root=fs::path(std::u8string(line.begin(),line.end()));}catch(const fs::filesystem_error&){return {A::invalidPath,{}};}catch(const std::range_error&){return {A::invalidPath,{}};}
 if(!root.is_absolute())return {A::invalidPath,{}};
 const auto check=[&](const fs::path& p,A missing){
  std::error_code e;auto st=fs::status(p,e);
  if(e&&e!=std::errc::no_such_file_or_directory&&e!=std::errc::not_a_directory)return A::inaccessibleFiles;
  return fs::is_regular_file(st)?A::detected:missing;
 };
 auto result=check(root/".venv"/"Scripts"/"python.exe",A::missingPython);
 if(result==A::detected)result=check(root/"bridge_worker.py",A::missingWorker);
 return {result,std::move(root)};
}
inline const wchar_t* neuralAvailabilityText(NeuralAvailability s){
 using A=NeuralAvailability;
 switch(s){
 case A::localAppDataUnavailable:return L"Unavailable: LOCALAPPDATA not found";
 case A::notRegistered:return L"Not configured";
 case A::unreadableRegistration:return L"Unavailable: cannot read registration";
 case A::invalidPath:return L"Unavailable: invalid registered path";
 case A::missingPython:return L"Incomplete installation: Python environment missing";
 case A::missingWorker:return L"Incomplete installation: Worker script missing";
 case A::inaccessibleFiles:return L"Unavailable: cannot access Worker files";
 case A::detected:return L"Installation detected";
 }
 return L"Unknown";
}
inline const wchar_t* neuralAvailabilityDetail(NeuralAvailability s){
 using A=NeuralAvailability;
 switch(s){
 case A::detected:return L"Python and Worker files found. CUDA, dependencies and models are not tested here.";
 case A::localAppDataUnavailable:return L"Check the Windows user environment. Conventional engines remain available.";
 case A::notRegistered:return L"Set up the optional Worker and run REGISTER_NEURAL_WORKER.cmd.";
 case A::invalidPath:case A::unreadableRegistration:return L"Check the registration and run REGISTER_NEURAL_WORKER.cmd again.";
 case A::missingPython:case A::missingWorker:return L"Repair the Worker folder or register the correct installation.";
 case A::inaccessibleFiles:return L"Check access to the registered Worker folder.";
 }
 return L"Conventional engines do not require Neural.";
}
}
