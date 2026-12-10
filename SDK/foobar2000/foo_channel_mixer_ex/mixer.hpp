#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace cmx {
constexpr double pi=3.14159265358979323846;
using Frame=std::array<double,6>; // FL FR C LFE SL SR
// Rows are stable across models: drums, bass, other, vocals, guitar, piano, residual.
using InstrumentSends=std::array<std::array<double,10>,7>;
inline constexpr InstrumentSends defaultInstrumentSends{{
 {{.85,.85,0,.20,.25,.25,0,0,.12,.12}},
 {{1,1,0,1,0,0,0,0,0,0}},
 {{.75,.75,0,0,.45,.45,.45,.45,.55,.55}},
 {{.60,.60,.80,0,0,0,0,0,0,0}},
 {{.75,.75,0,0,.25,.25,.65,.65,.30,.30}},
 {{.85,.85,0,0,.15,.15,.45,.45,.25,.25}},
 {{1,1,0,0,0,0,0,0,0,0}}
}};
// FX order mirrors the existing vocal controls. Extras are neutral by default.
inline constexpr InstrumentSends defaultFXSends=[] { InstrumentSends a{}; for(auto& r:a)r={{0,0,0,0,.25,.25,.75,.75,.35,.35}}; return a; }();
struct InstrumentFXConfig {
 bool enabled=false;
 std::array<double,11> value{{2,2,1,.65,.9,.35,.25,.75,.35,.2,1}};
 // Hybrid FFT proportion, extra extraction HP/LP (0=bypass), additional center send,
 // transient protection, and delta audition.
 std::array<double,5> extra{{.65,0,0,0,0}};
 bool delta=false;
};
inline constexpr double fxMax[]={2,3,1,1,1,1,1,1,1,1,2};
inline constexpr double fxExtraMax[]={1,2000,20000,1,1};
inline constexpr const char* fxNames[]={"method","fft","direct","extract","protect","remove","surround","topFront","topRear","crossfeed","width"};
inline constexpr const char* fxExtraNames[]={"fftBlend","hpHz","lpHz","centerSend","transient"};
inline constexpr const char* fxStemNames[]={"drums","bass","other","vocals","guitar","piano","residual"};
// Channel FX order: width %, HP Hz, LP Hz, low/mid/high EQ dB, decorrelation %.
using ChannelFXConfig=std::array<double,7>;
inline constexpr const char* channelFXGroups[]={"front","surround","topFront","topRear","center"};
inline constexpr const char* channelFXNames[]={"width","hpHz","lpHz","lowDb","midDb","highDb","decorrelation"};
inline constexpr double channelFXMin[]={0,0,0,-12,-12,-12,0};
inline constexpr double channelFXMax[]={200,2000,20000,12,12,12,100};
inline constexpr ChannelFXConfig channelFXDefault(unsigned k){return {{100,(k==2||k==3)?180.:0.,0,0,0,0,0}};}
inline bool validChannelFX(const ChannelFXConfig& c,unsigned k){for(unsigned j=0;j<7;j++)if(!std::isfinite(c[j])||c[j]<channelFXMin[j]||c[j]>channelFXMax[j]||std::round(c[j])!=c[j])return false;return k!=4||(c[0]==100&&c[6]==0);}
struct Settings {
 double width=1, front=1, center=1, centerRemoval=0, rear=1, frontInRear=0, rearInFront=0, rearWidth=1, rearSeparation=0, selectivity=0, rearBass=0, rearBassHz=150, headroomDb=-6;
 bool adaptive=false, invertRear=false, sub=false, redirect=false;
 double cutoff=80, subGainDb=0;
 int slope=24;
 bool quad=true, multiband=false;
 bool quadAuto=false,quadForce=false,nativeLfe=false; unsigned bassSources=3;
 double band0=1,band1=1,band2=1,band3=1,band4=1,band5=1;
 double trimFL=0,trimFR=0,trimC=0,trimLFE=0,trimSL=0,trimSR=0;
 double remove0=1,remove1=1,remove2=1,remove3=1,remove4=1,remove5=1;
 double steer0=1,steer1=1,steer2=1,steer3=1,steer4=1,steer5=1;
 double decorrelation=0,ambience=0,transient=0;
 unsigned soloMask=0,muteMask=0;
 bool delta=false;
 bool heights=false;
 double heightFront=1,heightRear=1,trimTFL=0,trimTFR=0,trimTRL=0,trimTRR=0,trimBL=0,trimBR=0;
 bool heightAdvanced=false,heightAdaptive=false,heightMultiband=false,heightNative=false;
 double hExtract=1,hRemoval=0,hWidth=1,hSeparation=0,hDecorrelation=1,hAmbience=0,hTransient=0,hHP=180,hLP=20000,hBalance=0;
 double hBand0=1,hBand1=1,hBand2=1,hBand3=1,hBand4=1,hBand5=1;
 bool spectral=false, hybrid=false;
 bool neural=false, neuralSix=true;
 bool neuralQuad=false,quadFFTHeights=true;
 double quadVocalSubtract=0.; // 0..1, independent of center output gain
 bool stereoBypass=false, applyPairWidths=false;
 bool channelFX=false;
 std::array<ChannelFXConfig,5> channelFXGroupsConfig{{channelFXDefault(0),channelFXDefault(1),channelFXDefault(2),channelFXDefault(3),channelFXDefault(4)}};
 // Independent post-mix group gains: front, center, surround, top front, top rear, LFE.
 std::array<double,6> groupGain{{1,1,1,1,1,1}};
 bool vocalFX=false;
 std::array<InstrumentFXConfig,7> instrumentFX{};
 InstrumentSends instrumentSends=defaultInstrumentSends;
 unsigned instrumentSolo=0,instrumentMute=0;
 std::array<bool,7> dualBus{}; // false preserves pre-0.5.14 processing
 InstrumentSends fxSends=defaultFXSends;
 std::array<double,7> fxSubtract{},fxGainDb{};
 unsigned busSolo=0,busMute=0; // direct bits 0..6, extracted bits 7..13

