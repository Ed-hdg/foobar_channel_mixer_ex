#include "stdafx.h"
#include "live_mixer.hpp"
#include "input_route.hpp"
#include "quad_detect.hpp"
#include "height.hpp"
#include "hybrid.hpp"
#include "analysis_stage.hpp"
#include "hud.hpp"
#include "neural_session.hpp"
#include "discontinuity_guard.hpp"
#include "neural_mix.hpp"
#include "neural_quad.hpp"
#include "factory_presets.hpp"
#include "reference_standard.hpp"
#include <commdlg.h>
#include <shellapi.h>
#pragma comment(lib,"shell32.lib")
#include <fstream>
#include <filesystem>
#pragma comment(lib,"comdlg32.lib")
static_assert(cmx::stereoMask==audio_chunk::channel_config_stereo);
static_assert(cmx::quadBackMask==audio_chunk::channel_config_4point0);
static_assert(cmx::quadSideMask==audio_chunk::channel_config_4point0_side);
static_assert(cmx::surroundBackMask==audio_chunk::channel_config_5point1);
static_assert(cmx::surroundSideMask==audio_chunk::channel_config_5point1_side);
#include <mutex>
#include <optional>
#include <memory>
#include <commctrl.h>
#pragma comment(lib, "comctl32.lib")
#include <vector>
#include <cwchar>
#include <cstdlib>
#include <limits>
static constexpr GUID mixer_guid = {0x507e1239,0xe3b1,0x4c91,{0x9e,0x19,0x0d,0xa8,0x6c,0xf2,0x39,0x71}};
static cfg_int cfg_meter_delay({0x9759d7c2,0xaad8,0x4ce0,{0x9a,0x73,0x04,0x6b,0x7a,0xf8,0xe2,0x61}},0);
class cmx_meter_transport : public play_callback_static {
public:
 unsigned get_flags() override {return flag_on_playback_starting|flag_on_playback_stop|flag_on_playback_pause;}
 void on_playback_starting(play_control::t_track_command,bool paused) override {
  cmx::meterClock.set(true,paused);
  {std::lock_guard<std::mutex> l(cmx::analysisMutex);cmx::analysisFrames.clear();cmx::latestAnalysis={};++cmx::meterEpoch;}
  cmx::clearInstrumentMeters();
 }
 void on_playback_stop(play_control::t_stop_reason) override {cmx::meterClock.set(false,false);}
 void on_playback_pause(bool paused) override {cmx::meterClock.set(true,paused);}
 void on_playback_new_track(metadb_handle_ptr) override {}
 void on_playback_seek(double) override {}
 void on_playback_edited(metadb_handle_ptr) override {}
 void on_playback_dynamic_info(const file_info&) override {}
 void on_playback_dynamic_info_track(const file_info&) override {}
 void on_playback_time(double) override {}
 void on_volume_change(float) override {}
};
static play_callback_static_factory_t<cmx_meter_transport> cmx_meter_transport_factory;
static void sync_meter_delay(HWND w,int ms){ms=int(std::round(std::clamp(ms,-6000,6000)/50.))*50;cmx::meterDelayMs.store(ms);SendDlgItemMessageW(w,2110,TBM_SETPOS,TRUE,(ms+6000)/50);wchar_t t[48];swprintf_s(t,48,L"%+d ms",ms);SetDlgItemTextW(w,2111,t);}
DECLARE_COMPONENT_VERSION("Channel Mixer Extended", "1.0",
    "A spatial audio DSP for foobar2000 that expands stereo and quadraphonic recordings into 5.1 and 5.1.4 surround sound.\n\n"
    "Matrix, Spectral FFT and Hybrid (default) engines offer configurable spatial extraction, channel routing and height channels. The optional experimental Neural engine uses Demucs for instrument separation and quad vocal center extraction. Includes an interactive Spatial Mixer, playback-synchronized meters, live preview and JSON presets.\n\n"
    "Project initiated, directed and tested by Ed Delgado.\n"
    "Special thanks to Skipyrich, original author of Channel Mixer (foo_channel_mixer) and Matrix Mixer (foo_dsp_mm), and their contributors. The functionality and concepts of these components inspired this project.\n"
    "Developed with the assistance of OpenAI ChatGPT (design, implementation, debugging and refinement).\n\n"
    "VERSION HISTORY (development milestones)\n"
    "0.1 - 2026-12-07 - Initial Matrix engine.\n"
    "0.2 - 2026-12-07 - Advanced spatial extraction and height channels.\n"
    "0.3 - 2026-12-07 to 2026-12-08 - FFT and Hybrid engines.\n"
    "0.4 - 2026-12-08 to 2026-12-09 - Spatial Mixer and meters.\n"
    "0.5 - 2026-12-09 - Neural engine and Direct/FX instrument mixing.\n"
    "0.6 - 2026-12-09 - Reference Standard, seek recovery and meter synchronization.\n"
    "0.8 - 2026-12-09 - Neural Quad Enhancement.\n"
    "0.9.1-0.9.3 - 2026-12-09 - Presets, Hybrid default and code cleanup.\n"
    "0.9.4a-0.9.4c - 2026-12-09 - Neural diagnostics and x86 release preparation.\n"
    "1.0-rc1 - 2026-12-09 - First x86 release candidate.\n"
    "1.0 - 2026-12-10 - First Windows x86 version, based on the validated release candidate.");
VALIDATE_COMPONENT_FILENAME("foo_channel_mixer_ex.dll");
FOOBAR2000_IMPLEMENT_CFG_VAR_DOWNGRADE;
struct Field { double cmx::Settings::* member; int lo,hi,scale; };
static constexpr Field fields[] = {
 {&cmx::Settings::width,0,200,100},
 {&cmx::Settings::front,0,150,100},
 {&cmx::Settings::center,0,150,100},
 {&cmx::Settings::centerRemoval,0,100,100},
 {&cmx::Settings::rear,0,150,100},
 {&cmx::Settings::frontInRear,0,100,100},
 {&cmx::Settings::rearInFront,0,100,100},
 {&cmx::Settings::rearWidth,0,200,100},
 {&cmx::Settings::rearSeparation,0,100,100},
 {&cmx::Settings::selectivity,0,100,100},
 {&cmx::Settings::rearBass,0,100,100},
 {&cmx::Settings::rearBassHz,20,500,1},
 {&cmx::Settings::headroomDb,-30,0,1},
 {&cmx::Settings::cutoff,20,250,1},
 {&cmx::Settings::subGainDb,-30,12,1},
 {&cmx::Settings::band0,0,100,100},
 {&cmx::Settings::band1,0,100,100},
 {&cmx::Settings::band2,0,100,100},
 {&cmx::Settings::band3,0,100,100},
 {&cmx::Settings::band4,0,100,100},
 {&cmx::Settings::band5,0,100,100},
 {&cmx::Settings::trimFL,-30,12,1},
 {&cmx::Settings::trimFR,-30,12,1},
 {&cmx::Settings::trimC,-30,12,1},
 {&cmx::Settings::trimLFE,-30,12,1},
 {&cmx::Settings::trimSL,-30,12,1},
 {&cmx::Settings::trimSR,-30,12,1},
 {&cmx::Settings::remove0,0,100,100},
 {&cmx::Settings::remove1,0,100,100},
 {&cmx::Settings::remove2,0,100,100},
 {&cmx::Settings::remove3,0,100,100},
 {&cmx::Settings::remove4,0,100,100},
 {&cmx::Settings::remove5,0,100,100},
 {&cmx::Settings::steer0,0,100,100},
 {&cmx::Settings::steer1,0,100,100},
 {&cmx::Settings::steer2,0,100,100},
 {&cmx::Settings::steer3,0,100,100},
 {&cmx::Settings::steer4,0,100,100},
 {&cmx::Settings::steer5,0,100,100},
 {&cmx::Settings::decorrelation,0,100,100},
 {&cmx::Settings::ambience,0,100,100},
 {&cmx::Settings::transient,0,100,100},
 {&cmx::Settings::trimTFL,-30,12,1},
 {&cmx::Settings::trimTFR,-30,12,1},
 {&cmx::Settings::trimTRL,-30,12,1},
 {&cmx::Settings::trimTRR,-30,12,1},
 {&cmx::Settings::trimBL,-30,12,1},
 {&cmx::Settings::trimBR,-30,12,1},
 {&cmx::Settings::heightFront,0,100,100},
 {&cmx::Settings::heightRear,0,100,100},
 {&cmx::Settings::hExtract,0,100,100},
 {&cmx::Settings::hRemoval,0,100,100},
 {&cmx::Settings::hWidth,0,200,100},
 {&cmx::Settings::hSeparation,0,100,100},
 {&cmx::Settings::hDecorrelation,0,100,100},
 {&cmx::Settings::hAmbience,0,100,100},
 {&cmx::Settings::hTransient,0,100,100},
 {&cmx::Settings::hHP,20,1000,1},
 {&cmx::Settings::hLP,1000,20000,1},
 {&cmx::Settings::hBalance,-100,100,100},
 {&cmx::Settings::hBand0,0,100,100},
 {&cmx::Settings::hBand1,0,100,100},
 {&cmx::Settings::hBand2,0,100,100},
 {&cmx::Settings::hBand3,0,100,100},
 {&cmx::Settings::hBand4,0,100,100},
 {&cmx::Settings::hBand5,0,100,100},
 {&cmx::Settings::spSize,0,3,1},
 {&cmx::Settings::spCenter,0,100,100},
 {&cmx::Settings::spRear,0,100,100},
 {&cmx::Settings::spTopFront,0,100,100},
 {&cmx::Settings::spTopRear,0,100,100},
 {&cmx::Settings::spDirect,0,100,100},
 {&cmx::Settings::spSmooth,0,100,100},
 {&cmx::Settings::hyCenter,0,100,100},
 {&cmx::Settings::hyRear,0,100,100},
 {&cmx::Settings::hyFront,0,100,100},
 {&cmx::Settings::hyTopRear,0,100,100},
 {&cmx::Settings::residualFront,0,100,100},
 {&cmx::Settings::residualRear,0,100,100},
 {&cmx::Settings::residualGuard,0,100,100},
 {&cmx::Settings::limitCeiling,-60,0,10},
 {&cmx::Settings::limitRelease,20,500,1},
 {&cmx::Settings::vocalMethod,0,2,1},
 {&cmx::Settings::vocalFFT,0,3,1},
 {&cmx::Settings::vocalLead,0,100,100},
 {&cmx::Settings::vocalExtract,0,100,100},
 {&cmx::Settings::vocalProtect,0,100,100},
 {&cmx::Settings::vocalRemove,0,100,100},
 {&cmx::Settings::vocalSurround,0,100,100},
 {&cmx::Settings::vocalTopFront,0,100,100},
 {&cmx::Settings::vocalTopRear,0,100,100},
 {&cmx::Settings::vocalAmbience,0,100,100},
 {&cmx::Settings::vocalWidth,0,200,100},




 };
