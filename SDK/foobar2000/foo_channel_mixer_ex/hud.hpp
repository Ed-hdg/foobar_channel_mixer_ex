#pragma once
#include <windows.h>
#include <windowsx.h>
#include <string>
#include "analysis_stage.hpp"
#include "height.hpp"
#include "neural_mix.hpp"
#include "group_levels.hpp"
namespace cmx {
constexpr UINT hudToggle=WM_APP+91, hudClosed=WM_APP+92, hudTrim=WM_APP+93, hudInstrumentGet=WM_APP+94, hudInstrumentSet=WM_APP+95, hudGroupSet=WM_APP+96;
inline constexpr wchar_t hudClass[]=L"CMX_Analysis_HUD_041";
struct HudState { visualisation_stream::ptr vis; audio_chunk_impl visChunk; bool sdkClock=false,playbackMaster=false; double lastAbsolute=-1; HWND owner{}; bool floating=false; AnalysisSnapshot a; std::array<MeterBallistics,32> meters{}; uint64_t epoch=0; MeterReadCursor masterCursor, instrumentCursor; HDC back{}; HBITMAP bitmap{}; HGDIOBJ oldBitmap{}; HFONT font{}; int bitmapWidth=0, bitmapHeight=0; unsigned selected=0; bool dragging=false; int groupDragging=-1; int instrument=-1; bool fxView=false; bool instrumentStatus=false; unsigned instrumentSelected=1; std::array<std::array<MeterBallistics,10>,7> instrumentDisplay{},directDisplay{},fxDisplay{}; uint64_t instrumentEpoch=0;  std::chrono::steady_clock::time_point lastUpdate{}; };
inline const wchar_t* speakerName(unsigned bit){switch(bit){case 1:return L"FL";case 2:return L"FR";case 4:return L"C";case 8:return L"LFE";case 16:return L"BL";case 32:return L"BR";case 512:return L"SL";case 1024:return L"SR";case 4096:return L"TFL";case 16384:return L"TFR";case 32768:return L"TRL";case 131072:return L"TRR";default:return L"Other";}}
inline int hudGroup(int s){return s<0?-1:s<2?0:s==2?1:s==3?5:s<6||s>=10?2:s<8?3:4;}
inline double meterDb(double x){return 20*std::log10((std::max)(1e-6,x));}
inline int meterY(double x,int top,int height,double floor=-60){return top+int(height*(1-std::clamp((meterDb(x)-floor)/-floor,0.,1.)));}
inline void hudRect(HDC dc,int x,int y,int w,int h,COLORREF c){if(w<=0||h<=0)return;RECT r{x,y,x+w,y+h};HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);}
inline void hudText(HDC dc,int x,int y,const wchar_t* s,COLORREF c=RGB(221,229,238)){SetTextColor(dc,c);TextOutW(dc,x,y,s,int(wcslen(s)));}
inline void hudLine(HDC dc,int x,int y,int x2,int y2,COLORREF c){HPEN p=CreatePen(PS_SOLID,1,c);auto old=SelectObject(dc,p);MoveToEx(dc,x,y,nullptr);LineTo(dc,x2,y2);SelectObject(dc,old);DeleteObject(p);}
inline constexpr int speakerX[]={105,535,320,600,105,535,220,420,220,420,105,535};
inline constexpr int speakerY[]={110,110,110,200,265,265,185,185,315,315,405,405};
inline int hudSpeakerY(int k,unsigned present){return (k==4||k==5)&&!(present&0xc00)?405:speakerY[k];}
inline constexpr int trimField[]={21,22,23,24,25,26,42,43,44,45,46,47};
inline RECT speakerOuterRect(int x,int y){return RECT{x-49,y-17,x+49,y+32};}
inline RECT speakerInnerRect(int x,int y){return RECT{x-47,y-15,x+47,y+30};}
inline RECT soloButtonRect(int x,int y){return RECT{x+12,y-13,x+24,y-1};}
inline RECT muteButtonRect(int x,int y){return RECT{x+27,y-13,x+39,y-1};}
inline bool hudPointIn(const RECT& r,int x,int y){return x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom;}
// Main-thread only. The SDK clock is relative to the last playback start/seek.
inline bool getPlaybackClock(HudState& s,double& t){
 try{
  if(!s.vis.is_valid()){
   visualisation_manager::get()->create_stream(s.vis,visualisation_manager::KStreamFlagNewFFT);
   visualisation_stream_v2::ptr v2;if(v2 &= s.vis)v2->request_backlog(7.);
  }
  return s.vis.is_valid()&&s.vis->get_absolute_time(t)&&std::isfinite(t)&&t>=0;
 }catch(...){return false;}
}
// Prefer actual playback PCM when the SDK supplies the full channel layout.
// Never pretend a stereo/downmixed visualization represents all 10 speakers.
inline bool getPlaybackMaster(HudState& s,double target,AnalysisSnapshot& f){
 if(!s.sdkClock||!s.vis.is_valid()||target<0||!s.a.mask)return false;
 try{
  if(!s.vis->get_chunk_absolute(s.visChunk,(std::max)(0.,target-1./120.),1./60.))return false;
  const auto& c=s.visChunk;unsigned count=c.get_channels();size_t n=c.get_sample_count();
  if(!n||!count||count>32||c.get_channel_config()!=s.a.mask||count!=s.a.count)return false;
  f=s.a;f.peak={};f.rms={};const auto* data=c.get_data();
  for(size_t i=0;i<n;i++)for(unsigned j=0;j<count;j++){double x=double(data[i*count+j]);f.peak[j]=(std::max)(f.peak[j],std::abs(x));f.rms[j]+=x*x;}
  for(unsigned j=0;j<count;j++)f.rms[j]=std::sqrt(f.rms[j]/n);
  return true;
 }catch(...){return false;}
}
inline void updateHud(HudState& s){
 auto now=std::chrono::steady_clock::now();double dt=s.lastUpdate.time_since_epoch().count()?std::chrono::duration<double>(now-s.lastUpdate).count():1./60.;s.lastUpdate=now;
 const auto transport=meterClock.get();const int delay=meterDelayMs.load();
 bool active=transport.playing&&!transport.paused,masterValid=false,instrumentValid=false;
 double absolute=0;bool sdk=active&&getPlaybackClock(s,absolute);
 if(active&&(sdk!=s.sdkClock||(sdk&&s.lastAbsolute>=0&&absolute+.05<s.lastAbsolute))){s.masterCursor.reset();s.instrumentCursor.reset();s.meters={};s.instrumentDisplay={};s.directDisplay={};s.fxDisplay={};}
 if(active){s.sdkClock=sdk;s.lastAbsolute=sdk?absolute:-1;}
 const double target=meterTarget(absolute,sdk,transport.time,delay,meterWallOrigin.load());
 // Copy only due frames under the locks; visualization and GDI stay outside.
 std::array<AnalysisSnapshot,16> master{};unsigned nm=0;bool masterJump=false;
 std::array<InstrumentMeterSnapshot,16> instruments{};unsigned ni=0;bool instrumentJump=false;
 {std::unique_lock<std::mutex> l(analysisMutex,std::try_to_lock);if(l.owns_lock()){
  if(s.epoch!=meterEpoch){s.epoch=meterEpoch;s.a={};s.meters={};s.masterCursor.reset();}
  if(latestAnalysis.mask&&s.a.mask!=latestAnalysis.mask){s.a=latestAnalysis;s.meters={};}
  if(active&&target>=0)masterValid=readMeterHistory(analysisFrames,s.masterCursor,target,delay,[&](const AnalysisSnapshot& f,bool jump){masterJump|=jump;if(nm<master.size())master[nm++]=f;});
 }}
 {std::unique_lock<std::mutex> l(instrumentMeterMutex,std::try_to_lock);if(l.owns_lock()){
  if(s.instrumentEpoch!=instrumentMeterEpoch){s.instrumentEpoch=instrumentMeterEpoch;s.instrumentDisplay={};s.directDisplay={};s.fxDisplay={};s.instrumentCursor.reset();}
  if(active&&target>=0)instrumentValid=readMeterHistory(instrumentMeterQueue,s.instrumentCursor,target,delay,[&](const InstrumentMeterSnapshot& f,bool jump){instrumentJump|=jump;if(ni<instruments.size())instruments[ni++]=f;});
 }}
 if(!transport.playing){s.meters={};s.instrumentDisplay={};s.directDisplay={};s.fxDisplay={};s.masterCursor.reset();s.instrumentCursor.reset();s.lastAbsolute=-1;s.playbackMaster=false;return;}
 AnalysisSnapshot audible{};bool pcm=active&&getPlaybackMaster(s,target,audible);
 if(active&&pcm!=s.playbackMaster){s.meters={};if(!pcm){s.masterCursor.reset();masterValid=false;nm=0;}}
 if(active)s.playbackMaster=pcm;
 if(pcm){s.a=audible;for(unsigned j=0;j<32;j++)s.meters[j].update(audible.peak[j],audible.rms[j],dt);masterValid=true;}
 else{
  if(masterJump)s.meters={};
  for(unsigned i=0;i<nm;++i){const auto& f=master[i];if(s.a.mask!=f.mask)s.meters={};s.a=f;for(unsigned j=0;j<32;j++)s.meters[j].update(f.peak[j],f.rms[j],1./60.);}
 }
 if(instrumentJump){s.instrumentDisplay={};s.directDisplay={};s.fxDisplay={};}
 for(unsigned i=0;i<ni;++i){const auto& f=instruments[i];for(unsigned k=0;k<7;k++)for(unsigned j=0;j<10;j++){s.instrumentDisplay[k][j].update(f.peak[k][j],f.rms[k][j],1./60.);s.directDisplay[k][j].update(f.directPeak[k][j],f.directRms[k][j],1./60.);s.fxDisplay[k][j].update(f.fxPeak[k][j],f.fxRms[k][j],1./60.);}}
 // Pause still decays immediately. No DSP scheduling or audio changes.
 if(!masterValid)for(auto& m:s.meters)m.update(0,0,dt);
 if(!instrumentValid)for(auto* d:{&s.instrumentDisplay,&s.directDisplay,&s.fxDisplay})for(auto& row:*d)for(auto& m:row)m.update(0,0,dt);
 if(transport.paused){s.masterCursor.reset();s.instrumentCursor.reset();}
}
inline constexpr const wchar_t* instrumentNames[]={L"Drums",L"Bass",L"Other",L"Vocals",L"Guitar",L"Piano",L"Residual"};
inline constexpr const wchar_t* instrumentChannels[]={L"FL",L"FR",L"C",L"LFE",L"SL",L"SR",L"TFL",L"TFR",L"TRL",L"TRR"};
inline constexpr int instrumentOrder[]={3,1,0,4,5,2,6};
inline unsigned instrumentAvailable(const Settings& c){return c.neuralSix?127u:79u;}
inline bool instrumentGet(HudState& s,Settings& c){return SendMessageW(s.owner,hudInstrumentGet,0,reinterpret_cast<LPARAM>(&c))!=0;}
inline void instrumentSet(HudState& s,const Settings& c){SendMessageW(s.owner,hudInstrumentSet,0,reinterpret_cast<LPARAM>(&c));}
inline void paintInstrument(HDC dc,HudState& s,const Settings& c){
 const COLORREF bg=RGB(19,25,35),panel=RGB(29,38,51),grid=RGB(56,69,83),muted=RGB(139,156,173),blue=RGB(85,155,230);
 hudRect(dc,0,0,1000,470,bg);SetBkMode(dc,TRANSPARENT);hudText(dc,15,8,L"SPATIAL MIXER / INSTRUMENT SENDS");
 hudText(dc,15,29,L"Send % before group gains; meters show peak / RMS before master trims / limiter.",muted);
 hudText(dc,15,49,L"Direct / Extracted FX: independent sends when Dual bus is enabled in Instrument FX.",muted);
 hudRect(dc,18,72,640,370,panel);hudRect(dc,260,80,120,4,muted);hudText(dc,294,250,L"Listener",muted);
 int k=s.instrument;bool dual=c.dualBus[k];if(!dual)s.fxView=false;bool fx=s.fxView;const COLORREF busColor=fx?RGB(72,180,154):blue;const auto& sends=fx?c.fxSends:c.instrumentSends;unsigned bit=1u<<(k+(fx?7:0));wchar_t t[128];
 for(int j=0;j<10;j++){
  int x=speakerX[j],y=hudSpeakerY(j,0);bool active=j==3?c.sub:j<6||c.heights;
  hudRect(dc,x-49,y-17,98,49,s.instrumentSelected&(1u<<j)?RGB(225,230,240):grid);hudRect(dc,x-47,y-15,94,45,panel);
  hudText(dc,x-43,y-13,instrumentChannels[j],active?busColor:muted);swprintf_s(t,128,L"%d%%",int(std::lround(sends[k][j]*100)));hudText(dc,x-43,y+1,t,active?RGB(225,230,240):muted);
  hudRect(dc,x-43,y+19,86,8,grid);const auto& m=dual?(fx?s.fxDisplay[k][j]:s.directDisplay[k][j]):s.instrumentDisplay[k][j];double peak=active?std::clamp((meterDb(m.peak)+60)/60,0.,1.):0,rms=active?std::clamp((meterDb(m.rms)+60)/60,0.,1.):0,hold=active?std::clamp((meterDb(m.hold)+60)/60,0.,1.):0;hudRect(dc,x-43,y+19,int(86*peak),8,RGB(41,118,101));hudRect(dc,x-43,y+19,int(86*rms),8,busColor);if(hold>0)hudRect(dc,x-43+int(84*hold),y+18,2,10,RGB(225,230,240));
 }
 auto button=[&](int x,int y,int w,const wchar_t* label,bool on,bool enabled=true){hudRect(dc,x,y,w,23,on?busColor:grid);hudText(dc,x+5,y+4,label,enabled?RGB(225,230,240):muted);};
 button(680,78,280,L"Master (channel trims / S / M)",false);
 for(int j=0;j<7;j++){int row=instrumentOrder[j];int bx=680+(j%2)*142,by=108+(j/2)*27;button(bx,by,138,instrumentNames[row],row==k,(instrumentAvailable(c)&(1u<<row))!=0);unsigned bit=1u<<row,active=activeBusMask(c,instrumentAvailable(c));if((c.instrumentSolo&bit)||(c.busSolo&active&(bit|(bit<<7))))hudText(dc,bx+104,by+4,L"S",RGB(224,180,90));if((c.instrumentMute&bit)||(c.busMute&active&(bit|(bit<<7))))hudText(dc,bx+120,by+4,L"M",RGB(220,92,92));}
 button(680,216,135,L"Direct",!fx);button(825,216,135,L"Extracted FX",fx,dual);
 button(680,246,135,dual?L"Solo bus":L"Solo instrument",dual?(c.busSolo&bit)!=0:(c.instrumentSolo&(1u<<k))!=0);button(825,246,135,dual?L"Mute bus":L"Mute instrument",dual?(c.busMute&bit)!=0:(c.instrumentMute&(1u<<k))!=0);
 button(680,275,138,L"Reset sends",false);button(824,275,136,L"Clear all S / M",false);
 hudText(dc,680,301,dual?(fx?(getInstrumentFX(c,k).enabled?L"Extracted FX bus":L"FX disabled in Instrument FX"):L"Direct bus (subtraction optional)"):L"Legacy - enable Dual bus in FX",muted);
 hudText(dc,680,318,L"Selected send (0 to 200%)",muted);hudRect(dc,680,342,280,8,grid);
 for(int j=0;j<10;j++)if(s.instrumentSelected&(1u<<j)){hudRect(dc,680+int(sends[k][j]*140)-3,337,6,18,RGB(224,230,240));break;}
 hudText(dc,680,371,L"Click / Ctrl: select / multi-select",muted);hudText(dc,680,391,L"Wheel: send +/- 1%",muted);hudText(dc,680,411,L"Gray channel: disabled in master",muted);
 swprintf_s(t,128,L"%ls clock | Offset %+d ms | Direct / FX before master",s.sdkClock?L"Playback":L"Estimated",meterDelayMs.load());hudText(dc,15,450,t,muted);
}
// Right-side Master panel: same preset masks as the Instrument Mixer.
inline unsigned countFlags(unsigned v){unsigned n=0;for(;v;v&=v-1)++n;return n;}
inline void paintInstrumentStatus(HDC dc,const Settings& c){
 const COLORREF muted=RGB(139,156,173),grid=RGB(56,69,83),yellow=RGB(224,180,90),red=RGB(220,92,92),blue=RGB(85,155,230),green=RGB(72,180,154);
 unsigned available=instrumentAvailable(c),mask=activeBusMask(c,available);
 hudText(dc,680,78,L"INSTRUMENT STATUS");hudText(dc,770,100,L"Whole",muted);hudText(dc,835,100,L"Direct",blue);hudText(dc,900,100,L"FX",green);
 for(int j=0;j<7;j++){unsigned k=instrumentOrder[j],bit=1u<<k;int y=122+j*29;bool av=(available&bit)!=0;
  hudText(dc,680,y+4,instrumentNames[k],av?RGB(225,230,240):muted);
  for(int col=0;col<3;col++){unsigned b=col==2?bit<<7:bit;bool enabled=av&&(col==0||(c.dualBus[k]&&(mask&b)));unsigned solo=col==0?c.instrumentSolo:c.busSolo,mute=col==0?c.instrumentMute:c.busMute;
   bool allowed=instrumentAllowed(c,available,k)&&(col==0?(busAllowed(c,mask,bit)||busAllowed(c,mask,bit<<7)):busAllowed(c,mask,b));int x=770+col*65;
   for(int q=0;q<2;q++){bool on=((q==0?solo:mute)&b)!=0;COLORREF bg=!enabled?RGB(35,42,52):on?(q==0?yellow:red):allowed?grid:RGB(70,76,85);hudRect(dc,x+q*27,y,24,23,bg);hudText(dc,x+q*27+8,y+4,q==0?L"S":L"M",!enabled?muted:on&&q==0?RGB(25,29,35):RGB(225,230,240));}
  }
 }
 hudRect(dc,680,332,280,25,grid);hudText(dc,689,337,L"Clear all instrument Solo / Mute");
 hudText(dc,680,365,L"Yellow: Solo | Red: Mute | Gray: inactive",muted);
 hudText(dc,680,385,L"Whole controls both buses; FX needs extraction.",muted);
}
inline void paintHud(HDC dc,HudState& s){Settings cfg;if(instrumentGet(s,cfg)&&cfg.neural&&s.instrument>=0&&(instrumentAvailable(cfg)&(1u<<s.instrument))){paintInstrument(dc,s,cfg);return;}s.instrument=-1;if(!cfg.neural)s.instrumentStatus=false;const COLORREF bg=RGB(19,25,35),panel=RGB(29,38,51),grid=RGB(56,69,83),muted=RGB(139,156,173),btnOff=RGB(46,56,69),soloOn=RGB(224,180,90),muteOn=RGB(220,92,92);
 hudRect(dc,0,0,1000,470,bg);SetBkMode(dc,TRANSPARENT);hudText(dc,15,8,L"SPATIAL MIXER   /   INPUT AND OUTPUT");
 wchar_t t[256];std::wstring input=L"Native input: ",output=L"DSP output: ";for(unsigned b=1;b;b<<=1){if(s.a.inputMask&b){input+=speakerName(b);input+=L" ";}if(s.a.mask&b){output+=speakerName(b);output+=L" ";}}hudText(dc,15,28,input.c_str());hudText(dc,15,48,output.c_str());hudRect(dc,18,72,640,370,panel);hudRect(dc,260,80,120,4,muted);hudText(dc,294,250,L"Listener",muted);
 unsigned j=0;for(unsigned b=1;b;b<<=1)if(s.a.mask&b){int k=slot(b,s.a.mask);if(k>=0){int x=speakerX[k],y=speakerY[k];y=hudSpeakerY(k,slots(s.a.mask));COLORREF color=(!(s.a.inputMask&b)&&!(s.a.generated&b)&&!(s.a.processed&b)&&!(b&0x600))?RGB(100,110,125):(s.a.generated&b)?RGB(85,155,230):(s.a.processed&b)?RGB(224,180,90):RGB(75,196,145);bool solo=IsDlgButtonChecked(s.owner,k<6?1700+k:1900+k)==BST_CHECKED,mute=IsDlgButtonChecked(s.owner,k<6?1710+k:1920+k)==BST_CHECKED;RECT outer=speakerOuterRect(x,y),inner=speakerInnerRect(x,y),sRect=soloButtonRect(x,y),mRect=muteButtonRect(x,y);hudRect(dc,outer.left,outer.top,outer.right-outer.left,outer.bottom-outer.top,s.selected&(1u<<k)?RGB(225,230,240):grid);hudRect(dc,inner.left,inner.top,inner.right-inner.left,inner.bottom-inner.top,panel);hudText(dc,x-43,y-13,speakerName(b),color);int trim=int(GetDlgItemInt(s.owner,1000+trimField[k],nullptr,TRUE));swprintf_s(t,256,L"%+d dB",trim);hudText(dc,x-43,y+1,t,mute?RGB(235,100,90):muted);hudRect(dc,sRect.left,sRect.top,sRect.right-sRect.left,sRect.bottom-sRect.top,solo?soloOn:btnOff);hudRect(dc,mRect.left,mRect.top,mRect.right-mRect.left,mRect.bottom-mRect.top,mute?muteOn:btnOff);hudText(dc,sRect.left+3,sRect.top+1,L"S",solo?RGB(25,29,35):RGB(225,230,240));hudText(dc,mRect.left+2,mRect.top+1,L"M",mute?RGB(25,29,35):RGB(225,230,240));double p=std::clamp((meterDb(s.meters[j].peak)+60)/60,0.,1.),r=std::clamp((meterDb(s.meters[j].rms)+60)/60,0.,1.);hudRect(dc,x-43,y+19,86,8,grid);hudRect(dc,x-43,y+19,int(86*p),8,RGB(41,118,101));hudRect(dc,x-43,y+19,int(86*r),8,color);double hold=std::clamp((meterDb(s.meters[j].hold)+60)/60,0.,1.);if(hold>0)hudRect(dc,x-43+int(84*hold),y+18,2,10,RGB(225,230,240));}++j;}
 if(cfg.neural){unsigned av=instrumentAvailable(cfg),bm=activeBusMask(cfg,av);unsigned ns=countFlags(cfg.instrumentSolo&av)+countFlags(cfg.busSolo&bm),nm=countFlags(cfg.instrumentMute&av)+countFlags(cfg.busMute&bm);swprintf_s(t,256,L"Instrument S: %u   M: %u",ns,nm);hudText(dc,680,8,t,ns?soloOn:nm?muteOn:muted);hudRect(dc,680,29,280,31,grid);hudText(dc,689,37,s.instrumentStatus?L"<< Group volumes / trims":L"Instrument status / Solo / Mute >>");}
 if(s.instrumentStatus&&cfg.neural){paintInstrumentStatus(dc,cfg);}else{
 hudText(dc,680,78,L"GROUP VOLUMES (actual)");
 for(unsigned i=0;i<groupLevels.size();++i){const auto& g=groupLevels[i];int y=100+int(i)*27;int value=groupLevelValue(cfg,i);hudText(dc,680,y,g.label);swprintf_s(t,256,g.scale==100?L"%d%%":L"%+d dB",value);hudText(dc,912,y,t);hudRect(dc,810,y+6,92,6,grid);int x=810+int(std::lround(92.*(value-g.lo)/(g.hi-g.lo)));hudRect(dc,810,y+6,x-810,6,RGB(85,155,230));if(i<6)hudRect(dc,855,y+3,2,12,muted);hudRect(dc,x-3,y+1,6,16,RGB(224,230,240));}
 hudRect(dc,680,292,280,23,grid);hudText(dc,688,296,L"Reset group volumes");
 hudText(dc,680,322,L"Selected trim (-30 to +12 dB)",muted);hudRect(dc,680,348,280,8,grid);int first=-1;for(int k=0;k<12;k++)if(s.selected&(1u<<k)){first=k;break;}if(first>=0){int v=int(GetDlgItemInt(s.owner,1000+trimField[first],nullptr,TRUE));hudRect(dc,680+int((v+30)*280./42)-3,343,6,18,RGB(224,230,240));}
 hudRect(dc,680,370,138,24,grid);hudText(dc,686,374,L"Reset selected trim");hudRect(dc,824,370,136,24,grid);hudText(dc,831,374,L"Clear Solo / Mute");
 }
 if(cfg.neural){hudRect(dc,680,403,280,29,grid);hudText(dc,690,410,L"Instrument Spatial Mixer >>");}
 hudText(dc,192,355,L"Click / Ctrl: select / multi-select",muted);hudText(dc,192,374,L"Wheel: trim +/- 1 dB | S: Solo | M: Mute",muted);
 swprintf_s(t,256,L"%ls | Offset %+d ms | GR %.1f dB",s.playbackMaster?L"Playback PCM":s.sdkClock?L"Playback clock":L"Estimated clock",meterDelayMs.load(),s.a.reduction);hudText(dc,15,450,t,muted);
 hudText(dc,395,450,L"Native",RGB(75,196,145));hudText(dc,452,450,L"Processed",RGB(224,180,90));hudText(dc,532,450,L"Generated",RGB(85,155,230));

}
inline RECT hudViewport(const RECT& r){int w=r.right-r.left,h=r.bottom-r.top;int vw=(std::min)(w,int(h*1000./470)),vh=(std::min)(h,int(w*470./1000));return RECT{(w-vw)/2,(h-vh)/2,(w+vw)/2,(h+vh)/2};}
inline void hudReleaseGraphics(HudState& s){if(s.back&&s.oldBitmap)SelectObject(s.back,s.oldBitmap);if(s.bitmap)DeleteObject(s.bitmap);if(s.font)DeleteObject(s.font);if(s.back)DeleteDC(s.back);s.back=nullptr;s.bitmap=nullptr;s.oldBitmap=nullptr;s.font=nullptr;s.bitmapWidth=0;s.bitmapHeight=0;}
inline LRESULT CALLBACK hudProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){auto* s=reinterpret_cast<HudState*>(GetWindowLongPtrW(w,GWLP_USERDATA));if(msg==WM_CREATE){auto* cs=reinterpret_cast<CREATESTRUCTW*>(lp);s=new HudState;s->owner=cs->hwndParent;s->floating=(cs->style&WS_CHILD)==0;SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));SetTimer(w,1,16,nullptr);return 0;}if(!s)return DefWindowProcW(w,msg,wp,lp);
 switch(msg){case WM_TIMER:{bool visible=IsWindowVisible(w)&&!IsIconic(GetAncestor(w,GA_ROOT));if(visible){updateHud(*s);InvalidateRect(w,nullptr,FALSE);}else if(s->vis.is_valid()){s->vis.release();}return 0;}case WM_SHOWWINDOW:if(wp){s->lastUpdate={};s->masterCursor.reset();s->instrumentCursor.reset();}else if(s->vis.is_valid()){s->vis.release();}break;case WM_ERASEBKGND:return 1;case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);RECT r;GetClientRect(w,&r);
 if(r.right>0&&r.bottom>0){
  // Allocate at actual client pixel dimensions, never stretch a rasterized HUD.
  if(!s->back||s->bitmapWidth!=r.right||s->bitmapHeight!=r.bottom){
   hudReleaseGraphics(*s);s->back=CreateCompatibleDC(dc);
   s->bitmap=CreateCompatibleBitmap(dc,r.right,r.bottom);
   s->font=CreateFontW(-13,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
   if(s->back&&s->bitmap){s->oldBitmap=SelectObject(s->back,s->bitmap);s->bitmapWidth=r.right;s->bitmapHeight=r.bottom;}else hudReleaseGraphics(*s);
  }
  auto v=hudViewport(r);
  if(s->back&&v.right>v.left&&v.bottom>v.top){
   // Draw margins and content in one offscreen surface. GDI maps logical
   // coordinates before rasterizing text, lines and rectangles.
   SetMapMode(s->back,MM_TEXT);hudRect(s->back,0,0,r.right,r.bottom,RGB(19,25,35));
   int saved=SaveDC(s->back);
   if(saved){
    SetMapMode(s->back,MM_ANISOTROPIC);
    SetWindowExtEx(s->back,1000,470,nullptr);
    SetViewportExtEx(s->back,v.right-v.left,v.bottom-v.top,nullptr);
    SetViewportOrgEx(s->back,v.left,v.top,nullptr);
    if(s->font)SelectObject(s->back,s->font);
    paintHud(s->back,*s);
    RestoreDC(s->back,saved);
    BitBlt(dc,0,0,r.right,r.bottom,s->back,0,0,SRCCOPY);
   }
  }
 }EndPaint(w,&ps);return 0;}
 case WM_LBUTTONUP:if(s->dragging||s->groupDragging>=0){s->dragging=false;s->groupDragging=-1;ReleaseCapture();}return 0;case WM_CAPTURECHANGED:s->dragging=false;s->groupDragging=-1;return 0;
 case WM_MOUSEMOVE:if(!s->dragging&&s->groupDragging<0)return 0;[[fallthrough]];
 case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:case WM_RBUTTONDOWN:case WM_MOUSEWHEEL:{RECT r;GetClientRect(w,&r);if(!r.right||!r.bottom)return 0;POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};if(msg==WM_MOUSEWHEEL)ScreenToClient(w,&p);auto v=hudViewport(r);if(v.right==v.left||v.bottom==v.top)return 0;int x=(p.x-v.left)*1000/(v.right-v.left),y=(p.y-v.top)*470/(v.bottom-v.top);Settings cfg;bool neural=instrumentGet(*s,cfg)&&cfg.neural;
 if(!neural){s->instrument=-1;s->instrumentStatus=false;}
 if(neural&&s->instrument<0&&msg==WM_LBUTTONDOWN&&x>=680&&x<960&&y>=29&&y<60){s->instrumentStatus=!s->instrumentStatus;InvalidateRect(w,nullptr,FALSE);return 0;}
 if(neural&&s->instrument<0&&msg==WM_LBUTTONDOWN&&x>=680&&x<960&&y>=403&&y<432){s->instrument=3;InvalidateRect(w,nullptr,FALSE);return 0;}
 if(neural&&s->instrument>=0){
  if(!(instrumentAvailable(cfg)&(1u<<s->instrument)))s->instrument=3;
  int k=s->instrument;bool dual=cfg.dualBus[k];if(!dual)s->fxView=false;bool fx=s->fxView;auto& sends=fx?cfg.fxSends:cfg.instrumentSends;unsigned bit=1u<<(k+(fx?7:0));auto inside=[&](int a,int b,int c,int d){return x>=a&&x<c&&y>=b&&y<d;};
  if((msg==WM_MOUSEMOVE&&s->dragging)||(msg==WM_LBUTTONDOWN&&inside(670,330,970,360))){if(s->instrumentSelected){s->dragging=true;SetCapture(w);double target=std::clamp(double(std::lround((x-680)*200./280))/100.,0.,2.);double delta=0;for(int j=0;j<10;j++)if(s->instrumentSelected&(1u<<j)){delta=target-sends[k][j];break;}for(int j=0;j<10;j++)if(s->instrumentSelected&(1u<<j))sends[k][j]=std::clamp(sends[k][j]+delta,0.,2.);instrumentSet(*s,cfg);}InvalidateRect(w,nullptr,FALSE);return 0;}
  if(msg==WM_LBUTTONDOWN){
   if(inside(680,78,960,101)){s->instrument=-1;InvalidateRect(w,nullptr,FALSE);return 0;}
   for(int j=0;j<7;j++){int a=680+(j%2)*142,b=108+(j/2)*27;if(inside(a,b,a+138,b+23)){int row=instrumentOrder[j];if(instrumentAvailable(cfg)&(1u<<row)){s->instrument=row;}InvalidateRect(w,nullptr,FALSE);return 0;}}
   if(inside(680,216,815,239)){s->fxView=false;InvalidateRect(w,nullptr,FALSE);return 0;}
   else if(inside(825,216,960,239)){if(dual)s->fxView=true;InvalidateRect(w,nullptr,FALSE);return 0;}
   else if(inside(680,246,815,269)){if(dual)cfg.busSolo^=bit;else cfg.instrumentSolo^=1u<<k;}
   else if(inside(825,246,960,269)){if(dual)cfg.busMute^=bit;else cfg.instrumentMute^=1u<<k;}
   else if(inside(680,275,818,298)){sends[k]=fx?defaultFXSends[k]:defaultInstrumentSends[k];}
   else if(inside(824,275,960,298))cfg.instrumentSolo=cfg.instrumentMute=cfg.busSolo=cfg.busMute=0;
   else {for(int j=0;j<10;j++)if(hudPointIn(speakerOuterRect(speakerX[j],hudSpeakerY(j,0)),x,y)){if(wp&MK_CONTROL)s->instrumentSelected^=1u<<j;else s->instrumentSelected=1u<<j;break;}InvalidateRect(w,nullptr,FALSE);return 0;}
   instrumentSet(*s,cfg);InvalidateRect(w,nullptr,FALSE);return 0;
  }
  if(msg==WM_MOUSEWHEEL){for(int j=0;j<10;j++)if(hudPointIn(speakerOuterRect(speakerX[j],hudSpeakerY(j,0)),x,y)){if(!(s->instrumentSelected&(1u<<j)))s->instrumentSelected=1u<<j;for(int q=0;q<10;q++)if(s->instrumentSelected&(1u<<q))sends[k][q]=std::clamp(sends[k][q]+(GET_WHEEL_DELTA_WPARAM(wp)>0?.01:-.01),0.,2.);instrumentSet(*s,cfg);break;}InvalidateRect(w,nullptr,FALSE);return 0;}
  return 0;
 }
 if(neural&&s->instrumentStatus&&x>=680&&x<970&&y>=72){
  if(msg==WM_LBUTTONDOWN){bool changed=false;unsigned av=instrumentAvailable(cfg),mask=activeBusMask(cfg,av);
   if(y>=332&&y<357){clearInstrumentAudition(cfg);changed=true;}
   else for(int j=0;j<7;j++){int rowY=122+j*29;if(y<rowY||y>=rowY+23)continue;unsigned k=instrumentOrder[j],bit=1u<<k;for(int col=0;col<3;col++){int bx=770+col*65;unsigned b=col==2?bit<<7:bit;bool enabled=(av&bit)&&(col==0||(cfg.dualBus[k]&&(mask&b)));if(!enabled)continue;for(int q=0;q<2;q++)if(x>=bx+q*27&&x<bx+q*27+24){auto& flags=col==0?(q==0?cfg.instrumentSolo:cfg.instrumentMute):(q==0?cfg.busSolo:cfg.busMute);flags^=b;changed=true;}}}
   if(changed)instrumentSet(*s,cfg);InvalidateRect(w,nullptr,FALSE);
  }return 0;
 }
 // Independent group gains use the same live preset path.
 if(msg==WM_LBUTTONDOWN&&x>=680&&x<960&&y>=292&&y<315){SendMessageW(s->owner,hudGroupSet,groupLevels.size(),0);InvalidateRect(w,nullptr,FALSE);return 0;}
 if(msg==WM_LBUTTONDOWN&&x>=800&&x<=910){for(unsigned i=0;i<groupLevels.size();++i){int gy=100+int(i)*27;if(y>=gy-3&&y<gy+20){s->groupDragging=int(i);SetCapture(w);break;}}}
 if(s->groupDragging>=0&&(msg==WM_LBUTTONDOWN||msg==WM_MOUSEMOVE)){auto i=unsigned(s->groupDragging);const auto& g=groupLevels[i];int value=std::clamp(int(std::lround(g.lo+(x-810)*(g.hi-g.lo)/92.)),g.lo,g.hi);SendMessageW(s->owner,hudGroupSet,i,value);InvalidateRect(w,nullptr,FALSE);return 0;}
 if(msg==WM_MOUSEWHEEL&&x>=680&&x<960){for(unsigned i=0;i<groupLevels.size();++i){int gy=100+int(i)*27;if(y>=gy-3&&y<gy+20){SendMessageW(s->owner,hudGroupSet,i,groupLevelValue(cfg,i)+(GET_WHEEL_DELTA_WPARAM(wp)>0?1:-1));InvalidateRect(w,nullptr,FALSE);return 0;}}}
 unsigned present=slots(s->a.mask);if((msg==WM_MOUSEMOVE&&s->dragging)||(msg==WM_LBUTTONDOWN&&x>=670&&x<=970&&y>=338&&y<=362)){if(s->selected&present){s->dragging=true;SetCapture(w);int v=std::clamp(int(std::lround((x-680)*42./280))-30,-30,12);SendMessageW(s->owner,hudTrim,s->selected&present,100+v);InvalidateRect(w,nullptr,FALSE);}return 0;}if(msg==WM_LBUTTONDOWN&&x>=680&&x<818&&y>=370&&y<394){SendMessageW(s->owner,hudTrim,s->selected,0);InvalidateRect(w,nullptr,FALSE);return 0;}if(msg==WM_LBUTTONDOWN&&x>=824&&x<960&&y>=370&&y<394){SendMessageW(s->owner,hudTrim,0,200);InvalidateRect(w,nullptr,FALSE);return 0;}for(int k=0;k<12;k++)if(present&(1u<<k)){int sx=speakerX[k],sy=hudSpeakerY(k,present);RECT outer=speakerOuterRect(sx,sy),sRect=soloButtonRect(sx,sy),mRect=muteButtonRect(sx,sy);if(!hudPointIn(outer,x,y))continue;if(msg==WM_LBUTTONDOWN&&hudPointIn(sRect,x,y)){SendMessageW(s->owner,hudToggle,k,0);InvalidateRect(w,nullptr,FALSE);break;}if(msg==WM_LBUTTONDOWN&&hudPointIn(mRect,x,y)){SendMessageW(s->owner,hudToggle,k,1);InvalidateRect(w,nullptr,FALSE);break;}if(msg==WM_RBUTTONDOWN||msg==WM_LBUTTONDBLCLK)SendMessageW(s->owner,hudToggle,k,msg==WM_RBUTTONDOWN);else if(msg==WM_LBUTTONDOWN){if(wp&MK_CONTROL)s->selected^=1u<<k;else s->selected=1u<<k;}else {if(!(s->selected&(1u<<k)))s->selected=1u<<k;SendMessageW(s->owner,hudTrim,s->selected,GET_WHEEL_DELTA_WPARAM(wp)>0?1:-1);}InvalidateRect(w,nullptr,FALSE);break;}return 0;}
 case WM_CLOSE:if(s->floating){DestroyWindow(w);return 0;}break;case WM_DESTROY:KillTimer(w,1);hudReleaseGraphics(*s);if(s->floating&&IsWindow(s->owner))SendMessageW(s->owner,hudClosed,0,0);SetWindowLongPtrW(w,GWLP_USERDATA,0);delete s;return 0;}
 return DefWindowProcW(w,msg,wp,lp);}
inline bool registerHud(HINSTANCE h){WNDCLASSW c{};c.style=CS_DBLCLKS;c.lpfnWndProc=hudProc;c.hInstance=h;c.lpszClassName=hudClass;c.hCursor=LoadCursor(nullptr,IDC_ARROW);return RegisterClassW(&c)!=0||GetLastError()==ERROR_CLASS_ALREADY_EXISTS;}
}