 double vocalMethod=2,vocalFFT=2,vocalLead=1,vocalExtract=.65,vocalProtect=.9,vocalRemove=.35,vocalSurround=.25,vocalTopFront=.75,vocalTopRear=.35,vocalAmbience=.2,vocalWidth=1;
 double hyCenter=1,hyRear=.7,hyFront=.4,hyTopRear=.8;
 double residualFront=0,residualRear=0,residualGuard=.5;
 double spSize=1,spCenter=.5,spRear=.5,spTopFront=1,spTopRear=1,spDirect=.8,spSmooth=.3;
 bool limiter=false;
 double limitCeiling=-1,limitRelease=100;
 // LR2 or LR4
};
inline void seedChannelFX(Settings& s){for(unsigned k=0;k<5;k++)s.channelFXGroupsConfig[k]=channelFXDefault(k);if(s.applyPairWidths){s.channelFXGroupsConfig[0][0]=std::round(s.width*100);s.channelFXGroupsConfig[1][0]=std::round(s.rearWidth*100);s.channelFXGroupsConfig[2][0]=s.channelFXGroupsConfig[3][0]=std::round(s.hWidth*100);}}
// Legacy fields remain on disk for compatibility, but no longer attenuate
// generated groups. The only group fader is the post-mix groupGain.
inline void unityGroupBase(Settings& s){s.front=s.center=s.rear=s.heightFront=s.heightRear=1.;s.subGainDb=0.;}
inline bool hasUnityGroupBase(const Settings& s){return s.front==1.&&s.center==1.&&s.rear==1.&&s.heightFront==1.&&s.heightRear==1.&&s.subGainDb==0.;}
inline void migrateLegacyGroupGains(Settings& s){
 const double base[]={s.front,s.center,s.rear,s.heightFront,s.heightRear,std::pow(10.,s.subGainDb/20.)};
 for(unsigned i=0;i<6;i++)s.groupGain[i]=std::round(std::clamp(s.groupGain[i]*base[i],0.,2.)*100.)/100.;
 unityGroupBase(s);
}
inline InstrumentFXConfig getInstrumentFX(const Settings& s,unsigned k){
 auto c=s.instrumentFX[k];if(k==3){c.enabled=s.vocalFX;c.value={s.vocalMethod,s.vocalFFT,s.vocalLead,s.vocalExtract,s.vocalProtect,s.vocalRemove,s.vocalSurround,s.vocalTopFront,s.vocalTopRear,s.vocalAmbience,s.vocalWidth};}return c;
}
inline void setInstrumentFX(Settings& s,unsigned k,const InstrumentFXConfig& c){
 s.instrumentFX[k]=c;if(k==3){s.vocalFX=c.enabled;auto& v=c.value;s.vocalMethod=v[0];s.vocalFFT=v[1];s.vocalLead=v[2];s.vocalExtract=v[3];s.vocalProtect=v[4];s.vocalRemove=v[5];s.vocalSurround=v[6];s.vocalTopFront=v[7];s.vocalTopRear=v[8];s.vocalAmbience=v[9];s.vocalWidth=v[10];}
}
inline void initLegacyBusSends(Settings& s){for(unsigned k=0;k<7;k++){auto c=getInstrumentFX(s,k);s.fxSends[k]={{0,0,0,0,c.value[6],c.value[6],c.value[7],c.value[7],c.value[8],c.value[8]}};}}
inline void enableDualBus(Settings& s,unsigned k){s.dualBus[k]=true;}
// Shared mask semantics for the audio engine and Master status panel.
inline unsigned activeBusMask(const Settings& s,unsigned available){unsigned mask=available;for(unsigned k=0;k<7;k++)if((available&(1u<<k))&&s.dualBus[k]&&(k==3?s.vocalFX:s.instrumentFX[k].enabled))mask|=1u<<(k+7);return mask;}
inline bool instrumentAllowed(const Settings& s,unsigned available,unsigned k){unsigned bit=1u<<k,solo=s.instrumentSolo&available;return (available&bit)&&!(s.instrumentMute&bit)&&(!solo||(solo&bit));}
inline bool busAllowed(const Settings& s,unsigned mask,unsigned bit){unsigned solo=s.busSolo&mask;return (mask&bit)&&!(s.busMute&bit)&&(!solo||(solo&bit));}
inline void clearInstrumentAudition(Settings& s){s.instrumentSolo=s.instrumentMute=s.busSolo=s.busMute=0;}
inline bool validFXGain(double db){return std::isfinite(db)&&db>=-24&&db<=24;}