static_assert(fields[12].member==&cmx::Settings::headroomDb);
static constexpr bool cmx::Settings::* flags[] = {&cmx::Settings::adaptive,&cmx::Settings::invertRear,&cmx::Settings::sub,&cmx::Settings::redirect};
static void save(const cmx::Settings& s,dsp_preset& out){
 dsp_preset_builder b; b << uint32_t(22); for(auto f:fields)b << float(s.*(f.member)); for(auto f:flags)b << uint32_t(s.*f); b << uint32_t(s.slope); b << uint32_t(s.quad) << uint32_t(s.multiband) << uint32_t(s.soloMask) << uint32_t(s.muteMask) << uint32_t(s.delta); b << uint32_t(s.heights) << uint32_t(s.heightAdvanced) << uint32_t(s.heightAdaptive) << uint32_t(s.heightMultiband) << uint32_t(s.heightNative) << uint32_t(s.spectral) << uint32_t(s.hybrid); b << uint32_t(s.limiter); b << uint32_t(s.quadAuto) << uint32_t(s.quadForce) << uint32_t(s.nativeLfe) << uint32_t(s.bassSources); b << uint32_t(s.neural) << uint32_t(s.neuralSix) << uint32_t(s.vocalFX); for(auto& row:s.instrumentSends)for(double x:row)b<<float(x);b<<uint32_t(s.instrumentSolo)<<uint32_t(s.instrumentMute);b<<uint32_t(s.stereoBypass)<<uint32_t(s.applyPairWidths);for(unsigned k=0;k<7;k++){auto c=cmx::getInstrumentFX(s,k);if(k!=3){b<<uint32_t(c.enabled);for(double x:c.value)b<<float(x);}for(double x:c.extra)b<<float(x);b<<uint32_t(c.delta);}for(double x:s.groupGain)b<<float(x);for(unsigned k=0;k<7;k++){b<<uint32_t(s.dualBus[k])<<float(s.fxSubtract[k]);for(double x:s.fxSends[k])b<<float(x);}b<<uint32_t(s.busSolo)<<uint32_t(s.busMute);for(double x:s.fxGainDb)b<<float(x);b<<uint32_t(s.channelFX);for(auto& c:s.channelFXGroupsConfig)for(double x:c)b<<float(x);b<<uint32_t(0)<<uint32_t(s.neuralQuad)<<float(s.quadVocalSubtract)<<uint32_t(s.quadFFTHeights);b.finish(mixer_guid,out);
}
static cmx::Settings load(const dsp_preset& in){
 try { cmx::Settings s; dsp_preset_parser p(in); uint32_t version; p >> version; if(version!=1&&version!=2&&version!=3&&version!=4&&version!=5&&version!=6&&version!=7&&version!=8&&version!=9&&version!=10&&version!=11&&version!=12&&version!=13&&version!=14&&version!=15&&version!=16&&version!=17&&version!=18&&version!=19&&version!=20&&version!=21&&version!=22)return {}; if(version<18){s.center=.5;s.rear=.7;s.heightFront=.25;s.heightRear=.35;} for(size_t i=0;i<(version==1?15:version==2?42:version==3?50:version==4?66:version==5?73:version==6?77:version==7?80:version<=10?82:std::size(fields));++i){auto f=fields[i];float x;p>>x;if(!std::isfinite(x)||x*f.scale<f.lo-0.001||x*f.scale>f.hi+0.001)return {};s.*(f.member)=x;} for(auto f:flags){uint32_t x;p>>x;s.*f=x!=0;}uint32_t slope;p>>slope;if(slope!=12&&slope!=24)return {};s.slope=int(slope);if(version>=2){uint32_t q,m;p>>q>>m;s.quad=q!=0;s.multiband=m!=0;uint32_t solo,mute,delta;p>>solo>>mute>>delta;s.soloMask=solo&4095;s.muteMask=mute&4095;s.delta=delta!=0;}if(version>=3){uint32_t h;p>>h;s.heights=h!=0;}if(version>=4){uint32_t a,b,c,d;p>>a>>b>>c>>d;s.heightAdvanced=a!=0;s.heightAdaptive=b!=0;s.heightMultiband=c!=0;s.heightNative=d!=0;}if(version>=5){uint32_t x;p>>x;s.spectral=x!=0;}if(version>=6){uint32_t x;p>>x;s.hybrid=x!=0;s.spectral=s.spectral||s.hybrid;}if(version>=8){uint32_t x;p>>x;s.limiter=x!=0;}if(version>=9){uint32_t a,b,c,d;p>>a>>b>>c>>d;s.quadAuto=a!=0;s.quadForce=b!=0;s.nativeLfe=c!=0;s.bassSources=d&31;}if(version>=10){uint32_t n,six;p>>n>>six;s.neural=n!=0;s.neuralSix=six!=0;if(s.neural)s.spectral=s.hybrid=false;}if(version>=11){uint32_t x;p>>x;s.vocalFX=x!=0;s.vocalMethod=std::round(s.vocalMethod);s.vocalFFT=std::round(s.vocalFFT);}if(version>=12){for(auto& row:s.instrumentSends)for(auto& x:row){float v;p>>v;if(!std::isfinite(v)||v<0||v>2)return {};x=v;}uint32_t a,b;p>>a>>b;s.instrumentSolo=a&127;s.instrumentMute=b&127;}if(version>=13){uint32_t a,b;p>>a>>b;s.stereoBypass=a!=0;s.applyPairWidths=b!=0;}if(version>=14){for(unsigned k=0;k<7;k++){auto c=cmx::getInstrumentFX(s,k);if(k!=3){uint32_t e;p>>e;if(e>1)return {};c.enabled=e!=0;for(auto& x:c.value){float v;p>>v;x=v;}}for(auto& x:c.extra){float v;p>>v;x=v;}uint32_t d;p>>d;if(d>1)return {};c.delta=d!=0;if(!cmx::validInstrumentFX(c))return {};cmx::setInstrumentFX(s,k,c);}}if(version>=15){for(auto& x:s.groupGain){float v;p>>v;if(!std::isfinite(v)||v<0||v>2)return {};x=std::round(double(v)*100)/100;}}if(version>=16){for(unsigned k=0;k<7;k++){uint32_t d;float sub;p>>d>>sub;if(d>1||!std::isfinite(sub)||sub<0||sub>1)return {};s.dualBus[k]=d!=0;s.fxSubtract[k]=sub;for(auto& x:s.fxSends[k]){float v;p>>v;if(!std::isfinite(v)||v<0||v>2)return {};x=v;}}uint32_t a,b;p>>a>>b;if(a>16383||b>16383)return {};s.busSolo=a;s.busMute=b;}else cmx::initLegacyBusSends(s);if(version>=17)for(auto& x:s.fxGainDb){float v;p>>v;if(!cmx::validFXGain(v))return {};x=v;}if(version<18)cmx::migrateLegacyGroupGains(s);else if(!cmx::hasUnityGroupBase(s))return {};if(version>=19){uint32_t e;p>>e;if(e>1)return {};s.channelFX=e!=0;for(unsigned k=0;k<5;k++){for(auto& x:s.channelFXGroupsConfig[k]){float v;p>>v;x=v;}if(!cmx::validChannelFX(s.channelFXGroupsConfig[k],k))return {};}}else cmx::seedChannelFX(s);if(version>=20){uint32_t x;p>>x;if(!cmxbridge::validLegacyStreamProfile(x))return {};}if(version==21){uint32_t a,b,c;p>>a>>b>>c;if(a>1||b>1||c>1)return {};s.neuralQuad=a!=0;s.quadVocalSubtract=double(b);s.quadFFTHeights=c!=0;}else if(version>=22){uint32_t a,c;float b;p>>a>>b>>c;if(a>1||c>1||!std::isfinite(b)||b<0||b>1)return {};s.neuralQuad=a!=0;s.quadVocalSubtract=double(b);s.quadFFTHeights=c!=0;}return s;}catch(...){return {};}
}
// UI is main-thread only; the host owns DSP instances and preset changes.
struct DialogData {
 cmx::Settings s;
 dsp_preset_edit_callback* cb;
 dsp_preset_impl initial, last;
 bool updating=false, preview=true, published=false, pending=false;
 int page=14; unsigned fxStem=3,channelGroup=0;
 HWND floatingHud=nullptr; HWND tooltip=nullptr;
};
static constexpr int pages[]={0,4,4,0,4,1,1,1,1,0,1,1,4,2,4,5,5,5,5,5,5,4,4,4,4,4,4,5,5,5,5,5,5,6,6,6,6,6,6,6,6,6,8,8,8,8,8,8,8,8,9,9,9,9,9,9,9,9,9,9,10,10,10,10,10,10,11,11,11,11,11,11,11,12,12,12,12,13,13,13,14,14,15,15,15,15,15,15,15,15,15,15,15};
static_assert(std::size(pages)==std::size(fields));
static constexpr int flagPages[]={0,1,2,2,2,3,5};
// Reset ownership follows the visible tabs, not the legacy field layout.
static int resetPage(size_t i){return (cmx::isGroupField(i)||(i>=21&&i<=26)||(i>=42&&i<=47))?14:pages[i];}
static void reset_tab(cmx::Settings& s,int tab){
 const cmx::Settings def{};
 if(tab==16){auto layout=cmx::factoryLayout(s.heights?10:6,s);s.channelFXGroupsConfig=layout.channelFXGroupsConfig;return;}
 if(tab==2&&s.neural){s.cutoff=def.cutoff;s.sub=def.sub;s.slope=def.slope;return;}
 for(size_t i=0;i<std::size(fields);++i)if(resetPage(i)==tab&&!cmx::isGroupField(i))s.*(fields[i].member)=def.*(fields[i].member);
 for(size_t i=0;i<std::size(flags);++i)if(flagPages[i]==tab)s.*flags[i]=def.*flags[i];
 switch(tab){
 case 2:s.slope=def.slope;s.bassSources=def.bassSources;break;
 case 3:s.neuralQuad=def.neuralQuad;s.quadVocalSubtract=def.quadVocalSubtract;s.quadFFTHeights=def.quadFFTHeights;s.quad=def.quad;s.quadAuto=def.quadAuto;s.quadForce=def.quadForce;s.nativeLfe=def.nativeLfe;s.heightNative=def.heightNative;break;
 case 5:s.multiband=def.multiband;break;
 case 8:s.heights=def.heights;break;
 case 9:s.heightAdvanced=def.heightAdvanced;s.heightAdaptive=def.heightAdaptive;break;
 case 10:s.heightMultiband=def.heightMultiband;break;
 case 12:{auto engine=cmx::factoryEngineDefaults();s.spectral=engine.spectral;s.hybrid=engine.hybrid;}s.neural=def.neural;s.neuralSix=def.neuralSix;s.stereoBypass=def.stereoBypass;s.applyPairWidths=def.applyPairWidths;break;
 case 15:s.vocalFX=def.vocalFX;s.instrumentFX=def.instrumentFX;s.fxSubtract={};s.fxGainDb={};break;
 case 14:cmx::resetGroupLevels(s);s.instrumentSends=def.instrumentSends;s.instrumentSolo=s.instrumentMute=s.busSolo=s.busMute=0;s.fxSends=cmx::defaultFXSends;s.soloMask=def.soloMask;s.muteMask=def.muteMask;s.delta=def.delta;s.limiter=def.limiter;break;
 }
}