inline bool validInstrumentFX(const InstrumentFXConfig& c){
 for(unsigned j=0;j<11;++j){double x=c.value[j];if(!std::isfinite(x)||x<0||x>fxMax[j]||(j<2&&std::floor(x)!=x))return false;}
 for(unsigned j=0;j<5;++j){double x=c.extra[j];if(!std::isfinite(x)||x<0||x>fxExtraMax[j]||((j==1||j==2)&&std::floor(x)!=x))return false;}
 return true;
}
struct Biquad {
 double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
 double tick(double x){double y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;}
 void design(double fs,double f,bool hp,int slope){double k=std::tan(pi*f/fs); if(slope==12){double d=1+k;b0=(hp?1:k)/d;b1=hp?-b0:b0;b2=a2=0;a1=(k-1)/d;}else{double d=1+std::sqrt(2.)*k+k*k;b0=(hp?1:k*k)/d;b1=(hp?-2:2)*b0;b2=b0;a1=2*(k*k-1)/d;a2=(1-std::sqrt(2.)*k+k*k)/d;}z1=z2=0;}
};
struct Filter { Biquad a,b; double tick(double x){return b.tick(a.tick(x));} void design(double fs,double f,bool hp,int slope){a.design(fs,f,hp,slope);b=a;} };
// Complementary one-pole filter bank: bands sum exactly to the input.
// Independent correlation estimates per band; no FFT or lookahead.
struct BandBank {
 std::array<double,5> l{},r{},a{}; std::array<double,6> ll{},rr{},lr{};
 double smooth;
 explicit BandBank(double fs):smooth(1-std::exp(-1/(.05*fs))){const double cuts[]={60,250,500,2000,5000};for(int i=0;i<5;i++)a[i]=1-std::exp(-2*pi*cuts[i]/fs);}
 std::array<double,2> tick(double x,double y,const Settings& s){
  double prevL=0,prevR=0,sum=0,removed=0;const double removal[]={s.remove0,s.remove1,s.remove2,s.remove3,s.remove4,s.remove5};const double weights[]={s.band0,s.band1,s.band2,s.band3,s.band4,s.band5};
  for(int i=0;i<6;i++){
   double L=x,R=y;if(i<5){l[i]+=a[i]*(x-l[i]);r[i]+=a[i]*(y-r[i]);L=l[i];R=r[i];}
   double u=L-prevL,v=R-prevR;prevL=L;prevR=R;
   ll[i]+=smooth*(u*u-ll[i]);rr[i]+=smooth*(v*v-rr[i]);lr[i]+=smooth*(u*v-lr[i]);
   double sim=std::clamp(2*lr[i]/(ll[i]+rr[i]+1e-20),0.,1.);
   double c=weights[i]*(u+v)*.5*(1-(s.adaptive?s.selectivity:0)*(1-sim));sum+=c;removed+=c*removal[i];
  }return {sum,removed};
 }
};
struct SurroundBank {
 std::array<double,5> a{},l{},r{};
 explicit SurroundBank(double fs){const double cuts[]={60,250,500,2000,5000};for(int i=0;i<5;i++)a[i]=1-std::exp(-2*pi*cuts[i]/fs);}
 std::array<double,2> tick(double x,double y,const Settings& s){
  const double w[]={s.steer0,s.steer1,s.steer2,s.steer3,s.steer4,s.steer5};
  double pl=0,pr=0,ol=0,orr=0;
  for(int i=0;i<6;i++){double L=x,R=y;if(i<5){l[i]+=a[i]*(x-l[i]);r[i]+=a[i]*(y-r[i]);L=l[i];R=r[i];}ol+=w[i]*(L-pl);orr+=w[i]*(R-pr);pl=L;pr=R;}
  // Exact identity when all controls are neutral, including float rounding.
  if(s.steer0==1&&s.steer1==1&&s.steer2==1&&s.steer3==1&&s.steer4==1&&s.steer5==1)return {x,y};
  return {ol,orr};
 }
};
struct Allpass {
 double a=0,z=0;
 void design(double fs,double fc){double k=std::tan(pi*(std::min)(fc,fs*.4)/fs);a=(k-1)/(k+1);}
 double tick(double x){double y=a*x+z;z=x-a*y;return y;}
};
class Mixer {
 Settings s; double fs, smooth, ll=0,rr=0,lr=0; std::array<Filter,6> low{},high{}; std::array<Filter,2> bass{}; BandBank bands; SurroundBank surroundBands; std::array<Allpass,4> ap{}; double fast=0,slow=0,fastA=0,slowA=0; std::array<double,6> trims{};
 void updateTrims(){const double db[]={s.trimFL,s.trimFR,s.trimC,s.trimLFE,s.trimSL,s.trimSR};for(int i=0;i<6;i++)trims[i]=std::pow(10.,db[i]/20);}
public:
 explicit Mixer(double rate,Settings cfg={}):s(cfg),fs(rate),bands(rate),surroundBands(rate){updateTrims();if(!std::isfinite(fs)||fs<8000||fs>384000)throw std::invalid_argument("sample rate"); if(s.cutoff<20||s.cutoff>250||s.rearBassHz<20||s.rearBassHz>500||(s.slope!=12&&s.slope!=24))throw std::invalid_argument("filter settings"); smooth=1-std::exp(-1/(.05*fs)); for(int i=0;i<6;i++){low[i].design(fs,s.cutoff,false,s.slope);high[i].design(fs,s.cutoff,true,s.slope);} for(auto &f:bass)f.design(fs,s.rearBassHz,false,24);const double apFreq[]={180,1700,410,3400};for(int i=0;i<4;i++)ap[i].design(fs,apFreq[i]);fastA=1-std::exp(-1/(.003*fs));slowA=1-std::exp(-1/(.08*fs));}
 // This is called on a copy during a live transition. Preserve filter and
 // correlation history unless their topology or coefficients actually change.
 void reconfigure(Settings cfg){
  if(cfg.cutoff!=s.cutoff||cfg.slope!=s.slope||cfg.sub!=s.sub||cfg.redirect!=s.redirect){
   for(int i=0;i<6;i++){low[i].design(fs,cfg.cutoff,false,cfg.slope);high[i].design(fs,cfg.cutoff,true,cfg.slope);}
  }
  if(cfg.rearBassHz!=s.rearBassHz)for(auto &f:bass)f.design(fs,cfg.rearBassHz,false,24);
  s=cfg;updateTrims();
 }
 Frame tick(double l,double r,bool quad=false,double ql=0,double qr=0){double originalL=l,originalR=r;double m=(l+r)*.5,d=(l-r)*.5*s.width;l=m+d;r=m-d;ll+=smooth*(l*l-ll);rr+=smooth*(r*r-rr);lr+=smooth*(l*r-lr);double similarity=std::clamp(2*lr/(ll+rr+1e-20),0.,1.);double c=m*(1-(s.adaptive?s.selectivity:0)*(1-similarity));auto cb=bands.tick(l,r,s);double removed=c;if(s.multiband){c=cb[0];removed=cb[1];}double dl=d+s.frontInRear*l,dr=-d+s.frontInRear*r;dl+=s.rearBass*bass[0].tick(l);dr+=s.rearBass*bass[1].tick(r); // independent direct component blend
 dl=(1-s.rearSeparation)*dl+s.rearSeparation*l;dr=(1-s.rearSeparation)*dr+s.rearSeparation*r;
 double rm=(dl+dr)*.5,rd=(dl-dr)*.5*s.rearWidth;double sign=s.invertRear?-1:1;
 Frame y={s.front*(l-s.rearInFront*d-s.centerRemoval*removed),s.front*(r+s.rearInFront*d-s.centerRemoval*removed),s.center*c,0,s.rear*sign*(rm+rd),s.rear*sign*(rm-rd)};
 // All spatial controls operate only on generated surrounds.
 double env=(std::abs(l)+std::abs(r))*.5;fast+=fastA*(env-fast);slow+=slowA*(env-slow);
 double protection=1-s.transient*std::clamp((fast-slow)/(fast+1e-12),0.,1.);
 double common=(y[4]+y[5])*.5*s.ambience*similarity;
 auto steer=surroundBands.tick(y[4]-common,y[5]-common,s);
 double al=ap[1].tick(ap[0].tick(steer[0])),ar=ap[3].tick(ap[2].tick(steer[1]));
 y[4]=(steer[0]+s.decorrelation*(al-steer[0]))*protection;
 y[5]=(steer[1]+s.decorrelation*(ar-steer[1]))*protection;
 if(quad){ // original rear channels are never matrixed or inverted
  y={s.front*(l-s.centerRemoval*removed),s.front*(r-s.centerRemoval*removed),s.center*c,0,ql,qr};
 }
 if(s.sub){if(s.redirect&&!quad){for(int i:{0,1,2,4,5}){double x=y[i];y[3]+=low[i].tick(x);y[i]=high[i].tick(x)*(s.slope==12?-1:1);} }else if(quad){double sum=0;unsigned num=0;const double v[]={originalL,originalR,c,ql,qr};for(unsigned j=0;j<5;j++)if(s.bassSources&(1u<<j)){sum+=v[j];++num;}y[3]=low[3].tick(num?sum/num:0.);}else y[3]=low[3].tick(m); y[3]*=std::pow(10.,s.subGainDb/20);}
 if(s.delta)y={originalL-y[0],originalR-y[1],0,0,0,0};
 double gain=std::pow(10.,s.headroomDb/20);for(int i=0;i<6;i++){y[i]*=gain*trims[i];if((s.muteMask&(1u<<i))||(s.soloMask&&!(s.soloMask&(1u<<i))))y[i]=0;}return y;}
};
}