static void publish(DialogData& d,const dsp_preset& out){if(d.last==out)return;d.cb->on_preset_changed(out);d.last=out;d.published=true;}
static void send_preset(DialogData& d,const cmx::Settings& s){dsp_preset_impl out;save(s,out);publish(d,out);}
static void restore_original(DialogData& d){publish(d,d.initial);}
static int val(const cmx::Settings& s,size_t i){auto f=fields[i];return int(std::lround(s.*(f.member)*f.scale));}
static void select_engine(HWND w,int selected){for(int id:{2000,2001,2002,2005})CheckDlgButton(w,id,id==selected?BST_CHECKED:BST_UNCHECKED);}
static void neural_ui_status(HWND w){wchar_t buf[256];swprintf_s(buf,256,L"%s | Inference: %u ms | Buffered: %u ms",cmx::neuralStatusText(),cmx::neuralInferenceMs.load(),cmx::neuralBufferedMs.load());SetDlgItemTextW(w,2302,buf);}
// UI-only diagnostic state. A manually started child is independent of audio processing.
struct NeuralDiagnosticRun {
 HANDLE process=nullptr;
 std::filesystem::path root;
 DWORD exitCode=DWORD(-1);
 bool finished=false;
 ~NeuralDiagnosticRun(){if(process)CloseHandle(process);}
 void poll(){
  if(!process||WaitForSingleObject(process,0)!=WAIT_OBJECT_0)return;
  exitCode=DWORD(-1);GetExitCodeProcess(process,&exitCode);
  CloseHandle(process);process=nullptr;finished=true;
 }
};
static NeuralDiagnosticRun neuralDiagnostic;
static bool has_neural_diagnostic(const cmx::NeuralInstallation& install){
 if(install.status!=cmx::NeuralAvailability::detected)return false;
 std::error_code ec;
 return std::filesystem::is_regular_file(install.root/L"diagnose.py",ec)&&!ec;
}
// File detection and zero-time process polling only; never starts Python or CUDA.
static void refresh_neural_availability(HWND w){
 cmx::NeuralInstallation install{cmx::NeuralAvailability::inaccessibleFiles,{}};
 try{install=cmx::registeredNeuralInstallation();}catch(...){ }
 neuralDiagnostic.poll();
 const bool detected=install.status==cmx::NeuralAvailability::detected;
 const bool testable=has_neural_diagnostic(install);
 SetDlgItemTextW(w,2311,cmx::neuralAvailabilityText(install.status));
 const wchar_t* detail=cmx::neuralAvailabilityDetail(install.status);
 if(neuralDiagnostic.process)detail=L"Diagnostic console running. Close it after reviewing the result.";
 else if(testable&&neuralDiagnostic.finished&&neuralDiagnostic.root==install.root)
  detail=neuralDiagnostic.exitCode==0?L"Last manual CUDA / 4- and 6-stem test passed (this session). See diagnostic.json.":L"Last manual test failed or was interrupted. Review the diagnostic console.";
 else if(testable)detail=L"Files detected. Test connection checks CUDA and both models; playback must be stopped.";
 else if(detected)detail=L"Legacy Worker detected. See Get extension for diagnostic availability.";
 else detail=L"Optional Worker not detected. See Get extension for requirements and availability.";
 SetDlgItemTextW(w,2312,detail);
 EnableWindow(GetDlgItem(w,2315),testable&&!neuralDiagnostic.process);
}
static void open_neural_downloads(HWND w){
 auto result=ShellExecuteW(w,L"open",L"https://github.com/Ed-hdg/foobar_channel_mixer_ex#optional-neural-worker",nullptr,nullptr,SW_SHOWNORMAL);
 if(reinterpret_cast<INT_PTR>(result)<=32)MessageBoxW(w,L"Could not open the Neural Extension information page.",L"Neural Extension",MB_OK|MB_ICONERROR);
}
static void start_neural_diagnostic(HWND w, bool neuralSelected){
 neuralDiagnostic.poll();
 if(neuralDiagnostic.process)return;
 try{
  auto install=cmx::registeredNeuralInstallation();
  if(!has_neural_diagnostic(install)){refresh_neural_availability(w);return;}
  static_api_ptr_t<play_control> playback;
  if(neuralSelected||playback->is_playing()){
   MessageBoxW(w,L"Stop playback, select Hybrid and apply the settings before running the CUDA diagnostic.",L"Neural Extension",MB_OK|MB_ICONINFORMATION);return;
  }
  if(MessageBoxW(w,L"Run both Demucs models in a separate diagnostic console? This uses the GPU and may download model weights. Stop playback and ensure Neural is inactive before continuing.",L"Neural Extension",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;
  auto python=install.root/L".venv"/L"Scripts"/L"python.exe";
  auto quote=[](const std::filesystem::path& p){return L"\""+p.wstring()+L"\"";};
  // Explicit Python executable, no cmd.exe, no shell interpretation of path characters.
  // Keep the console visible until the user acknowledges the diagnostic result.
  std::wstring cmd=quote(python)+L" -c \"import subprocess,sys; rc=subprocess.call([sys.executable,*sys.argv[1:]]); print('Diagnostic exit code:',rc,flush=True); input('Press Enter to close...'); sys.exit(rc)\" "+quote(install.root/L"diagnose.py")+L" --report "+quote(install.root/L"diagnostic.json");
  STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
  // Copy state before launching so an allocation failure cannot leak the child handle.
  neuralDiagnostic.root=install.root;
  neuralDiagnostic.finished=false;
  if(!CreateProcessW(python.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NEW_CONSOLE,nullptr,install.root.c_str(),&si,&pi)){
   MessageBoxW(w,L"Could not launch the registered Python diagnostic.",L"Neural Extension",MB_OK|MB_ICONERROR);return;
  }
  CloseHandle(pi.hThread);neuralDiagnostic.process=pi.hProcess;
  refresh_neural_availability(w);
 }catch(...){MessageBoxW(w,L"Could not start the Neural diagnostic. Check the registered extension.",L"Neural Extension",MB_OK|MB_ICONERROR);}
}
static constexpr int fxExtraScale[]={100,1,1,100,100};
static constexpr int fxExtraMaxUI[]={100,2000,20000,100,100};
static double uiField(const cmx::Settings& s,size_t i,unsigned k){if(i==87&&s.dualBus[k])return s.fxSubtract[k];return i>=82?cmx::getInstrumentFX(s,k).value[i-82]:s.*(fields[i].member);}
static void setUiField(cmx::Settings& s,size_t i,unsigned k,double x){if(cmx::isGroupField(i)&&i!=12){cmx::unityGroupBase(s);return;}if(i==87&&s.dualBus[k]){s.fxSubtract[k]=x;return;}if(i<82)s.*(fields[i].member)=x;else{auto c=cmx::getInstrumentFX(s,k);c.value[i-82]=x;cmx::setInstrumentFX(s,k,c);}}
static void syncChannel(HWND w,DialogData& d){
 CheckDlgButton(w,2701,d.s.channelFX?BST_CHECKED:BST_UNCHECKED);
 SendDlgItemMessageW(w,2700,CB_SETCURSEL,d.channelGroup,0);
 auto& c=d.s.channelFXGroupsConfig[d.channelGroup];
 for(unsigned j=0;j<7;j++){int x=int(c[j]);SendDlgItemMessageW(w,2710+j,TBM_SETPOS,TRUE,x);wchar_t t[40];if((j==1||j==2)&&x==0)swprintf_s(t,40,L"Off");else if(j>=3&&j<=5)swprintf_s(t,40,L"%+d dB",x);else if(j==1||j==2)swprintf_s(t,40,L"%d Hz",x);else swprintf_s(t,40,L"%d%%",x);SetDlgItemTextW(w,2720+j,t);bool enabled=d.s.channelFX&&(d.channelGroup!=4||(j!=0&&j!=6));for(int base:{2710,2740})EnableWindow(GetDlgItem(w,base+j),enabled);}
 EnableWindow(GetDlgItem(w,2702),d.s.channelFX);
 SetDlgItemTextW(w,2703,d.s.channelFX?L"Post-mix Direct + FX. HP / LP: 0 = bypass. Stereo width changes the whole pair.":L"Legacy routing preserved. Enable Channel FX to process the summed channels.");
}
static void syncQuadSubtract(HWND w,double value){int n=int(std::lround(value*100));SendDlgItemMessageW(w,2204,TBM_SETPOS,TRUE,n);wchar_t t[24];swprintf_s(t,24,L"%d%%",n);SetDlgItemTextW(w,2207,t);}
static void sync(HWND w,DialogData& d){
 d.updating=true;
 syncChannel(w,d);
 {int x=int(std::lround(d.s.fxGainDb[d.fxStem]*2));SendDlgItemMessageW(w,2660,TBM_SETPOS,TRUE,x);wchar_t t[32];swprintf_s(t,32,L"%+.1f dB",x/2.);SetDlgItemTextW(w,2661,t);}
 for(size_t i=0;i<std::size(fields);++i){int x=int(std::lround(uiField(d.s,i,d.fxStem)*fields[i].scale));SetDlgItemInt(w,1000+int(i),UINT(x),TRUE);SendDlgItemMessageW(w,1200+int(i),TBM_SETPOS,TRUE,x);}
 for(size_t i=0;i<std::size(flags);++i)CheckDlgButton(w,1100+int(i),d.s.*flags[i]?BST_CHECKED:BST_UNCHECKED);
 CheckDlgButton(w,1104,d.s.slope==12?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,1105,d.s.quad?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,1106,d.s.multiband?BST_CHECKED:BST_UNCHECKED);
 for(int i=0;i<6;i++){CheckDlgButton(w,1700+i,(d.s.soloMask&(1u<<i))?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,1710+i,(d.s.muteMask&(1u<<i))?BST_CHECKED:BST_UNCHECKED);}CheckDlgButton(w,1720,d.s.delta?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,1107,d.s.heights?BST_CHECKED:BST_UNCHECKED);for(int i=6;i<12;i++){CheckDlgButton(w,1900+i,(d.s.soloMask&(1u<<i))?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,1920+i,(d.s.muteMask&(1u<<i))?BST_CHECKED:BST_UNCHECKED);}CheckDlgButton(w,1108,d.s.heightAdvanced?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,1109,d.s.heightAdaptive?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,1110,d.s.heightMultiband?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,1111,d.s.heightNative?BST_CHECKED:BST_UNCHECKED);select_engine(w,d.s.neural?2005:d.s.hybrid?2002:d.s.spectral?2001:2000);CheckDlgButton(w,2301,d.s.neuralSix?BST_CHECKED:BST_UNCHECKED);{auto c=cmx::getInstrumentFX(d.s,d.fxStem);CheckDlgButton(w,2400,c.enabled?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,2602,c.delta?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,2604,d.s.dualBus[d.fxStem]?BST_CHECKED:BST_UNCHECKED);SendDlgItemMessageW(w,2600,CB_SETCURSEL,d.fxStem,0);for(int j=0;j<5;j++){int x=int(std::lround(c.extra[j]*fxExtraScale[j]));SetDlgItemInt(w,2610+j,UINT(x),FALSE);SendDlgItemMessageW(w,2650+j,TBM_SETPOS,TRUE,x);}}CheckDlgButton(w,2100,d.s.limiter?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,2200,d.s.quadAuto?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,2201,d.s.quadForce?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,2202,d.s.nativeLfe?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,2203,d.s.neuralQuad?BST_CHECKED:BST_UNCHECKED);syncQuadSubtract(w,d.s.quadVocalSubtract);CheckDlgButton(w,2205,d.s.quadFFTHeights?BST_CHECKED:BST_UNCHECKED);for(int i=0;i<5;i++)CheckDlgButton(w,2210+i,d.s.bassSources&(1u<<i)?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,2506,d.s.stereoBypass?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,2507,d.s.applyPairWidths?BST_CHECKED:BST_UNCHECKED);d.updating=false;
}
static bool visibleTab(const cmx::Settings& s,int p){
 if(p==4||p==7)return false;
 if(s.neural)return p==12||p==3||p==14||p==15||p==16||p==2;
 if(p==15||p==16)return false;
 if((p==11||p==13)&&!s.spectral)return false;
 return p>=0&&p<16;
}
static void arrangeTabs(HWND w,DialogData& d){
 if(!visibleTab(d.s,d.page))d.page=14;
 const int order[]={12,3,14,15,16,2,0,1,5,6,8,9,10,11,13};
 const int widths[]={49,40,75,70,65,58,51,54,48,46,45,53,53,45,50};
 for(int p=0;p<17;p++)ShowWindow(GetDlgItem(w,1500+p),SW_HIDE);
 int x=5;for(unsigned i=0;i<std::size(order);i++){int p=order[i];if(!visibleTab(d.s,p))continue;RECT r{x,8,x+widths[i],27};MapDialogRect(w,&r);HWND h=GetDlgItem(w,1500+p);SetWindowPos(h,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);CheckDlgButton(w,1500+p,p==d.page?BST_CHECKED:BST_UNCHECKED);x+=widths[i]+1;}
}
static void page(HWND w,DialogData& d){
 arrangeTabs(w,d);
 // Hide overlapping controls before exposing a different page. In particular,
 // a GROUPBOX does not paint its whole interior and can retain HUD pixels.
 HWND hud=GetDlgItem(w,2101);
 const bool showHud=d.page==14&&!d.floatingHud;
 for(int id:{2500,2502,2503,2504,2505,2506,2507,2508,2510,1602,1607,1606,2301,2302,2303,2304,2305,2306,2307,2310,2311,2312,2313,2314,2315})ShowWindow(GetDlgItem(w,id),SW_HIDE);
 if(!showHud&&hud&&(GetWindowLongPtrW(hud,GWL_STYLE)&WS_VISIBLE)){
  ShowWindow(hud,SW_HIDE);
  // Erase the exposed parent while the incoming group box is still hidden.
  RedrawWindow(w,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);
 }

 for(int i=0;i<int(std::size(fields));++i)for(int base:{1000,1200,1300,1400})ShowWindow(GetDlgItem(w,base+i),pages[i]==d.page&&!cmx::isGroupField(i)&&(pages[i]!=12||d.s.hybrid)&&!(i>=21&&i<=26)&&!(i>=42&&i<=47)?SW_SHOW:SW_HIDE);
 for(int i=0;i<7;++i)ShowWindow(GetDlgItem(w,1100+i),flagPages[i]==d.page?SW_SHOW:SW_HIDE);
 ShowWindow(GetDlgItem(w,1507),SW_HIDE);for(int i=0;i<16;++i)CheckDlgButton(w,1500+i,i==d.page?BST_CHECKED:BST_UNCHECKED);
 for(int i=0;i<6;i++)for(int base:{1700,1710,1730})ShowWindow(GetDlgItem(w,base+i),SW_HIDE);
 for(int id:{1108,1109,1110,1111})ShowWindow(GetDlgItem(w,id),d.page==(id==1110?10:id==1111?3:9)?SW_SHOW:SW_HIDE);
 for(int id:{2000,2001,2002,2005})ShowWindow(GetDlgItem(w,id),d.page==12?SW_SHOW:SW_HIDE);
 ShowWindow(GetDlgItem(w,2003),d.page==12&&d.s.hybrid?SW_SHOW:SW_HIDE);
 if(d.page==12&&d.s.neural){for(int id:{2301,2302,2303,2304,2305,2306,2307})ShowWindow(GetDlgItem(w,id),SW_SHOW);neural_ui_status(w);}
 ShowWindow(GetDlgItem(w,2400),d.page==15?SW_SHOW:SW_HIDE);
 ShowWindow(GetDlgItem(w,2401),d.page==15?SW_SHOW:SW_HIDE);
 for(int id:{2600,2601,2602,2603,2604,2610,2611,2612,2613,2614,2620,2621,2622,2623,2624,2630,2631,2632,2633,2634,2640,2650,2651,2652,2653,2654,2660,2661,2662,2663})ShowWindow(GetDlgItem(w,id),d.page==15?SW_SHOW:SW_HIDE);
 if(d.page==15){bool dual=d.s.dualBus[d.fxStem];for(int i:{84,88,89,90,91})for(int base:{1000,1200,1300,1400})ShowWindow(GetDlgItem(w,base+i),dual?SW_HIDE:SW_SHOW);for(int id:{2602,2613,2623,2633,2653})ShowWindow(GetDlgItem(w,id),dual?SW_HIDE:SW_SHOW);SetDlgItemTextW(w,1387,dual?L"Subtract extraction (%)":L"Front lateral removal (%)");SetDlgItemTextW(w,2401,dual?L"Dual bus: route Direct / Extracted FX in Instrument Spatial Mixer.":L"Legacy routing. Enable Dual bus for independent extraction sends.");}
 EnableWindow(GetDlgItem(w,1720),!d.s.neural);
 ShowWindow(GetDlgItem(w,1107),(d.page==8||d.page==16)?SW_SHOW:SW_HIDE);for(int i=6;i<12;i++)for(int base:{1900,1920,1940})ShowWindow(GetDlgItem(w,base+i),SW_HIDE);
 for(int id:{2100,2102,2103})ShowWindow(GetDlgItem(w,id),d.page==14?SW_SHOW:SW_HIDE);
 for(int id:{1511,1513})EnableWindow(GetDlgItem(w,id),d.s.spectral);
 ShowWindow(GetDlgItem(w,2004),d.page==13?SW_SHOW:SW_HIDE);
 for(int i=77;i<80;i++)for(int base:{1000,1200,1400})EnableWindow(GetDlgItem(w,base+i),d.s.spectral);
 ShowWindow(GetDlgItem(w,1720),d.page==14?SW_SHOW:SW_HIDE);
 for(int i=2200;i<=2202;i++)ShowWindow(GetDlgItem(w,i),d.page==3?SW_SHOW:SW_HIDE);for(int i=2210;i<2215;i++)ShowWindow(GetDlgItem(w,i),d.page==2?SW_SHOW:SW_HIDE);
 for(int i=0;i<9;i++)ShowWindow(GetDlgItem(w,1800+i),i>=2&&(i<4?5:i<6?6:i<8?3:7)==d.page?SW_SHOW:SW_HIDE);
 // Complete background repaint before showing transparent group labels.
 if(d.page==12){
  RedrawWindow(w,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);
  for(int id:{1606,1607,1602,2500,2502,2503,2504,2505,2506,2507,2508,2510,2310,2311,2312,2313,2314,2315})ShowWindow(GetDlgItem(w,id),SW_SHOW);
  refresh_neural_availability(w);
 }
 // Reposition native bass sources below the Input controls in Neural mode.
 {const int xs[]={8,85,162,239,336},ws[]={75,75,75,95,95};for(int j=0;j<5;j++){RECT r{xs[j],d.s.neural?247:155,xs[j]+ws[j],d.s.neural?262:170};MapDialogRect(w,&r);SetWindowPos(GetDlgItem(w,2210+j),nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);}}
 ShowWindow(GetDlgItem(w,2707),d.s.neural&&d.page==3?SW_SHOW:SW_HIDE);
 for(int id:{2203,2204,2205,2206,2207,2208})ShowWindow(GetDlgItem(w,id),d.s.neural&&d.page==3?SW_SHOW:SW_HIDE);
 for(int id:{2204,2205,2206,2207,2208})EnableWindow(GetDlgItem(w,id),d.s.neuralQuad&&d.s.quad&&!d.s.stereoBypass);
 // Neural stereo only: conventional controls retained on disk for native/other engines.
 if(d.s.neural){ShowWindow(GetDlgItem(w,1103),SW_HIDE);for(int i=2210;i<2215;i++)ShowWindow(GetDlgItem(w,i),d.page==3?SW_SHOW:SW_HIDE);}
 for(int id:{2700,2701,2702,2703,2704,2705,2706})ShowWindow(GetDlgItem(w,id),d.page==16?SW_SHOW:SW_HIDE);
 for(int j=0;j<7;j++)for(int base:{2710,2720,2730,2740})ShowWindow(GetDlgItem(w,base+j),d.page==16?SW_SHOW:SW_HIDE);
 if(d.page==16)syncChannel(w,d);
 for(int id:{2110,2111,2112})ShowWindow(GetDlgItem(w,id),d.page==14?SW_SHOW:SW_HIDE);
 if(d.page==12&&((d.s.neural&&d.s.channelFX)||(!d.s.neural&&!d.s.spectral)))ShowWindow(GetDlgItem(w,2507),SW_HIDE);
 if(d.page==12)SetDlgItemTextW(w,2507,d.s.neural?L"Legacy direct pair widths":L"Extra pair widths (FFT)");
 if(showHud)ShowWindow(hud,SW_SHOW);
 RedrawWindow(w,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);

}
static void queue(HWND w,DialogData& d){if(d.preview){if(!d.pending){d.pending=SetTimer(w,1,70,nullptr)!=0;}}}
static bool read_edits(HWND w,DialogData& d,bool warn){
 auto s=d.s;
 for(size_t i=0;i<std::size(fields);++i){auto f=fields[i];BOOL ok=FALSE;int x=int(GetDlgItemInt(w,1000+int(i),&ok,TRUE));if(!ok||x<f.lo||x>f.hi){if(warn){d.page=resetPage(i);page(w,d);MessageBoxW(w,L"Invalid value. Check the slider range.",L"Channel Mixer Extended",MB_OK|MB_ICONWARNING);SetFocus(GetDlgItem(w,1000+int(i)));}return false;}setUiField(s,i,d.fxStem,double(x)/f.scale);}
 for(size_t i=0;i<std::size(flags);++i)s.*flags[i]=IsDlgButtonChecked(w,1100+int(i))==BST_CHECKED;s.slope=IsDlgButtonChecked(w,1104)==BST_CHECKED?12:24;s.quad=IsDlgButtonChecked(w,1105)==BST_CHECKED;s.multiband=IsDlgButtonChecked(w,1106)==BST_CHECKED;
 s.soloMask=s.muteMask=0;for(int i=0;i<6;i++){if(IsDlgButtonChecked(w,1700+i)==BST_CHECKED)s.soloMask|=1u<<i;if(IsDlgButtonChecked(w,1710+i)==BST_CHECKED)s.muteMask|=1u<<i;}for(int i=6;i<12;i++){if(IsDlgButtonChecked(w,1900+i)==BST_CHECKED)s.soloMask|=1u<<i;if(IsDlgButtonChecked(w,1920+i)==BST_CHECKED)s.muteMask|=1u<<i;}s.heights=IsDlgButtonChecked(w,1107)==BST_CHECKED;s.delta=IsDlgButtonChecked(w,1720)==BST_CHECKED;s.heightAdvanced=IsDlgButtonChecked(w,1108)==BST_CHECKED;s.heightAdaptive=IsDlgButtonChecked(w,1109)==BST_CHECKED;s.heightMultiband=IsDlgButtonChecked(w,1110)==BST_CHECKED;s.heightNative=IsDlgButtonChecked(w,1111)==BST_CHECKED;s.hybrid=IsDlgButtonChecked(w,2002)==BST_CHECKED;s.spectral=s.hybrid||IsDlgButtonChecked(w,2001)==BST_CHECKED;s.neural=IsDlgButtonChecked(w,2005)==BST_CHECKED;s.neuralSix=IsDlgButtonChecked(w,2301)==BST_CHECKED;{auto c=cmx::getInstrumentFX(s,d.fxStem);c.enabled=IsDlgButtonChecked(w,2400)==BST_CHECKED;c.delta=IsDlgButtonChecked(w,2602)==BST_CHECKED;for(int j=0;j<5;j++){BOOL ok=FALSE;auto x=GetDlgItemInt(w,2610+j,&ok,FALSE);if(!ok||x>unsigned(fxExtraMaxUI[j])){if(warn){d.page=15;page(w,d);MessageBoxW(w,L"Invalid Instrument FX value.",L"Channel Mixer Extended",MB_OK|MB_ICONWARNING);SetFocus(GetDlgItem(w,2610+j));}return false;}c.extra[j]=double(x)/fxExtraScale[j];}cmx::setInstrumentFX(s,d.fxStem,c);}if(s.neural)s.spectral=s.hybrid=false;s.limiter=IsDlgButtonChecked(w,2100)==BST_CHECKED;s.quadAuto=IsDlgButtonChecked(w,2200)==BST_CHECKED;s.quadForce=IsDlgButtonChecked(w,2201)==BST_CHECKED;s.nativeLfe=IsDlgButtonChecked(w,2202)==BST_CHECKED;s.neuralQuad=IsDlgButtonChecked(w,2203)==BST_CHECKED;s.quadVocalSubtract=double(SendDlgItemMessageW(w,2204,TBM_GETPOS,0,0))/100.;s.quadFFTHeights=IsDlgButtonChecked(w,2205)==BST_CHECKED;s.bassSources=0;for(int i=0;i<5;i++)if(IsDlgButtonChecked(w,2210+i)==BST_CHECKED)s.bassSources|=1u<<i;s.stereoBypass=IsDlgButtonChecked(w,2506)==BST_CHECKED;s.applyPairWidths=IsDlgButtonChecked(w,2507)==BST_CHECKED;d.s=s;return true;
}
static void installTips(HWND w,DialogData& d){
 d.tooltip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,w,nullptr,core_api::get_my_instance(),nullptr);if(!d.tooltip)return;
 SendMessageW(d.tooltip,TTM_SETMAXTIPWIDTH,0,480);SendMessageW(d.tooltip,TTM_SETDELAYTIME,TTDT_AUTOPOP,20000);
 // The text is backed by static literals for the entire lifetime of the tooltip.
 auto add=[&](int id,const wchar_t* text){HWND child=GetDlgItem(w,id);if(!child)return;wchar_t cls[32]{};GetClassNameW(child,cls,32);if(lstrcmpiW(cls,L"Static")==0)SetWindowLongPtrW(child,GWL_STYLE,GetWindowLongPtrW(child,GWL_STYLE)|SS_NOTIFY);TOOLINFOW ti{};ti.cbSize=sizeof(ti);ti.uFlags=TTF_IDISHWND|TTF_SUBCLASS;ti.hwnd=w;ti.uId=reinterpret_cast<UINT_PTR>(child);ti.lpszText=const_cast<wchar_t*>(text);SendMessageW(d.tooltip,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&ti));};
 static constexpr const wchar_t* desc[]={
  L"0% convierte L/R en mono; 100% conserva la apertura; mas de 100% amplifica la diferencia L-R y puede exagerar la fase. En FFT afecta al par de entrada.",
  L"Nivel del par frontal. Se controla en Spatial Mixer; 100% no aplica ganancia adicional.",
  L"Nivel del central extraido. Bajalo si las voces o instrumentos centrados dominan la mezcla.",
  L"Resta de FL/FR el contenido comun extraido hacia C. 0% conserva el frente; valores altos pueden debilitar voces e instrumentos mono.",
  L"Nivel de los surrounds. Se controla en Spatial Mixer; 100% conserva el nivel generado.",
  L"Copia una parte de cada frontal a su surround correspondiente. Aumentalo para llevar instrumentos directos atras; 0% evita esta copia adicional.",
  L"Resta parte de L-R de los frontales, estrechando la imagen frontal. Aumentalo para separar mas el frente de los surrounds.",
  L"0% hace iguales ambos surrounds; 100% conserva su anchura; valores altos refuerzan sus diferencias laterales.",
  L"Matrix: 0% favorece la diferencia L-R; 100% usa directamente L y R en los surrounds. Mas valor puede llevar voces centradas atras.",
  L"Matrix con Adaptive center: aumenta el rechazo de sonidos desiguales o fuera de fase entre L/R. Reduce instrumentos laterales que se filtran al central.",
  L"Matrix: anade graves filtrados de cada frontal a su surround. Subelo si los traseros quedan delgados; 0% no agrega graves.",
  L"Limita hasta que frecuencia se copian graves a surrounds. Subelo para incluir mas bajo medio; solo actua con Rear bass > 0.",
  L"Atenua la mezcla para dejar margen al sumar canales. -6 dB reduce la amplitud a la mitad; 0 dB no reserva margen. No cambia un bypass nativo.",
  L"Frecuencia del filtro paso bajo del LFE generado. Mas alta incluye graves superiores; mas baja concentra el sub en graves profundos.",
  L"Ganancia del LFE generado; se ajusta en Spatial Mixer. No es el volumen fisico del subwoofer.",
  L"Controla cuanto subgrave (menos de 60 Hz) se extrae al central. 0% excluye esa banda de C; 100% permite toda su extraccion. Requiere Enable multiband center extraction.",
  L"Controla cuanto graves (60-250 Hz) se extrae al central. 0% excluye esa banda de C; 100% permite toda su extraccion. Requiere Enable multiband center extraction.",
  L"Controla cuanto medios bajos (250-500 Hz) se extrae al central. 0% excluye esa banda de C; 100% permite toda su extraccion. Requiere Enable multiband center extraction.",
  L"Controla cuanto medios (500-2000 Hz) se extrae al central. 0% excluye esa banda de C; 100% permite toda su extraccion. Requiere Enable multiband center extraction.",
  L"Controla cuanto presencia (2-5 kHz) se extrae al central. 0% excluye esa banda de C; 100% permite toda su extraccion. Requiere Enable multiband center extraction.",
  L"Controla cuanto agudos (mas de 5 kHz) se extrae al central. 0% excluye esa banda de C; 100% permite toda su extraccion. Requiere Enable multiband center extraction.",
  L"Corrige el nivel del canal frontal izquierdo despues de la mezcla. 0 dB no cambia nivel; valores negativos atenuan. Se ajusta en Spatial Mixer.",
  L"Corrige el nivel del canal frontal derecho despues de la mezcla. 0 dB no cambia nivel; valores negativos atenuan. Se ajusta en Spatial Mixer.",
  L"Corrige el nivel del canal central despues de la mezcla. 0 dB no cambia nivel; valores negativos atenuan. Se ajusta en Spatial Mixer.",
  L"Corrige el nivel del canal LFE despues de la mezcla. 0 dB no cambia nivel; valores negativos atenuan. Se ajusta en Spatial Mixer.",
  L"Corrige el nivel del canal surround izquierdo despues de la mezcla. 0 dB no cambia nivel; valores negativos atenuan. Se ajusta en Spatial Mixer.",
  L"Corrige el nivel del canal surround derecho despues de la mezcla. 0 dB no cambia nivel; valores negativos atenuan. Se ajusta en Spatial Mixer.",
  L"Controla cuanto subgrave (menos de 60 Hz) extraido al central se resta de FL/FR. 0% lo conserva; 100% aplica todo Center removal. Requiere multibanda.",
  L"Controla cuanto graves (60-250 Hz) extraido al central se resta de FL/FR. 0% lo conserva; 100% aplica todo Center removal. Requiere multibanda.",
  L"Controla cuanto medios bajos (250-500 Hz) extraido al central se resta de FL/FR. 0% lo conserva; 100% aplica todo Center removal. Requiere multibanda.",
  L"Controla cuanto medios (500-2000 Hz) extraido al central se resta de FL/FR. 0% lo conserva; 100% aplica todo Center removal. Requiere multibanda.",
  L"Controla cuanto presencia (2-5 kHz) extraido al central se resta de FL/FR. 0% lo conserva; 100% aplica todo Center removal. Requiere multibanda.",
  L"Controla cuanto agudos (mas de 5 kHz) extraido al central se resta de FL/FR. 0% lo conserva; 100% aplica todo Center removal. Requiere multibanda.",
  L"Pondera el subgrave (menos de 60 Hz) de los surrounds generados. 0% lo elimina de los surrounds; 100% lo conserva. No ecualiza los traseros nativos.",
  L"Pondera el graves (60-250 Hz) de los surrounds generados. 0% lo elimina de los surrounds; 100% lo conserva. No ecualiza los traseros nativos.",
  L"Pondera el medios bajos (250-500 Hz) de los surrounds generados. 0% lo elimina de los surrounds; 100% lo conserva. No ecualiza los traseros nativos.",
  L"Pondera el medios (500-2000 Hz) de los surrounds generados. 0% lo elimina de los surrounds; 100% lo conserva. No ecualiza los traseros nativos.",
  L"Pondera el presencia (2-5 kHz) de los surrounds generados. 0% lo elimina de los surrounds; 100% lo conserva. No ecualiza los traseros nativos.",
  L"Pondera el agudos (mas de 5 kHz) de los surrounds generados. 0% lo elimina de los surrounds; 100% lo conserva. No ecualiza los traseros nativos.",
  L"Matrix: mezcla la senal con filtros all-pass que alteran fase sin una EQ intencional. Aumenta sensacion difusa, pero puede cambiar la imagen al sumar canales.",
  L"Matrix: reduce la parte comun de los surrounds, especialmente cuando L/R son similares. Mas valor favorece ambiente frente a voces centradas.",
  L"Matrix: reduce surrounds durante ataques rapidos. Subelo para mantener golpes de bateria mas anclados al frente.",
  L"Corrige el nivel del canal techo frontal izquierdo despues de la mezcla. 0 dB es neutro; valores negativos lo atenuan. Se ajusta en Spatial Mixer.",
  L"Corrige el nivel del canal techo frontal derecho despues de la mezcla. 0 dB es neutro; valores negativos lo atenuan. Se ajusta en Spatial Mixer.",
  L"Corrige el nivel del canal techo trasero izquierdo despues de la mezcla. 0 dB es neutro; valores negativos lo atenuan. Se ajusta en Spatial Mixer.",
  L"Corrige el nivel del canal techo trasero derecho despues de la mezcla. 0 dB es neutro; valores negativos lo atenuan. Se ajusta en Spatial Mixer.",
  L"Corrige el nivel del canal trasero izquierdo de 7.1 despues de la mezcla. 0 dB es neutro; valores negativos lo atenuan. Se ajusta en Spatial Mixer.",
  L"Corrige el nivel del canal trasero derecho de 7.1 despues de la mezcla. 0 dB es neutro; valores negativos lo atenuan. Se ajusta en Spatial Mixer.",
  L"Nivel de las alturas frontales, controlado en Spatial Mixer. 100% conserva la ganancia de extraccion.",
  L"Nivel de las alturas traseras, controlado en Spatial Mixer. 100% conserva la ganancia de extraccion.",
  L"Matrix avanzado: escala la senal extraida hacia las cuatro alturas. 0% silencia la extraccion; no cambia los canales inferiores si Removal es 0%.",
  L"Resta de los canales inferiores parte de la senal extraida hacia el techo. 0% mantiene el original; valores altos pueden adelgazar la base de la mezcla.",
  L"0% hace mono cada par superior; 100% conserva el ancho; mas de 100% refuerza las diferencias laterales. En FFT requiere Extra pair widths.",
  L"Matrix avanzado: 0% usa la extraccion diferencial; 100% se acerca al contenido directo de cada canal inferior. Subelo si quieres instrumentos mas definidos arriba.",
  L"Matrix avanzado: mezcla filtros all-pass en alturas para dispersar su imagen. Mas valor reduce la localizacion precisa; no anade un retardo puro.",
  L"Matrix avanzado: reduce el componente comun de las alturas. Con Adaptive ambience depende de la similitud L/R; mas valor favorece senal lateral.",
  L"Matrix avanzado: reduce las alturas en ataques rapidos. Aumentalo si golpes de bateria se elevan demasiado o pierden impacto abajo.",
  L"Atenua graves en los canales de techo. Un corte mas alto reduce retumbe y demanda de altavoces pequenos.",
  L"Atenua agudos en las alturas. Baja el corte si el techo suena demasiado brillante; 20000 Hz desactiva este paso bajo.",
  L"Matrix avanzado: valores negativos atenuan las alturas traseras; positivos atenuan las delanteras. 0% no modifica el balance.",
  L"Pondera el subgrave (menos de 60 Hz) de la extraccion de alturas. 0% lo elimina del techo; 100% lo conserva. Requiere Height frequency steering.",
  L"Pondera el graves (60-250 Hz) de la extraccion de alturas. 0% lo elimina del techo; 100% lo conserva. Requiere Height frequency steering.",
  L"Pondera el medios bajos (250-500 Hz) de la extraccion de alturas. 0% lo elimina del techo; 100% lo conserva. Requiere Height frequency steering.",
  L"Pondera el medios (500-2000 Hz) de la extraccion de alturas. 0% lo elimina del techo; 100% lo conserva. Requiere Height frequency steering.",
  L"Pondera el presencia (2-5 kHz) de la extraccion de alturas. 0% lo elimina del techo; 100% lo conserva. Requiere Height frequency steering.",
  L"Pondera el agudos (mas de 5 kHz) de la extraccion de alturas. 0% lo elimina del techo; 100% lo conserva. Requiere Height frequency steering.",
  L"Tamano de ventana espectral: 0=1024, 1=2048, 2=4096, 3=8192. Mayor ventana distingue frecuencias cercanas pero aumenta retardo y suaviza ataques. 2048 es un buen inicio.",
  L"FFT: aumenta la exigencia de similitud L/R para enviar cada frecuencia al central. Mas selectividad reduce contenido lateral en C, pero puede adelgazar voces con reverb.",
  L"FFT: al subirlo, los surrounds dependen mas de la diferencia L-R y menos del residual lateral. Reduce material comun, pero puede cambiar la anchura.",
  L"FFT: escala el contenido espectral enviado a alturas delanteras antes del nivel del grupo. 0% elimina este aporte; 100% usa toda la extraccion calculada.",
  L"FFT: escala el contenido espectral enviado a alturas traseras antes del nivel del grupo. 0% elimina este aporte; 100% usa toda la extraccion calculada.",
  L"FFT: cuanto mas alto, mas favorece fuentes paneadas coherentes arriba delante y material difuso arriba atras. Bajo: ambos pares usan mas contenido lateral general.",
  L"FFT: aumenta el tiempo de promedio de coherencia. Alto estabiliza la posicion de instrumentos, pero responde mas lento a cambios rapidos.",
  L"Hybrid: mezcla Matrix y FFT para FL, FR, C y LFE. 0% Matrix; 100% FFT. Ambas rutas tienen el mismo retardo.",
  L"Hybrid: mezcla Matrix y FFT para surrounds. 0% diferencia matricial; 100% extraccion espectral. No altera el par superior.",
  L"Hybrid: mezcla Matrix y FFT para alturas frontales. 0% Matrix; 100% FFT. Permite elegir entre presencia directa y selectividad espectral.",
  L"Hybrid: mezcla Matrix y FFT para alturas traseras. 0% Matrix; 100% FFT. Ajustalo para conservar ambiente sin duplicar demasiado el frente.",
  L"FFT: recupera parte del contenido lateral que la mascara de alturas frontales dejo fuera. 0% no recupera nada; alto puede aumentar instrumentos y fuga al techo.",
  L"FFT: recupera contenido lateral omitido por la mascara de alturas traseras. 0% mantiene la extraccion original; alto puede llenar el ambiente.",
  L"FFT: protege el contenido centrado durante la recuperacion residual. 100% reduce la recuperacion de frecuencias muy similares en L/R; no cambia la extraccion base.",
  L"Techo del limitador de picos de muestra. -10 en el campo equivale a -1 dBFS. Mas bajo reduce picos con mayor frecuencia. Requiere Limiter; no es True Peak.",
  L"Tiempo de retorno del limitador a ganancia normal tras un pico. Corto responde rapido pero puede modular el sonido; largo suaviza la recuperacion.",
  L"Instrument FX: 0 Matrix extrae L-R, 1 FFT distingue contenido por frecuencia, 2 Hybrid mezcla ambas. No vuelve a ejecutar Demucs.",
  L"Instrument FX FFT: 0=1024, 1=2048, 2=4096, 3=8192. Mayor ventana ofrece mas resolucion frecuencial; no agrega retardo de muestras al bloque neuronal.",
  L"Legacy: escala el nivel directo del instrumento mientras FX esta activo. 100% conserva su nivel; 0% elimina la parte directa afectada. No se usa en Dual bus.",
  L"Escala la senal lateral extraida del instrumento. 0% no extrae; 100% usa todo el resultado. No cambia directamente el nivel del stem sin FX.",
  L"FFT de instrumento: aumenta el rechazo del componente comun L/R en la extraccion. Alto ayuda a mantener voz principal centrada; Matrix no utiliza este parametro.",
  L"Dual bus: resta una fraccion del FX filtrado del stem antes de sus envios Direct. 0% conserva el stem; 100% resta toda la extraccion. Legacy: resta solo de los frontales.",
  L"Legacy: envia la extraccion lateral del instrumento a surrounds. 0% sin aporte; 100% ganancia unitaria. En Dual bus se ajusta en Spatial Mixer.",
  L"Legacy: envia el FX lateral a alturas delanteras. 0% sin aporte; requiere Height. En Dual bus usa los envios Extracted FX del Spatial Mixer.",
  L"Legacy: envia el FX lateral a alturas traseras. 0% sin aporte; requiere Height. En Dual bus usa los envios Extracted FX del Spatial Mixer.",
  L"Legacy: mezcla el FX del lado opuesto en alturas traseras. Alto reduce la separacion izquierda/derecha; no se usa en Dual bus.",
  L"Ancho del FX extraido: 0% mono, 100% neutro, 200% duplica L-R. No modifica el ancho del stem Direct."
 };
 static_assert(std::size(desc)==std::size(fields));
 for(int i=0;i<int(std::size(fields));++i){for(int base:{1000,1200,1300})add(base+i,desc[i]);add(1400+i,L"Restaura solo este parametro a su valor inicial; los demas ajustes se conservan.");}
 struct Tip{int id;const wchar_t* text;};
 static constexpr Tip other[]={
  {1100,L"Matrix: calcula similitud entre L/R para que Center selectivity rechace sonidos laterales. Desactivado: usa la suma comun sin esa proteccion."},
  {1101,L"Invierte la polaridad de ambos surrounds generados. Puede cambiar cancelaciones al mezclarse con frontales; no es un ajuste de distancia."},
  {1102,L"Genera un canal LFE filtrado. Desactivado no genera LFE; el receptor puede seguir gestionando graves. No reemplaza un LFE nativo salvo Force Quad."},
  {1103,L"En estereo, separa graves de los cinco canales inferiores y los suma al LFE. Desactivalo si tu AVR ya realiza el crossover, para evitar doble filtrado."},
  {1104,L"Selecciona crossover Linkwitz-Riley de 12 dB/oct en lugar de 24. La pendiente menor deja mas solapamiento alrededor del corte."},
  {1105,L"Permite extender fuentes de cuatro canales conservando sus traseros. Desactivado mantiene el multicanal nativo sin reconstruirlo."},
  {1106,L"Permite ajustar por separado seis bandas de extraccion y sustraccion del central, en lugar de tratar toda la voz y musica mono por igual."},
  {1107,L"Genera cuatro canales de techo y cambia la salida generada a 5.1.4 (o sin LFE si esta apagado). Desactivalo para una salida sin alturas."},
  {1108,L"En Matrix habilita filtros, extraccion, decorrelacion y control de ambiente de alturas. Desactivado usa el generador simple."},
  {1109,L"Matrix avanzado: hace que la reduccion de contenido comun dependa de la similitud entre canales. Desactivado aplica la reduccion de forma fija."},
  {1110,L"Permite regular seis bandas de frecuencia de las alturas. Util para quitar graves o reducir presencia sin bajar todo el techo."},
  {1111,L"Genera alturas en fuentes 5.1 nativas a partir de los pares inferiores, sin reconstruir su central original. Requiere Height."},
  {1600,L"Aplica los ajustes mientras escuchas. El buffer y la inferencia pueden retrasar el cambio audible; Cancel restaura el preset original."},
  {1602,L"Reemplaza todos los ajustes por el preset Hybrid 5.1.4 de fabrica. Exporta primero tu preset si quieres conservarlo."},
  {1603,L"Restaura los parametros de esta pestana a sus valores iniciales. En Engine vuelve a Hybrid; no equivale a Reset all."},
  {1720,L"Escucha la diferencia entre el frente original y el procesado. Sirve para comprobar que contenido se ha retirado; no es un modo de escucha normal."},
  {2000,L"Upmix por suma/diferencia de canales y filtros. Bajo coste y retardo; no identifica instrumentos ni separa frecuencias con FFT."},
  {2001,L"Analiza fase y coherencia por frecuencia para separar centro, laterales y alturas. Puede aislar mejor el ambiente; introduce latencia de una ventana FFT."},
  {2002,L"Motor predeterminado. Mezcla Matrix y FFT con compensacion temporal y pesos por grupo. Ajusta cada balance para combinar estabilidad e imagen espacial."},
  {2005,L"Experimental. Demucs separa instrumentos de estereo o la voz frontal de Quad. Requiere Python, CUDA y Worker registrado; aumenta latencia y consumo de GPU. Usa Hybrid si no esta instalado."},
  {2100,L"Limita picos de muestra de forma enlazada, conservando el balance entre canales. Ayuda a evitar saturacion digital; no garantiza True Peak."},
  {2102,L"Master muestra la salida; Direct y Extracted FX muestran buses antes de Channel FX. Clic selecciona altavoz, Ctrl agrega seleccion, doble clic Solo, clic derecho Mute y rueda ajusta ganancia."},
  {2104,L"Abre una ventana flotante con niveles, trims y Solo/Mute. Permite ajustar la mezcla mientras escuchas sin navegar entre pestanas."},
  {2110,L"Corrige solo la visualizacion respecto al reloj de reproduccion. Positivo retrasa medidores; negativo los adelanta si hay historial disponible. Empieza en 0 ms."},
  {2112,L"Restaura la compensacion visual a 0 ms. No cambia el audio."},
  {2200,L"Detecta un FC/LFE casi silencioso durante 3 segundos activos para tratar una fuente encapsulada como Quad. Si aparece contenido real vuelve a nativo."},
  {2201,L"Interpreta la fuente como Quad ignorando FC/LFE originales. Usalo solo si sabes que son canales de relleno; puede eliminar contenido real."},
  {2202,L"Genera un LFE filtrado para una fuente 5.0 sin LFE, conservando el central original. Requiere Enable subwoofer."},
  {2203,L"Experimental: extrae voces con Demucs de 4 stems solo en FL/FR de Quad. Conserva el par trasero, y Matrix/FFT generan alturas sin otra inferencia."},
  {2204,L"Resta una fraccion de la voz mono extraida de FL/FR, independientemente del nivel central. 0% conserva la voz original; 100% puede debilitarla en la mezcla."},
  {2205,L"Activado extrae alturas espectrales FFT de cada par Quad por separado (2048 puntos). Desactivado usa Matrix diferencial y all-pass. No requiere otra inferencia."},
  {2208,L"Vuelve a 0% de sustraccion vocal; no modifica el nivel del central."},
  {2210,L"Incluye el canal frontal izquierdo en la media que alimenta el LFE generado de Quad o 5.0. No retira sus graves del canal original."},
  {2211,L"Incluye el canal frontal derecho en la media que alimenta el LFE generado de Quad o 5.0. No retira sus graves del canal original."},
  {2212,L"Incluye el canal central (si existe en la ruta) en la media que alimenta el LFE generado de Quad o 5.0. No retira sus graves del canal original."},
  {2213,L"Incluye el canal trasero izquierdo en la media que alimenta el LFE generado de Quad o 5.0. No retira sus graves del canal original."},
  {2214,L"Incluye el canal trasero derecho en la media que alimenta el LFE generado de Quad o 5.0. No retira sus graves del canal original."},
  {2301,L"Activado separa tambien guitarra y piano; desactivado estos se agrupan en Other. Cambiar de modelo recarga el Worker."},
  {2311,L"Comprueba el registro, el ejecutable Python y el script del Worker. No verifica CUDA, dependencias ni modelos."},
  {2313,L"Vuelve a comprobar los archivos del Worker sin iniciar Python ni modificar el preset."},
   {2314,L"Abre la informacion de la extension opcional, requisitos y disponibilidad."},
   {2315,L"Prueba CUDA y ambos modelos Demucs en una consola independiente. Deten la reproduccion y aplica Hybrid antes de probar."},
  {2306,L"Procesamiento fijo de 6 s de contexto cada 2 s. Los perfiles antiguos se convierten a Reference para conservar la estabilidad."},
  {2400,L"Activa la extraccion espacial adicional del instrumento seleccionado. Desactivado mantiene sus envios Direct y no calcula FX."},
  {2502,L"Carga 5.1 sin alturas. Conserva Matrix, FFT o Hybrid; si Neural estaba activo, cambia a Hybrid. Mantiene las opciones Quad de Input."},
  {2503,L"Carga 5.1.4 con alturas. Conserva Matrix, FFT o Hybrid; si Neural estaba activo, cambia a Hybrid. Mantiene las opciones Quad de Input."},
  {2504,L"Guarda todos los ajustes del preset en JSON editable. No incluye el modelo Demucs ni la compensacion visual."},
  {2505,L"Carga y valida un JSON de preset compatible. Sustituye los ajustes actuales, incluido el motor."},
  {2506,L"Impide la expansion de canales, independientemente del motor seleccionado. Mantiene el formato de entrada."},
  {2507,L"Permite aplicar ajustes adicionales de ancho en las rutas FFT o Neural Direct compatibles. No sustituye el ancho del Channel FX activo."},
  {2508,L"Activa Neural experimental de seis stems con Stereo Reference Standard (5.1.4). Requiere el Worker. Mantiene las opciones Quad de Input."},
  {2600,L"Selecciona el stem cuyos controles FX se editan. Cambiar la seleccion no cambia el sonido; guitarra y piano requieren seis stems."},
  {2602,L"Legacy: escucha la diferencia introducida por los FX de este instrumento. En Dual bus usa Solo en Extracted FX para oir solo la extraccion."},
  {2603,L"Restaura solo los parametros FX de este instrumento, incluida sustraccion y FX Gain. Conserva sus envios por altavoz y los demas instrumentos."},
  {2604,L"Dual bus separa el stem Direct de la extraccion FX, con envios y Solo/Mute independientes. Legacy usa los envios de FX de esta pestana."},
  {2660,L"Ajusta el volumen del FX extraido despues de la sustraccion. 0 dB es neutro; no cambia el stem Direct. En Legacy escala los envios laterales."},
  {2700,L"Selecciona el grupo de altavoces cuyos filtros, ancho y EQ se editan. No cambia los demas grupos."},
  {2701,L"Activa filtros, EQ, ancho y decorrelacion despues de sumar stems en Neural estereo y antes del Master. No procesa Quad ni multicanal nativo."},
  {2702,L"Restaura los siete ajustes FX del grupo seleccionado, sin cambiar sus envios, trims o los demas grupos."}
 };
 for(const auto& t:other)add(t.id,t.text);
 add(2206,L"Resta una fraccion de la voz mono extraida de FL/FR, independientemente del nivel central. 0% conserva la voz original; 100% puede debilitarla en la mezcla.");
 static constexpr const wchar_t* channelTips[]={
  L"Ancho de la pareja despues de sumar los stems: 0% mono, 100% neutro, 200% duplica L-R. No disponible en el central mono.",
  L"Paso alto: reduce graves del grupo; sube Hz para aliviar altavoces pequenos. 0 Hz desactiva el filtro.",
  L"Paso bajo: reduce agudos del grupo; baja Hz si el grupo suena demasiado brillante. 0 Hz desactiva el filtro.",
  L"Ajusta graves por debajo del cruce de 250 Hz; negativo reduce cuerpo, positivo lo refuerza. 0 dB neutro.",
  L"Ajusta medios entre los cruces de 250 y 2500 Hz; negativo reduce presencia, positivo la refuerza. 0 dB neutro.",
  L"Ajusta agudos por encima del cruce de 2500 Hz; negativo suaviza brillo. 0 dB neutro.",
  L"Mezcla un filtro all-pass en el canal derecho para dispersar la imagen. 0% neutro; alto puede cambiar la fase. No disponible en mono."
 };
 for(int j=0;j<7;j++){for(int base:{2710,2720,2730})add(base+j,channelTips[j]);add(2740+j,L"Restaura solo este ajuste FX del grupo seleccionado.");}
 static constexpr const wchar_t* extraTips[]={
  L"Hybrid del Instrument FX: 0% Matrix diferencial; 100% FFT espectral. Solo actua si Method es Hybrid.",
  L"Atenua graves de la extraccion, sin ecualizar el stem Direct. Sube el corte para evitar graves en el techo; 0 Hz desactiva.",
  L"Atenua agudos de la extraccion, sin ecualizar Direct. Baja el corte para suavizar brillo; 0 Hz desactiva.",
  L"Legacy: agrega el componente mono del instrumento al central. 0% sin aporte; no se usa en Dual bus.",
  L"Reduce temporalmente el FX en ataques rapidos. Alto conserva mejor golpes en Direct; 0% no protege transitorios."
 };
 for(int j=0;j<5;j++){for(int base:{2610,2620,2650})add(base+j,extraTips[j]);add(2630+j,L"Restaura solo este parametro FX del instrumento seleccionado.");}
 add(2207,L"Resta una fraccion de la voz mono extraida de FL/FR, independientemente del nivel central. 0% conserva la voz original; 100% puede debilitarla en la mezcla.");add(2111,L"Corrige solo la visualizacion respecto al reloj de reproduccion. Positivo retrasa medidores; negativo los adelanta si hay historial disponible. Empieza en 0 ms.");add(2103,L"Corrige solo la visualizacion respecto al reloj de reproduccion. Positivo retrasa medidores; negativo los adelanta si hay historial disponible. Empieza en 0 ms.");add(2303,L"Procesamiento fijo de 6 s de contexto cada 2 s. Los perfiles antiguos se convierten a Reference para conservar la estabilidad.");add(2661,L"Ajusta el volumen del FX extraido despues de la sustraccion. 0 dB es neutro; no cambia el stem Direct. En Legacy escala los envios laterales.");add(2663,L"Ajusta el volumen del FX extraido despues de la sustraccion. 0 dB es neutro; no cambia el stem Direct. En Legacy escala los envios laterales.");add(2662,L"Restaura FX Gain a 0 dB para el instrumento seleccionado.");
}
static void preset_file(HWND w,DialogData& d,bool importing){
 if(!read_edits(w,d,true))return;
 wchar_t path[32768]{};OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=w;of.lpstrFilter=L"JSON preset (*.json)\0*.json\0All files\0*.*\0";of.lpstrFile=path;of.nMaxFile=32768;of.lpstrDefExt=L"json";of.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(importing?OFN_FILEMUSTEXIST:OFN_OVERWRITEPROMPT);
 if(!(importing?GetOpenFileNameW(&of):GetSaveFileNameW(&of)))return;
 try{if(importing){std::ifstream f{std::filesystem::path(path),std::ios::binary};std::string data(65537,'\0');f.read(data.data(),data.size());data.resize(static_cast<size_t>(f.gcount()));cmx::Settings next;if(!cmx::importPreset(data,next))throw std::runtime_error("Invalid preset");if(MessageBoxW(w,L"Replace all current settings with this preset?",L"Import preset",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES)return;KillTimer(w,1);d.pending=false;d.s=next;sync(w,d);page(w,d);queue(w,d);}else{std::ofstream f{std::filesystem::path(path),std::ios::binary|std::ios::trunc};f<<cmx::exportPreset(d.s);f.close();if(!f)throw std::runtime_error("Write failed");}}
 catch(...){MessageBoxW(w,L"Could not read or write the preset. Check the file, schema and parameter ranges.",L"Channel Mixer Extended",MB_OK|MB_ICONERROR);}
}
static INT_PTR CALLBACK dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 auto* d=reinterpret_cast<DialogData*>(GetWindowLongPtrW(w,DWLP_USER));
 if(msg==WM_INITDIALOG){d=reinterpret_cast<DialogData*>(lp);SetWindowLongPtrW(w,DWLP_USER,reinterpret_cast<LONG_PTR>(d));d->updating=true;SendDlgItemMessageW(w,2204,TBM_SETRANGE,TRUE,MAKELONG(0,100));SendDlgItemMessageW(w,2204,TBM_SETPAGESIZE,0,5);SendDlgItemMessageW(w,2110,TBM_SETRANGE,TRUE,MAKELONG(0,240));SendDlgItemMessageW(w,2110,TBM_SETPAGESIZE,0,5);sync_meter_delay(w,int(std::clamp<int64_t>(cfg_meter_delay.get(),-6000,6000)));for(auto name:{L"Front L/R",L"Surround L/R",L"Top Front L/R",L"Top Rear L/R",L"Center"})SendDlgItemMessageW(w,2700,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name));for(int j=0;j<7;j++){SendDlgItemMessageW(w,2710+j,TBM_SETRANGEMIN,FALSE,int(cmx::channelFXMin[j]));SendDlgItemMessageW(w,2710+j,TBM_SETRANGEMAX,TRUE,int(cmx::channelFXMax[j]));SendDlgItemMessageW(w,2710+j,TBM_SETPAGESIZE,0,j==1||j==2?100:5);}for(size_t i=0;i<std::size(fields);++i){auto f=fields[i];SendDlgItemMessageW(w,1200+int(i),TBM_SETRANGEMIN,FALSE,f.lo);SendDlgItemMessageW(w,1200+int(i),TBM_SETRANGEMAX,TRUE,f.hi);SendDlgItemMessageW(w,1200+int(i),TBM_SETPAGESIZE,0,5);}SendDlgItemMessageW(w,2660,TBM_SETRANGEMIN,FALSE,-48);SendDlgItemMessageW(w,2660,TBM_SETRANGEMAX,TRUE,48);SendDlgItemMessageW(w,2660,TBM_SETPAGESIZE,0,4);for(int j=0;j<5;j++){SendDlgItemMessageW(w,2650+j,TBM_SETRANGEMIN,FALSE,0);SendDlgItemMessageW(w,2650+j,TBM_SETRANGEMAX,TRUE,fxExtraMaxUI[j]);SendDlgItemMessageW(w,2650+j,TBM_SETPAGESIZE,0,j==2?100:j==1?20:5);}for(auto name:{L"Drums",L"Bass",L"Other",L"Vocals",L"Guitar (6 stems)",L"Piano (6 stems)",L"Residual"})SendDlgItemMessageW(w,2600,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name));sync(w,*d);CheckDlgButton(w,1600,BST_CHECKED);page(w,*d);installTips(w,*d);SetTimer(w,2,250,nullptr);return TRUE;}
 if(d&&msg==cmx::hudInstrumentGet&&lp){*reinterpret_cast<cmx::Settings*>(lp)=d->s;SetWindowLongPtrW(w,DWLP_MSGRESULT,1);return TRUE;}
 if(!d||d->updating)return FALSE;
 if(msg==cmx::hudClosed){d->floatingHud=nullptr;ShowWindow(GetDlgItem(w,2101),d->page==14?SW_SHOW:SW_HIDE);return TRUE;}
 if(msg==cmx::hudTrim){d->updating=true;if(lp==200){for(int k=0;k<12;k++){CheckDlgButton(w,k<6?1700+k:1900+k,BST_UNCHECKED);CheckDlgButton(w,k<6?1710+k:1920+k,BST_UNCHECKED);}}else {int step=int(lp);if(lp>=70&&lp<=112){for(int k=0;k<12;k++)if(wp&(1u<<k)){step=int(lp)-100-val(d->s,cmx::trimField[k]);break;}}for(int k=0;k<12;k++)if(wp&(1u<<k)){int i=cmx::trimField[k];int x=lp==0?0:std::clamp(val(d->s,i)+step,-30,12);SetDlgItemInt(w,1000+i,UINT(x),TRUE);SendDlgItemMessageW(w,1200+i,TBM_SETPOS,TRUE,x);}}d->updating=false;if(read_edits(w,*d,false))queue(w,*d);return TRUE;}
 if(msg==cmx::hudGroupSet){
  if(wp>cmx::groupLevels.size()||!read_edits(w,*d,false))return TRUE;
  if(wp==cmx::groupLevels.size())cmx::resetGroupLevels(d->s);else cmx::setGroupLevel(d->s,unsigned(wp),int(lp));
  d->updating=true;
  if(wp==6||wp==cmx::groupLevels.size()){int x=cmx::groupLevelValue(d->s,6);SetDlgItemInt(w,1012,UINT(x),TRUE);SendDlgItemMessageW(w,1212,TBM_SETPOS,TRUE,x);}
  d->updating=false;queue(w,*d);return TRUE;
 }
 if(msg==cmx::hudInstrumentSet){auto* next=reinterpret_cast<const cmx::Settings*>(lp);if(!next||!d->s.neural||!read_edits(w,*d,false))return TRUE;d->s.instrumentSends=next->instrumentSends;d->s.instrumentSolo=next->instrumentSolo;d->s.instrumentMute=next->instrumentMute;d->s.fxSends=next->fxSends;d->s.busSolo=next->busSolo;d->s.busMute=next->busMute;queue(w,*d);return TRUE;}
 if(msg==cmx::hudToggle){int k=int(wp);if(k<0||k>=12)return TRUE;int id=lp?(k<6?1710+k:1920+k):(k<6?1700+k:1900+k);CheckDlgButton(w,id,IsDlgButtonChecked(w,id)==BST_CHECKED?BST_UNCHECKED:BST_CHECKED);if(read_edits(w,*d,false))queue(w,*d);return TRUE;}
 if(msg==WM_DESTROY){KillTimer(w,2);if(d->tooltip){DestroyWindow(d->tooltip);d->tooltip=nullptr;}if(d->floatingHud){DestroyWindow(d->floatingHud);d->floatingHud=nullptr;}return FALSE;}
 if(msg==WM_TIMER&&wp==2){if(d->page==12){if(d->s.neural)neural_ui_status(w);if(neuralDiagnostic.process&&WaitForSingleObject(neuralDiagnostic.process,0)==WAIT_OBJECT_0)refresh_neural_availability(w);}return TRUE;}
 if(msg==WM_TIMER&&wp==1){KillTimer(w,1);d->pending=false;if(d->preview&&read_edits(w,*d,false))send_preset(*d,d->s);return TRUE;}
 if(msg==WM_HSCROLL&&lp){int id=GetDlgCtrlID(reinterpret_cast<HWND>(lp));if(id==2204){int x=int(SendDlgItemMessageW(w,id,TBM_GETPOS,0,0));d->s.quadVocalSubtract=x/100.;syncQuadSubtract(w,d->s.quadVocalSubtract);queue(w,*d);return TRUE;}if(id==2110){int ms=int(SendDlgItemMessageW(w,id,TBM_GETPOS,0,0))*50-6000;sync_meter_delay(w,ms);cfg_meter_delay=ms;return TRUE;}if(id>=2710&&id<=2716){d->s.channelFXGroupsConfig[d->channelGroup][id-2710]=double(SendDlgItemMessageW(w,id,TBM_GETPOS,0,0));syncChannel(w,*d);queue(w,*d);return TRUE;}if(id==2660){int x=int(SendDlgItemMessageW(w,id,TBM_GETPOS,0,0));d->s.fxGainDb[d->fxStem]=x/2.;wchar_t t[32];swprintf_s(t,32,L"%+.1f dB",x/2.);SetDlgItemTextW(w,2661,t);queue(w,*d);return TRUE;}if(id>=2650&&id<=2654){int j=id-2650;int x=int(SendDlgItemMessageW(w,id,TBM_GETPOS,0,0));SetDlgItemInt(w,2610+j,UINT(x),FALSE);return TRUE;}if(id>=1200&&id<1200+int(std::size(fields))){int i=id-1200;auto f=fields[i];int x=int(SendDlgItemMessageW(w,id,TBM_GETPOS,0,0));setUiField(d->s,i,d->fxStem,double(x)/f.scale);d->updating=true;SetDlgItemInt(w,1000+i,UINT(x),TRUE);d->updating=false; // throttle, rather than wait until release
 if(d->preview){if(LOWORD(wp)==TB_ENDTRACK){KillTimer(w,1);d->pending=false;if(read_edits(w,*d,false))send_preset(*d,d->s);}else queue(w,*d);}return TRUE;}}
 if(msg==WM_COMMAND){int id=LOWORD(wp),code=HIWORD(wp);
 if(id==2313&&code==BN_CLICKED){refresh_neural_availability(w);return TRUE;}
  if(id==2314&&code==BN_CLICKED){open_neural_downloads(w);return TRUE;}
  if(id==2315&&code==BN_CLICKED){start_neural_diagnostic(w,d->s.neural);return TRUE;}
 if(id==2112&&code==BN_CLICKED){sync_meter_delay(w,0);cfg_meter_delay=0;return TRUE;}
 if(id==2700&&code==CBN_SELCHANGE){auto k=SendDlgItemMessageW(w,2700,CB_GETCURSEL,0,0);if(k>=0&&k<5){d->channelGroup=unsigned(k);syncChannel(w,*d);}return TRUE;}
 if(id==2701&&code==BN_CLICKED){d->s.channelFX=IsDlgButtonChecked(w,id)==BST_CHECKED;syncChannel(w,*d);queue(w,*d);return TRUE;}
 if((id==2702||(id>=2740&&id<=2746))&&code==BN_CLICKED){auto def=cmx::factoryLayout(d->s.heights?10:6,d->s).channelFXGroupsConfig[d->channelGroup];auto& c=d->s.channelFXGroupsConfig[d->channelGroup];if(id==2702)c=def;else c[id-2740]=def[id-2740];syncChannel(w,*d);queue(w,*d);return TRUE;}
 if(id==2600&&code==CBN_SELCHANGE){auto k=SendDlgItemMessageW(w,2600,CB_GETCURSEL,0,0);if(k<0||k>=7)return TRUE;if(!read_edits(w,*d,true)){SendDlgItemMessageW(w,2600,CB_SETCURSEL,d->fxStem,0);return TRUE;}d->fxStem=unsigned(k);sync(w,*d);page(w,*d);queue(w,*d);return TRUE;}
 if(id==2604&&code==BN_CLICKED){if(!read_edits(w,*d,true))return TRUE;unsigned k=d->fxStem;if(IsDlgButtonChecked(w,2604)==BST_CHECKED)cmx::enableDualBus(d->s,k);else{d->s.dualBus[k]=false;d->s.busSolo&=~((1u<<k)|(1u<<(k+7)));d->s.busMute&=~((1u<<k)|(1u<<(k+7)));}sync(w,*d);page(w,*d);queue(w,*d);return TRUE;}
 if(id==2662&&code==BN_CLICKED){d->s.fxGainDb[d->fxStem]=0;SendDlgItemMessageW(w,2660,TBM_SETPOS,TRUE,0);SetDlgItemTextW(w,2661,L"+0.0 dB");queue(w,*d);return TRUE;}
 if(id==2603&&code==BN_CLICKED){if(!read_edits(w,*d,true))return TRUE;cmx::setInstrumentFX(d->s,d->fxStem,cmx::getInstrumentFX(cmx::Settings{},d->fxStem));d->s.fxSubtract[d->fxStem]=0;d->s.fxGainDb[d->fxStem]=0;sync(w,*d);queue(w,*d);return TRUE;}
 if(id>=2630&&id<=2634&&code==BN_CLICKED){int j=id-2630;SetDlgItemInt(w,2610+j,UINT(std::lround(cmx::InstrumentFXConfig{}.extra[j]*fxExtraScale[j])),FALSE);if(read_edits(w,*d,false))queue(w,*d);return TRUE;}
 if(((id>=2610&&id<=2614)&&code==EN_CHANGE)||(id==2602&&code==BN_CLICKED)){if(read_edits(w,*d,false)){if(id>=2610&&id<=2614)SendDlgItemMessageW(w,2650+id-2610,TBM_SETPOS,TRUE,GetDlgItemInt(w,id,nullptr,FALSE));queue(w,*d);}return TRUE;}
 if(id==2104&&code==BN_CLICKED){if(d->floatingHud){ShowWindow(d->floatingHud,SW_SHOW);SetForegroundWindow(d->floatingHud);}else{d->floatingHud=CreateWindowExW(WS_EX_TOOLWINDOW,cmx::hudClass,L"Channel Mixer Extended - Live HUD",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,1150,500,w,nullptr,core_api::get_my_instance(),nullptr);if(d->floatingHud)ShowWindow(GetDlgItem(w,2101),SW_HIDE);}return TRUE;}
 if(id==IDCANCEL){KillTimer(w,1);if(d->published)restore_original(*d);EndDialog(w,IDCANCEL);return TRUE;}
 if(id==IDOK){if(!read_edits(w,*d,true))return TRUE;KillTimer(w,1);send_preset(*d,d->s);if(!d->s.neural||d->s.stereoBypass)cmx::neuralWorkerCache.clear();EndDialog(w,IDOK);return TRUE;}
 if(id>=1500&&id<1517&&code==BN_CLICKED){d->page=(id==1507||id==1504)?14:id-1500;page(w,*d);return TRUE;}
 if(id==2208&&code==BN_CLICKED){d->s.quadVocalSubtract=0.;syncQuadSubtract(w,0.);queue(w,*d);return TRUE;}
 if((id==2100||(id>=2200&&id<=2203)||id==2205||(id>=2210&&id<=2214))&&code==BN_CLICKED){if(read_edits(w,*d,false)){if(id==2203)page(w,*d);queue(w,*d);}return TRUE;}
 if(id==1600&&code==BN_CLICKED){KillTimer(w,1);d->pending=false;d->preview=IsDlgButtonChecked(w,1600)==BST_CHECKED;if(d->preview&&read_edits(w,*d,false))send_preset(*d,d->s);else if(!d->preview)restore_original(*d);return TRUE;}
 if((id==2502||id==2503||id==2508)&&code==BN_CLICKED){if(!read_edits(w,*d,true))return TRUE;if(MessageBoxW(w,L"Replace current mix settings with the selected factory preset? Quad input options are preserved.",L"Factory preset",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES)return TRUE;KillTimer(w,1);d->pending=false;d->s=id==2508?cmx::referenceStandard(d->s):cmx::conventionalFactoryLayout(id==2502?6:10,d->s);sync(w,*d);page(w,*d);queue(w,*d);return TRUE;}
 if((id==2504||id==2505)&&code==BN_CLICKED){preset_file(w,*d,id==2505);return TRUE;}
 if((id==2506||id==2507)&&code==BN_CLICKED){if(read_edits(w,*d,false)){page(w,*d);queue(w,*d);}return TRUE;}
 if(id==1602&&code==BN_CLICKED){
 if(MessageBoxW(w,L"Reset all settings to the 5.1.4 Hybrid factory preset?\nThis affects every tab and engine.",L"Channel Mixer Extended - Factory reset",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return TRUE;
 KillTimer(w,1);d->pending=false;d->s=cmx::factoryLayout(10);sync(w,*d);page(w,*d);queue(w,*d);return TRUE;
 }
 if(id==1603&&code==BN_CLICKED){
 // Read current valid edits first, preserving every other tab.
 if(!read_edits(w,*d,true))return TRUE;
 KillTimer(w,1);d->pending=false;reset_tab(d->s,d->page);sync(w,*d);page(w,*d);queue(w,*d);return TRUE;
 }
 if(id>=1400&&id<1400+int(std::size(fields))&&code==BN_CLICKED){int i=id-1400;auto f=fields[i];cmx::Settings def;def.dualBus[d->fxStem]=d->s.dualBus[d->fxStem];setUiField(d->s,i,d->fxStem,uiField(def,i,d->fxStem));d->updating=true;int x=int(std::lround(uiField(d->s,i,d->fxStem)*f.scale));SetDlgItemInt(w,1000+i,UINT(x),TRUE);SendDlgItemMessageW(w,1200+i,TBM_SETPOS,TRUE,x);d->updating=false;queue(w,*d);return TRUE;}
 if(id>=1000&&id<1000+int(std::size(fields))&&code==EN_CHANGE){int i=id-1000;auto f=fields[i];BOOL ok=FALSE;int x=int(GetDlgItemInt(w,id,&ok,TRUE));if(ok&&x>=f.lo&&x<=f.hi){setUiField(d->s,i,d->fxStem,double(x)/f.scale);SendDlgItemMessageW(w,1200+i,TBM_SETPOS,TRUE,x);queue(w,*d);}return TRUE;}
 if((id==2000||id==2001||id==2002||id==2005)&&code==BN_CLICKED){select_engine(w,id);if(read_edits(w,*d,false)){page(w,*d);queue(w,*d);}return TRUE;}
 if((id==2301||id==2400)&&code==BN_CLICKED){if(read_edits(w,*d,false))queue(w,*d);return TRUE;}
 if(((id>=1100&&id<=1112)||(id>=1700&&id<=1720)||(id>=1906&&id<=1931))&&code==BN_CLICKED){if(read_edits(w,*d,false)){if(id==1105)page(w,*d);queue(w,*d);}return TRUE;}
 }
 if(msg==WM_CLOSE){SendMessageW(w,WM_COMMAND,IDCANCEL,0);return TRUE;}
 return FALSE;
}
class mixer_dsp : public dsp_impl_base_t<dsp_v3> {
 cmx::AnalysisStage analysis; cmx::MeterSampleTimeline meterTimeline; cmx::QuadDetector detector; cmx::Filter nativeBass; double bassCut=0; int bassSlope=0; bool lastQuad=false;
 void analyze(audio_sample* data,size_t n,unsigned count,unsigned mask,unsigned fs){analysis.process(data,n,count,mask,fs,s.limiter,s.limitCeiling,s.limitRelease,get_latency(),meterTimeline.begin());meterTimeline.advance(n,fs);}
 cmx::Settings s; unsigned rate=0,layout=0; std::unique_ptr<cmx::LiveMixer> engine; std::vector<audio_sample> output;
 std::unique_ptr<cmx::OutputStage> stage; unsigned stageMask=0; bool changed=true;
 std::unique_ptr<cmx::Hybrid> spectral; size_t spectralPending=0; unsigned spectralMask=0; double spectralSize=-1;
 void drain_spectral(abort_callback& abort){if(!spectral)return;unsigned count=spectralMask&cmx::heightMask?10:6;size_t skip=spectral->latency()-spectralPending;std::vector<audio_sample> tail;tail.reserve(spectralPending*count);for(size_t i=0;i<spectral->latency();i++){if((i&255)==0)abort.check();auto y=spectral->tick(0,0);stage->advance();if(i>=skip)for(unsigned j=0;j<count;j++)tail.push_back(audio_sample(stage->apply(y[j],int(j))));}if(!tail.empty()){analyze(tail.data(),tail.size()/count,count,spectralMask,rate);insert_chunk(tail.size())->set_data(tail.data(),tail.size()/count,count,rate,spectralMask);}spectral.reset();spectralPending=0;}
 std::unique_ptr<cmx::NeuralSession> neuralSession;
 std::unique_ptr<cmx::NeuralMix> neuralMix;
 cmx::QuadSourceQueue quadSource;std::unique_ptr<cmx::QuadVocalMix> quadMix;bool quadNeuralActive=false;unsigned quadInputMask=0;
 // A host discontinuity must not reuse a retired mapping or Python process.
 bool coldAfterFlush=false;
 uint64_t workerLease=0;
 void release_neural_worker(){
  if(neuralSession&&!neuralFailed&&s.neural&&!s.stereoBypass){if(cmx::neuralWorkerCache.put(std::move(neuralSession),workerLease))cmx::neuralStatus.store(cmx::NeuralStatus::retained);}
  else neuralSession.reset();
 }

 std::atomic<size_t> neuralPending{0}; bool neuralFailed=false; 
 void update_neural_buffer(){auto* b=neuralSession?neuralSession->get():nullptr;size_t n=b?b->frames():0;neuralPending.store(n);cmx::neuralBufferedMs.store(rate?unsigned(double(n)*1000/rate):0);}
 void reset_neural(bool preserveWorker=false){quadSource.clear();quadMix.reset();quadNeuralActive=false;quadInputMask=0;cmx::clearInstrumentMeters();if(preserveWorker&&neuralSession&&!neuralFailed)neuralSession->retire();else neuralSession.reset();neuralMix.reset();neuralFailed=false;neuralPending.store(0);cmx::neuralBufferedMs.store(0);cmx::neuralInferenceMs.store(0);cmx::neuralStatus.store(neuralSession?cmx::NeuralStatus::retained:cmx::NeuralStatus::idle);}
 void render_neural(const float* pcm,size_t frames,unsigned stems,bool fallback,abort_callback& abort){
  abort.check();if(!frames)return;
  unsigned mask=cmx::surroundSideMask|(s.heights?cmx::heightMask:0),count=s.heights?10:6;
  if(!neuralMix)neuralMix=std::make_unique<cmx::NeuralMix>(rate);
  neuralMix->prepare(pcm,frames,stems,s,fallback);abort.check();
  if(!stage||stageMask!=mask){stage=std::make_unique<cmx::OutputStage>(rate);stageMask=mask;stage->configure(s,mask,true,true);changed=false;}
  if(changed){stage->configure(s,mask,true);changed=false;}
  for(size_t pos=0;pos<frames;){abort.check();auto start=std::chrono::steady_clock::now();size_t n=(std::min)(frames-pos,size_t(8192));output.resize(n*count);const double meterNow=meterTimeline.begin();neuralMix->beginMeters(stems,fallback,meterNow);
   for(size_t i=0;i<n;++i){if((i&255)==0)abort.check();auto y=neuralMix->tick(pcm,frames,pos+i,stems,s,fallback);stage->advance();for(unsigned j=0;j<count;++j)output[i*count+j]=audio_sample(stage->apply(y[j],int(j)));}
   neuralMix->publishMeters();
   unsigned generated=fallback?0:mask&~3u;if(!s.sub)generated&=~8u;analysis.provenance(3,generated,3);analyze(output.data(),n,count,mask,rate);
   analysis.publish(std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()*rate/n);
   abort.check();insert_chunk(output.size())->set_data(output.data(),n,count,rate,mask);pos+=n;
  }
 }
 void render_quad(const std::vector<cmx::QuadSample>& raw,const float* separated,size_t frames,unsigned stems,bool fallback,abort_callback& abort){
  if(raw.size()!=frames||(!fallback&&stems!=5))throw std::logic_error("Quad alignment");
  if(!frames)return;
  unsigned mask=cmx::surroundSideMask|(s.heights?cmx::heightMask:0),count=s.heights?10:6;
  if(!quadMix)quadMix=std::make_unique<cmx::QuadVocalMix>(rate);
  quadMix->configure(s);auto cfg=s;cfg.heightAdvanced=false;cfg.hRemoval=0;
  const bool useFFT=s.heights&&s.quadFFTHeights&&!fallback;auto topFFT=useFFT?quadMix->extractHeights(raw):std::vector<std::array<double,4>>{};abort.check();
  if(!stage||stageMask!=mask){stage=std::make_unique<cmx::OutputStage>(rate);stageMask=mask;stage->configure(cfg,mask,true,true);changed=false;}
  if(changed){stage->configure(cfg,mask,true);changed=false;}
  for(size_t pos=0;pos<frames;){abort.check();size_t n=(std::min)(frames-pos,size_t(8192));output.resize(n*count);
   for(size_t i=0;i<n;++i){if((i&255)==0)abort.check();size_t k=pos+i;double voice=fallback?0:cmx::quadVocalMid(separated,frames,k);auto y=quadMix->tick(raw[k],voice);stage->advance();if(s.heights){auto z=stage->process(cmx::quadHeightBed(y));for(unsigned j=0;j<4;j++)output[i*count+6+j]=audio_sample(useFFT?stage->apply(topFFT[k][j]*quadMix->headroom()*(j<2?s.heightFront:s.heightRear),int(6+j)):z.top[j]);}for(unsigned j=0;j<6;j++)output[i*count+j]=audio_sample(stage->apply(y[j],int(j)));}
   unsigned input=quadInputMask,generated=(fallback?0u:4u)|(s.sub?8u:0u)|(s.heights?cmx::heightMask:0u);
   analysis.provenance(input,generated,s.quadVocalSubtract&&!fallback?3u:0u);analyze(output.data(),n,count,mask,rate);analysis.publish(0);abort.check();insert_chunk(output.size())->set_data(output.data(),n,count,rate,mask);pos+=n;
  }
 }
 void fail_neural(const char* reason,abort_callback& abort){
  abort.check();
  
  std::vector<float> raw;if(neuralSession)raw=neuralSession->abandon();neuralSession.reset();neuralFailed=true;update_neural_buffer();cmx::neuralStatus.store(cmx::NeuralStatus::fallback);console::printf("Channel Mixer Extended Neural: %s",reason);
  if(quadNeuralActive){cmx::neuralStatus.store(cmx::NeuralStatus::quadFallback);auto q=quadSource.take(quadSource.size());render_quad(q,nullptr,q.size(),0,true,abort);}else if(!raw.empty())render_neural(raw.data(),raw.size()/2,0,true,abort);
 }
 bool poll_neural(abort_callback& abort){
  abort.check();if(!neuralSession||!neuralSession->get())return false;std::vector<float> separated;size_t frames=0;
  try{if(!neuralSession->get()->poll(separated,frames))return false;}catch(const std::bad_alloc&){throw;}catch(const std::exception& e){fail_neural(e.what(),abort);return true;}
  abort.check();unsigned stems=neuralSession->stems();cmx::neuralInferenceMs.store(unsigned(neuralSession->get()->inference()*1000+.5));cmx::neuralStatus.store(quadNeuralActive?cmx::NeuralStatus::quadProcessing:cmx::NeuralStatus::processing);update_neural_buffer();if(quadNeuralActive){auto q=quadSource.take(frames);render_quad(q,separated.data(),frames,stems,false,abort);}else render_neural(separated.data(),frames,stems,false,abort);

  return true;
 }
 void drain_neural(abort_callback& abort){
  abort.check();if(!neuralSession||!neuralSession->get())return;
  try{neuralSession->get()->end();}catch(const std::bad_alloc&){throw;}catch(const std::exception& e){fail_neural(e.what(),abort);return;}
  while(neuralSession&&neuralSession->get()&&!neuralSession->get()->done()){abort.check();if(!poll_neural(abort))std::this_thread::sleep_for(std::chrono::milliseconds(2));}
  abort.check();if(neuralSession)neuralSession->finish();if(quadNeuralActive&&quadSource.size())throw std::logic_error("Quad queue not drained");update_neural_buffer();
 }
 bool process_neural(audio_chunk* chunk,abort_callback& abort){
  const bool six=!quadNeuralActive&&s.neuralSix;
  if(neuralSession&&neuralSession->stems()!=(six?7u:5u)){neuralSession.reset();}
  const unsigned inCount=chunk->get_channels(), rearL=quadNeuralActive?cmx::channelIndex(quadInputMask,quadInputMask&0x600?512:16):0,rearR=quadNeuralActive?cmx::channelIndex(quadInputMask,quadInputMask&0x600?1024:32):0;
  auto pushQuad=[&](const audio_sample* in,size_t pos,size_t n){for(size_t j=0;j<n;++j){auto f=in+(pos+j)*inCount;quadSource.push({float(f[0]),float(f[1]),float(f[rearL]),float(f[rearR])});}};
  if(!neuralFailed&&(!neuralSession||!neuralSession->get())){
   try{if(!neuralSession){workerLease=cmx::neuralWorkerCache.generation();if(!coldAfterFlush)neuralSession=cmx::neuralWorkerCache.take(six?7u:5u);}if(neuralSession&&!neuralSession->healthy()){neuralSession.reset();}}catch(const std::bad_alloc&){throw;}catch(const std::exception&){neuralSession.reset();}
   // A cached worker may still own an obsolete in-flight window. Reap it
   // before creating a new stream; never render old audio or share the mapping.
   if(neuralSession){for(;;){abort.check();bool ready=false;try{ready=neuralSession->reap();}catch(const std::bad_alloc&){throw;}catch(const std::exception&){neuralSession.reset();break;}if(ready)break;std::this_thread::sleep_for(std::chrono::milliseconds(2));}}
   try{if(!neuralSession){workerLease=cmx::neuralWorkerCache.generation();neuralSession=std::make_unique<cmx::NeuralSession>(six);coldAfterFlush=false;}else cmx::neuralStatus.store(cmx::NeuralStatus::retained);if(!neuralSession->start(rate,0))throw std::logic_error("Retired request not reaped");}catch(const std::bad_alloc&){throw;}catch(const std::exception& e){fail_neural(e.what(),abort);}
  }
  auto* in=chunk->get_data();size_t pos=0,frames=chunk->get_sample_count();std::vector<float> block;
  while(pos<frames){abort.check();
   if(neuralFailed){size_t n=(std::min)(frames-pos,size_t(8192));if(quadNeuralActive){pushQuad(in,pos,n);auto q=quadSource.take(n);render_quad(q,nullptr,n,0,true,abort);}else{block.resize(2*n);for(size_t j=0;j<2*n;++j)block[j]=float(in[pos*2+j]);render_neural(block.data(),n,0,true,abort);}pos+=n;continue;}
   auto* b=neuralSession->get();size_t n=(std::min)({b->capacity(),frames-pos,size_t(8192)});
   if(n){block.resize(2*n);if(quadNeuralActive){pushQuad(in,pos,n);for(size_t j=0;j<n;++j){block[2*j]=float(in[(pos+j)*inCount]);block[2*j+1]=float(in[(pos+j)*inCount+1]);}}else for(size_t j=0;j<2*n;++j)block[j]=float(in[pos*2+j]);pos+=n;try{b->push(block.data(),n);update_neural_buffer();}catch(const std::bad_alloc&){throw;}catch(const std::exception& e){fail_neural(e.what(),abort);continue;}}
   // Inference runs on a worker thread. If host requests data faster than we
   // can accept it, use abortible bounded backpressure instead of dropping PCM.
   if(!poll_neural(abort)&&!n)std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
  return false; // only emitted chunks remain in the host list
 }
 std::mutex settingsMutex; std::optional<cmx::Settings> pendingSettings;
 void accept_pending(abort_callback& abort){std::optional<cmx::Settings> q;{std::lock_guard<std::mutex> lock(settingsMutex);q.swap(pendingSettings);}if(q){
  bool mode=q->stereoBypass!=s.stereoBypass||q->neural!=s.neural||q->neuralQuad!=s.neuralQuad||q->quad!=s.quad||q->quadAuto!=s.quadAuto||q->quadForce!=s.quadForce||(s.neural&&q->neuralSix!=s.neuralSix);
  bool heightsChanged=s.neural&&q->heights!=s.heights;
  if(mode||heightsChanged){drain_neural(abort);if(mode){drain_spectral(abort);reset_neural();}else neuralMix.reset();stage.reset();engine.reset();}
  if(s.neural&&!s.stereoBypass&&(!q->neural||q->stereoBypass))cmx::neuralWorkerCache.clear();
  changed=true;s=*q;if(engine)engine->set(engine_settings());}}
 cmx::Settings engine_settings()const{auto c=s;c.soloMask=c.muteMask=0;return c;}
public:
 explicit mixer_dsp(const dsp_preset& p):s(load(p)){if(!s.neural||s.stereoBypass)cmx::neuralWorkerCache.clear();}
 ~mixer_dsp(){try{release_neural_worker();}catch(...){neuralSession.reset();}}
 static GUID g_get_guid(){return mixer_guid;}
 static void g_get_name(pfc::string_base& out){out="Channel Mixer Extended";}
 static bool g_get_default_preset(dsp_preset& out){save(cmx::factoryLayout(10),out);return true;}
 static bool g_have_config_popup(){return true;}
 static void g_show_config_popup(const dsp_preset& p,HWND parent,dsp_preset_edit_callback& cb){
 INITCOMMONCONTROLSEX ic{sizeof(ic),ICC_BAR_CLASSES};InitCommonControlsEx(&ic);
 if(!cmx::registerHud(core_api::get_my_instance())){MessageBoxW(parent,L"Unable to register the analysis window.",L"Channel Mixer Extended",MB_OK|MB_ICONERROR);return;}

 DialogData d{load(p),&cb,dsp_preset_impl(p),dsp_preset_impl(p)};DialogBoxParamW(core_api::get_my_instance(),MAKEINTRESOURCEW(101),parent,dialog,reinterpret_cast<LPARAM>(&d));
 }
 bool apply_preset(const dsp_preset& p) override {if(p.get_owner()!=mixer_guid)return false;auto cfg=load(p);std::lock_guard<std::mutex> lock(settingsMutex);pendingSettings=cfg;return true;}
 bool on_chunk(audio_chunk* chunk,abort_callback& abort) override {
  return cmx::guardedDspCall([&]{abort.check();bool keep=process_chunk(chunk,abort);abort.check();return keep;},[&]{reset_discontinuity("interrupted chunk");});
 }
 bool process_chunk(audio_chunk* chunk,abort_callback& abort){
  auto start=std::chrono::steady_clock::now();
  accept_pending(abort);
  const auto mask=chunk->get_channel_config();
  auto route=cmx::route(chunk->get_channels(),mask,s.quad);
  auto fs=chunk->get_srate();if(fs<8000||fs>384000){drain_neural(abort);drain_spectral(abort);reset_discontinuity("unsupported format");return true;}
  if(layout!=mask||rate!=fs){if(layout||rate){drain_neural(abort);drain_spectral(abort);reset_discontinuity("format change",false);}layout=mask;rate=fs;}
  if(s.stereoBypass){analysis.provenance(mask,0,0);analysis.process(chunk->get_data(),chunk->get_sample_count(),chunk->get_channels(),mask,fs,false,s.limitCeiling,s.limitRelease,0,meterTimeline.begin());meterTimeline.advance(chunk->get_sample_count(),fs);analysis.publish(0);return true;}
  if(s.neural&&route==cmx::Route::stereo&&fs<=192000){
   return process_neural(chunk,abort);
  }
  
  bool embedded=s.quad&&cmx::quadContainer(mask)&&(s.quadForce||(s.quadAuto&&detector.inspect(chunk->get_data(),chunk->get_sample_count(),chunk->get_channels(),mask,fs)));
  if(embedded)route=(mask&0x600)?cmx::Route::quadSide:cmx::Route::quadBack;
  bool quad=route==cmx::Route::quadBack||route==cmx::Route::quadSide; if(quad!=lastQuad){engine.reset();stage.reset();lastQuad=quad;}
  const bool enhance=s.neural&&s.neuralQuad&&quad&&fs<=192000;
  if(enhance!=quadNeuralActive){drain_neural(abort);reset_neural();stage.reset();engine.reset();quadNeuralActive=enhance;quadInputMask=enhance?mask:0;}
  if(enhance)return process_neural(chunk,abort);
  bool native=route==cmx::Route::bypass;
  if(s.neural)cmx::neuralStatus.store(quad?cmx::NeuralStatus::nativeQuad:native?cmx::NeuralStatus::nativeMultichannel:cmx::NeuralStatus::unsupported);
  unsigned outMask=native?mask:cmx::outputMask(route);
  bool nativeHeight=native&&s.heights&&s.heightNative&&chunk->get_channels()==6&&(mask==cmx::surroundSideMask||mask==cmx::surroundBackMask);
  bool heights=(!native&&s.heights)||nativeHeight;
  bool addLfe=native&&s.sub&&s.nativeLfe&&(mask==0x37||mask==0x607);if(addLfe)outMask|=8;
  if(heights)outMask=cmx::surroundSideMask|cmx::heightMask;
  unsigned count=0;for(unsigned b=outMask;b;b&=b-1)++count;
  bool useSpectral=route==cmx::Route::stereo&&s.spectral;
  if(spectral&&(!useSpectral||spectralSize!=s.spSize||spectralMask!=outMask)){drain_spectral(abort);stage.reset();engine.reset();}
  if(useSpectral&&!spectral){spectral=std::make_unique<cmx::Hybrid>(fs,s);spectralSize=s.spSize;spectralMask=outMask;spectralPending=0;stage.reset();}
  if(useSpectral&&changed)spectral->configure(s);
  if(native&&!nativeHeight&&!addLfe&&count!=chunk->get_channels())return true;
  if(!stage||stageMask!=outMask){stage=std::make_unique<cmx::OutputStage>(fs);stageMask=outMask;stage->configure(s,outMask,native||useSpectral,true);changed=false;}
  if(changed){stage->configure(s,outMask,native||useSpectral);changed=false;}
  size_t n=chunk->get_sample_count();auto* in=chunk->get_data();
  auto finish=[&](audio_sample* p,size_t frames){unsigned generated=outMask&~mask,processed=0;if(quad){generated|=4;if(s.sub)generated|=8;processed|=3;if(heights)generated|=cmx::heightMask;if((mask&0x30)&&(outMask&0x600))generated&=~0x600;if(!s.sub)generated&=~8;}else if(!native){generated=outMask&~3;processed=3;if(!s.sub)generated&=~8;}else if(nativeHeight){generated|=cmx::heightMask;if(mask&0x30)generated&=~0x600;}if(nativeHeight&&s.hRemoval>0)processed|=outMask&0x603;analysis.provenance(mask,generated,processed);analyze(p,frames,count,outMask,fs);analysis.publish(std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()*fs/(std::max)(size_t(1),n));};
  if(useSpectral){output.clear();output.reserve(n*count);for(size_t i=0;i<n;i++){if((i&255)==0)abort.check();auto y=spectral->tick(in[2*i],in[2*i+1]);stage->advance();if(spectralPending<spectral->latency()){++spectralPending;continue;}for(unsigned j=0;j<count;j++)output.push_back(audio_sample(stage->apply(y[j],int(j))));}if(output.empty())return false;finish(output.data(),output.size()/count);chunk->set_data(output.data(),output.size()/count,count,fs,outMask);return true;}
  if(native&&!nativeHeight&&!addLfe){std::array<int,32> map{};unsigned j=0;for(unsigned b=1;b;b<<=1)if(mask&b)map[j++]=cmx::slot(b,mask);for(size_t i=0;i<n;i++){if((i&4095)==0)abort.check();stage->advance();for(unsigned k=0;k<count;k++)in[i*count+k]=audio_sample(stage->apply(in[i*count+k],map[k]));}finish(in,n);return true;}
  if(addLfe){if(bassCut!=s.cutoff||bassSlope!=s.slope){nativeBass.design(fs,s.cutoff,false,s.slope);bassCut=s.cutoff;bassSlope=s.slope;}output.resize(n*6);for(size_t i=0;i<n;i++){if((i&4095)==0)abort.check();auto f=in+i*5;double sum=0;unsigned num=0;for(unsigned j=0;j<5;j++)if(s.bassSources&(1u<<j)){sum+=f[j];++num;}double bass=nativeBass.tick(num?sum/num:0)*std::pow(10.,s.subGainDb/20);stage->advance();for(unsigned j=0;j<6;j++)output[i*6+j]=audio_sample(stage->apply(j==3?bass:f[j<3?j:j-1],int(j)));}finish(output.data(),n);chunk->set_data(output.data(),n,6,fs,outMask);return true;}
  if(!native&&!engine)engine=std::make_unique<cmx::LiveMixer>(fs,engine_settings());
  if(n>output.max_size()/count)throw std::bad_alloc();output.resize(n*count);
  for(size_t i=0;i<n;++i){if((i&4095)==0)abort.check();auto k=i*chunk->get_channels();cmx::Frame y{};if(nativeHeight){for(int j=0;j<6;j++)y[j]=in[i*6+j];}else y=engine->tick(in[k],in[k+1],quad,quad?in[k+cmx::channelIndex(mask,mask&0x600?512:16)]:0,quad?in[k+cmx::channelIndex(mask,mask&0x600?1024:32)]:0);stage->advance();if(heights){auto z=stage->process(y);for(int j=0;j<4;j++){output[i*count+6+j]=audio_sample(z.top[j]);y[j<2?j:j+2]-=z.removed[j];}}for(size_t j=0;j<6;++j)output[i*count+j]=audio_sample(stage->apply(y[j],int(j)));}
  finish(output.data(),n);chunk->set_data(output.data(),n,count,fs,outMask);return true;
 }
 void reset_discontinuity(const char* /*reason*/,bool cold=true){
  if(cold){meterTimeline.reset();if(s.neural&&!s.stereoBypass)coldAfterFlush=true;}
  reset_neural(!coldAfterFlush&&s.neural&&!s.stereoBypass);detector.reset();bassCut=0;lastQuad=false;analysis.reset();spectral.reset();spectralPending=0;engine.reset();stage.reset();stageMask=0;changed=true;rate=0;layout=0;

 }
 void flush() override {reset_discontinuity("host flush");}
 void on_endofplayback(abort_callback& a) override {cmx::guardedDspCall([&]{a.check();drain_neural(a);drain_spectral(a);a.check();stage.reset();neuralMix.reset();release_neural_worker();update_neural_buffer();},[&]{reset_discontinuity("interrupted end of playback");});}
 void on_endoftrack(abort_callback& a) override {cmx::guardedDspCall([&]{a.check();drain_neural(a);a.check();detector.reset();neuralMix.reset();quadMix.reset();if(neuralFailed){neuralFailed=false;cmx::neuralStatus.store(cmx::NeuralStatus::idle);}},[&]{reset_discontinuity("interrupted track end");});}
 double get_latency(){return rate?double(spectralPending+neuralPending.load())/rate:0;}
 bool need_track_change_mark(){return true;}
};
static dsp_factory_t<mixer_dsp> factory;
// Explicit cleanup before DLL unload, not from a loader-lock destructor.
class cmx_worker_shutdown : public initquit {public:void on_quit() override {cmx::neuralWorkerCache.shutdown();}};
static initquit_factory_t<cmx_worker_shutdown> cmx_worker_shutdown_factory;
