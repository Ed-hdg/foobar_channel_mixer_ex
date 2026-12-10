#pragma once
#include "mixer.hpp"
#include "stream_profiles.hpp"
#include <sstream>
#include <iomanip>
#include <locale>
#include <map>
#include <string>
#include <limits>
#include <cctype>
namespace cmx {
inline constexpr const char* groupNames[]={"front","center","surround","topFront","topRear","lfe"};
// Only newly created factory configurations default to Hybrid. Explicit engine
// choices and serialized presets retain their original meaning.
inline Settings factoryEngineDefaults(){Settings s;s.spectral=true;s.hybrid=true;return s;}
// Factory layouts preserve the chosen engine; Stereo bypass preserves native formats.
inline Settings factoryLayout(int layout,const Settings& current=factoryEngineDefaults()) {
 Settings s; s.neural=current.neural;s.neuralSix=current.neuralSix;s.hybrid=!s.neural&&current.hybrid;s.spectral=!s.neural&&(current.spectral||s.hybrid);
 s.stereoBypass=layout==2; if(layout==2)return s;
 s.sub=true;s.limiter=true;s.centerRemoval=.35;s.heights=layout==10;s.heightAdvanced=s.heights;unityGroupBase(s);
 if(s.heights){s.width=s.rearWidth=s.hWidth=s.vocalWidth=1.2;s.vocalFX=true;s.applyPairWidths=true;for(auto& c:s.instrumentFX)c.value[10]=1.2;}
 s.dualBus.fill(true);seedChannelFX(s);s.channelFX=s.neural;return s;
}
inline std::map<std::string,double> presetValues(const Settings& s){
 std::map<std::string,double> v;v["schema"]=10;v["neuralQuad"]=s.neuralQuad;v["quadVocalSubtract"]=s.quadVocalSubtract;v["quadFFTHeights"]=s.quadFFTHeights;v["neuralProfile"]=0;v["channelFX.enabled"]=s.channelFX;
 for(unsigned k=0;k<5;k++)for(unsigned j=0;j<7;j++)v[std::string("channelFX.")+channelFXGroups[k]+"."+channelFXNames[j]]=s.channelFXGroupsConfig[k][j];
 for(unsigned i=0;i<6;i++)v[std::string("group.")+groupNames[i]]=s.groupGain[i];
 v["width"]=s.width;
 v["front"]=s.front;
 v["center"]=s.center;
 v["centerRemoval"]=s.centerRemoval;
 v["rear"]=s.rear;
 v["frontInRear"]=s.frontInRear;
 v["rearInFront"]=s.rearInFront;
 v["rearWidth"]=s.rearWidth;
 v["rearSeparation"]=s.rearSeparation;
 v["selectivity"]=s.selectivity;
 v["rearBass"]=s.rearBass;
 v["rearBassHz"]=s.rearBassHz;
 v["headroomDb"]=s.headroomDb;
 v["cutoff"]=s.cutoff;
 v["subGainDb"]=s.subGainDb;
 v["band0"]=s.band0;
 v["band1"]=s.band1;
 v["band2"]=s.band2;
 v["band3"]=s.band3;
 v["band4"]=s.band4;
 v["band5"]=s.band5;
 v["trimFL"]=s.trimFL;
 v["trimFR"]=s.trimFR;
 v["trimC"]=s.trimC;
 v["trimLFE"]=s.trimLFE;
 v["trimSL"]=s.trimSL;
 v["trimSR"]=s.trimSR;
 v["remove0"]=s.remove0;
 v["remove1"]=s.remove1;
 v["remove2"]=s.remove2;
 v["remove3"]=s.remove3;
 v["remove4"]=s.remove4;
 v["remove5"]=s.remove5;
 v["steer0"]=s.steer0;
 v["steer1"]=s.steer1;
 v["steer2"]=s.steer2;
 v["steer3"]=s.steer3;
 v["steer4"]=s.steer4;
 v["steer5"]=s.steer5;
 v["decorrelation"]=s.decorrelation;
 v["ambience"]=s.ambience;
 v["transient"]=s.transient;
 v["trimTFL"]=s.trimTFL;
 v["trimTFR"]=s.trimTFR;
 v["trimTRL"]=s.trimTRL;
 v["trimTRR"]=s.trimTRR;
 v["trimBL"]=s.trimBL;
 v["trimBR"]=s.trimBR;
 v["heightFront"]=s.heightFront;
 v["heightRear"]=s.heightRear;
 v["hExtract"]=s.hExtract;
 v["hRemoval"]=s.hRemoval;
 v["hWidth"]=s.hWidth;
 v["hSeparation"]=s.hSeparation;
 v["hDecorrelation"]=s.hDecorrelation;
 v["hAmbience"]=s.hAmbience;
 v["hTransient"]=s.hTransient;
 v["hHP"]=s.hHP;
 v["hLP"]=s.hLP;
 v["hBalance"]=s.hBalance;
 v["hBand0"]=s.hBand0;
 v["hBand1"]=s.hBand1;
 v["hBand2"]=s.hBand2;
 v["hBand3"]=s.hBand3;
 v["hBand4"]=s.hBand4;
 v["hBand5"]=s.hBand5;
 v["spSize"]=s.spSize;
 v["spCenter"]=s.spCenter;
 v["spRear"]=s.spRear;
 v["spTopFront"]=s.spTopFront;
 v["spTopRear"]=s.spTopRear;
 v["spDirect"]=s.spDirect;
 v["spSmooth"]=s.spSmooth;
 v["hyCenter"]=s.hyCenter;
 v["hyRear"]=s.hyRear;
 v["hyFront"]=s.hyFront;
 v["hyTopRear"]=s.hyTopRear;
 v["residualFront"]=s.residualFront;
 v["residualRear"]=s.residualRear;
 v["residualGuard"]=s.residualGuard;
 v["limitCeiling"]=s.limitCeiling;
 v["limitRelease"]=s.limitRelease;
 v["vocalMethod"]=s.vocalMethod;
 v["vocalFFT"]=s.vocalFFT;
 v["vocalLead"]=s.vocalLead;
 v["vocalExtract"]=s.vocalExtract;
 v["vocalProtect"]=s.vocalProtect;
 v["vocalRemove"]=s.vocalRemove;
 v["vocalSurround"]=s.vocalSurround;
 v["vocalTopFront"]=s.vocalTopFront;
 v["vocalTopRear"]=s.vocalTopRear;
 v["vocalAmbience"]=s.vocalAmbience;
 v["vocalWidth"]=s.vocalWidth;
 v["adaptive"]=s.adaptive;
 v["invertRear"]=s.invertRear;
 v["sub"]=s.sub;
 v["redirect"]=s.redirect;
 v["quad"]=s.quad;
 v["multiband"]=s.multiband;
 v["delta"]=s.delta;
 v["heights"]=s.heights;
 v["heightAdvanced"]=s.heightAdvanced;
 v["heightAdaptive"]=s.heightAdaptive;
 v["heightMultiband"]=s.heightMultiband;
 v["heightNative"]=s.heightNative;
 v["spectral"]=s.spectral;
 v["hybrid"]=s.hybrid;
 v["limiter"]=s.limiter;
 v["quadAuto"]=s.quadAuto;
 v["quadForce"]=s.quadForce;
 v["nativeLfe"]=s.nativeLfe;
 v["neural"]=s.neural;
 v["neuralSix"]=s.neuralSix;
 v["vocalFX"]=s.vocalFX;
 v["stereoBypass"]=s.stereoBypass;
 v["applyPairWidths"]=s.applyPairWidths;
 v["slope"]=s.slope;
 v["soloMask"]=s.soloMask;
 v["muteMask"]=s.muteMask;
 v["bassSources"]=s.bassSources;
 v["instrumentSolo"]=s.instrumentSolo;
 v["instrumentMute"]=s.instrumentMute;
 const char* stems[]={"drums","bass","other","vocals","guitar","piano","residual"};const char* ch[]={"FL","FR","C","LFE","SL","SR","TFL","TFR","TRL","TRR"};
 for(int i=0;i<7;i++)for(int j=0;j<10;j++)v[std::string("send.")+stems[i]+"."+ch[j]]=s.instrumentSends[i][j];
 for(unsigned k=0;k<7;k++){auto c=getInstrumentFX(s,k);std::string prefix=std::string("fx.")+fxStemNames[k]+".";
  if(k!=3){v[prefix+"enabled"]=c.enabled;for(unsigned j=0;j<11;j++)v[prefix+fxNames[j]]=c.value[j];}
  for(unsigned j=0;j<5;j++)v[prefix+fxExtraNames[j]]=c.extra[j];v[prefix+"delta"]=c.delta;
 }
 v["bus.solo"]=s.busSolo;v["bus.mute"]=s.busMute;
 for(unsigned k=0;k<7;k++){std::string b=std::string("bus.")+stems[k]+".";v[b+"dual"]=s.dualBus[k];v[b+"subtract"]=s.fxSubtract[k];v[b+"gainDb"]=s.fxGainDb[k];for(unsigned j=0;j<10;j++)v[b+ch[j]]=s.fxSends[k][j];}
 return v;
}
inline std::string exportPreset(const Settings& s){std::ostringstream o;o.imbue(std::locale::classic());o<<std::setprecision(9)<<"{\n";bool first=true;for(auto& kv:presetValues(s)){if(!first)o<<",\n";first=false;o<<"  \""<<kv.first<<"\": "<<kv.second;}o<<"\n}\n";return o.str();}
// Strict, flat JSON object: known keys only, finite numeric values, no partial imports.
inline bool importPreset(const std::string& json,Settings& out){
 if(json.size()>65536)return false;std::istringstream in(json);in.imbue(std::locale::classic());std::map<std::string,double> v;char c; if(!(in>>c)||c!='{')return false;
 for(;;){if(!(in>>c)||c!='"')return false;std::string key;while(in.get(c)&&c!='"'){if(!(std::isalnum(static_cast<unsigned char>(c))||c=='.'||c=='_')||key.size()>80)return false;key+=c;}if(!in||!(in>>c)||c!=':')return false;double x;if(!(in>>x)||!std::isfinite(x)||!v.emplace(key,x).second)return false;if(!(in>>c))return false;if(c=='}')break;if(c!=',')return false;}
 in>>std::ws;if(!in.eof())return false;auto expected=presetValues(Settings{});auto schema=v.find("schema");if(schema==v.end()||(schema->second!=1&&schema->second!=2&&schema->second!=3&&schema->second!=4&&schema->second!=5&&schema->second!=6&&schema->second!=7&&schema->second!=8&&schema->second!=9&&schema->second!=10))return false;
 if(schema->second<8)expected.erase("neuralProfile");
 if(schema->second<9){expected.erase("neuralQuad");expected.erase("quadVocalSubtract");expected.erase("quadFFTHeights");}
 bool oldChannel=schema->second<7;if(oldChannel){for(auto it=expected.begin();it!=expected.end();){if(it->first.compare(0,10,"channelFX.")==0)it=expected.erase(it);else ++it;}}
 bool oldGain=schema->second<5;if(oldGain)for(auto name:fxStemNames)expected.erase(std::string("bus.")+name+".gainDb");
 bool oldBus=schema->second<4;if(oldBus){for(auto it=expected.begin();it!=expected.end();){if(it->first.compare(0,4,"bus.")==0)it=expected.erase(it);else ++it;}}
 bool legacy=schema->second==1;bool oldGroups=schema->second<3;if(oldGroups)for(auto name:groupNames)expected.erase(std::string("group.")+name);if(legacy){for(auto it=expected.begin();it!=expected.end();){if(it->first.compare(0,3,"fx.")==0)it=expected.erase(it);else ++it;}}
 if(v.size()!=expected.size())return false;for(auto& kv:expected)if(v.find(kv.first)==v.end())return false;
 Settings s;if(schema->second>=9){double a=v.at("neuralQuad"),b=v.at("quadVocalSubtract");if((a!=0&&a!=1)||b<0||b>1||(schema->second==9&&b!=0&&b!=1))return false;s.neuralQuad=a!=0;s.quadVocalSubtract=b;double c=v.at("quadFFTHeights");if(c!=0&&c!=1)return false;s.quadFFTHeights=c!=0;}if(schema->second>=8){double x=v.at("neuralProfile");if(x<0||x>3||std::floor(x)!=x)return false; // legacy profile accepted; Reference is fixed
}auto range=[&](const char* k,double lo,double hi){double x=v.at(k);return x>=lo-1e-6&&x<=hi+1e-6;};
 if(!range("width",0./100,200./100))return false;s.width=v.at("width");
 if(std::abs(s.width*100-std::round(s.width*100))>0.0001)return false;s.width=std::round(s.width*100)/100;
 if(!range("front",0./100,150./100))return false;s.front=v.at("front");
 if(std::abs(s.front*100-std::round(s.front*100))>0.0001)return false;s.front=std::round(s.front*100)/100;
 if(!range("center",0./100,150./100))return false;s.center=v.at("center");
 if(std::abs(s.center*100-std::round(s.center*100))>0.0001)return false;s.center=std::round(s.center*100)/100;
 if(!range("centerRemoval",0./100,100./100))return false;s.centerRemoval=v.at("centerRemoval");
 if(std::abs(s.centerRemoval*100-std::round(s.centerRemoval*100))>0.0001)return false;s.centerRemoval=std::round(s.centerRemoval*100)/100;
 if(!range("rear",0./100,150./100))return false;s.rear=v.at("rear");
 if(std::abs(s.rear*100-std::round(s.rear*100))>0.0001)return false;s.rear=std::round(s.rear*100)/100;
 if(!range("frontInRear",0./100,100./100))return false;s.frontInRear=v.at("frontInRear");
 if(std::abs(s.frontInRear*100-std::round(s.frontInRear*100))>0.0001)return false;s.frontInRear=std::round(s.frontInRear*100)/100;
 if(!range("rearInFront",0./100,100./100))return false;s.rearInFront=v.at("rearInFront");
 if(std::abs(s.rearInFront*100-std::round(s.rearInFront*100))>0.0001)return false;s.rearInFront=std::round(s.rearInFront*100)/100;
 if(!range("rearWidth",0./100,200./100))return false;s.rearWidth=v.at("rearWidth");
 if(std::abs(s.rearWidth*100-std::round(s.rearWidth*100))>0.0001)return false;s.rearWidth=std::round(s.rearWidth*100)/100;
 if(!range("rearSeparation",0./100,100./100))return false;s.rearSeparation=v.at("rearSeparation");
 if(std::abs(s.rearSeparation*100-std::round(s.rearSeparation*100))>0.0001)return false;s.rearSeparation=std::round(s.rearSeparation*100)/100;
 if(!range("selectivity",0./100,100./100))return false;s.selectivity=v.at("selectivity");
 if(std::abs(s.selectivity*100-std::round(s.selectivity*100))>0.0001)return false;s.selectivity=std::round(s.selectivity*100)/100;
 if(!range("rearBass",0./100,100./100))return false;s.rearBass=v.at("rearBass");
 if(std::abs(s.rearBass*100-std::round(s.rearBass*100))>0.0001)return false;s.rearBass=std::round(s.rearBass*100)/100;
 if(!range("rearBassHz",20./1,500./1))return false;s.rearBassHz=v.at("rearBassHz");
 if(std::abs(s.rearBassHz*1-std::round(s.rearBassHz*1))>0.0001)return false;s.rearBassHz=std::round(s.rearBassHz*1)/1;
 if(!range("headroomDb",-30./1,0./1))return false;s.headroomDb=v.at("headroomDb");
 if(std::abs(s.headroomDb*1-std::round(s.headroomDb*1))>0.0001)return false;s.headroomDb=std::round(s.headroomDb*1)/1;
 if(!range("cutoff",20./1,250./1))return false;s.cutoff=v.at("cutoff");
 if(std::abs(s.cutoff*1-std::round(s.cutoff*1))>0.0001)return false;s.cutoff=std::round(s.cutoff*1)/1;
 if(!range("subGainDb",-30./1,12./1))return false;s.subGainDb=v.at("subGainDb");
 if(std::abs(s.subGainDb*1-std::round(s.subGainDb*1))>0.0001)return false;s.subGainDb=std::round(s.subGainDb*1)/1;
 if(!range("band0",0./100,100./100))return false;s.band0=v.at("band0");
 if(std::abs(s.band0*100-std::round(s.band0*100))>0.0001)return false;s.band0=std::round(s.band0*100)/100;
 if(!range("band1",0./100,100./100))return false;s.band1=v.at("band1");
 if(std::abs(s.band1*100-std::round(s.band1*100))>0.0001)return false;s.band1=std::round(s.band1*100)/100;
 if(!range("band2",0./100,100./100))return false;s.band2=v.at("band2");
 if(std::abs(s.band2*100-std::round(s.band2*100))>0.0001)return false;s.band2=std::round(s.band2*100)/100;
 if(!range("band3",0./100,100./100))return false;s.band3=v.at("band3");
 if(std::abs(s.band3*100-std::round(s.band3*100))>0.0001)return false;s.band3=std::round(s.band3*100)/100;
 if(!range("band4",0./100,100./100))return false;s.band4=v.at("band4");
 if(std::abs(s.band4*100-std::round(s.band4*100))>0.0001)return false;s.band4=std::round(s.band4*100)/100;
 if(!range("band5",0./100,100./100))return false;s.band5=v.at("band5");
 if(std::abs(s.band5*100-std::round(s.band5*100))>0.0001)return false;s.band5=std::round(s.band5*100)/100;
 if(!range("trimFL",-30./1,12./1))return false;s.trimFL=v.at("trimFL");
 if(std::abs(s.trimFL*1-std::round(s.trimFL*1))>0.0001)return false;s.trimFL=std::round(s.trimFL*1)/1;
 if(!range("trimFR",-30./1,12./1))return false;s.trimFR=v.at("trimFR");
 if(std::abs(s.trimFR*1-std::round(s.trimFR*1))>0.0001)return false;s.trimFR=std::round(s.trimFR*1)/1;
 if(!range("trimC",-30./1,12./1))return false;s.trimC=v.at("trimC");
 if(std::abs(s.trimC*1-std::round(s.trimC*1))>0.0001)return false;s.trimC=std::round(s.trimC*1)/1;
 if(!range("trimLFE",-30./1,12./1))return false;s.trimLFE=v.at("trimLFE");
 if(std::abs(s.trimLFE*1-std::round(s.trimLFE*1))>0.0001)return false;s.trimLFE=std::round(s.trimLFE*1)/1;
 if(!range("trimSL",-30./1,12./1))return false;s.trimSL=v.at("trimSL");
 if(std::abs(s.trimSL*1-std::round(s.trimSL*1))>0.0001)return false;s.trimSL=std::round(s.trimSL*1)/1;
 if(!range("trimSR",-30./1,12./1))return false;s.trimSR=v.at("trimSR");
 if(std::abs(s.trimSR*1-std::round(s.trimSR*1))>0.0001)return false;s.trimSR=std::round(s.trimSR*1)/1;
 if(!range("remove0",0./100,100./100))return false;s.remove0=v.at("remove0");
 if(std::abs(s.remove0*100-std::round(s.remove0*100))>0.0001)return false;s.remove0=std::round(s.remove0*100)/100;
 if(!range("remove1",0./100,100./100))return false;s.remove1=v.at("remove1");
 if(std::abs(s.remove1*100-std::round(s.remove1*100))>0.0001)return false;s.remove1=std::round(s.remove1*100)/100;
 if(!range("remove2",0./100,100./100))return false;s.remove2=v.at("remove2");
 if(std::abs(s.remove2*100-std::round(s.remove2*100))>0.0001)return false;s.remove2=std::round(s.remove2*100)/100;
 if(!range("remove3",0./100,100./100))return false;s.remove3=v.at("remove3");
 if(std::abs(s.remove3*100-std::round(s.remove3*100))>0.0001)return false;s.remove3=std::round(s.remove3*100)/100;
 if(!range("remove4",0./100,100./100))return false;s.remove4=v.at("remove4");
 if(std::abs(s.remove4*100-std::round(s.remove4*100))>0.0001)return false;s.remove4=std::round(s.remove4*100)/100;
 if(!range("remove5",0./100,100./100))return false;s.remove5=v.at("remove5");
 if(std::abs(s.remove5*100-std::round(s.remove5*100))>0.0001)return false;s.remove5=std::round(s.remove5*100)/100;
 if(!range("steer0",0./100,100./100))return false;s.steer0=v.at("steer0");
 if(std::abs(s.steer0*100-std::round(s.steer0*100))>0.0001)return false;s.steer0=std::round(s.steer0*100)/100;
 if(!range("steer1",0./100,100./100))return false;s.steer1=v.at("steer1");
 if(std::abs(s.steer1*100-std::round(s.steer1*100))>0.0001)return false;s.steer1=std::round(s.steer1*100)/100;
 if(!range("steer2",0./100,100./100))return false;s.steer2=v.at("steer2");
 if(std::abs(s.steer2*100-std::round(s.steer2*100))>0.0001)return false;s.steer2=std::round(s.steer2*100)/100;
 if(!range("steer3",0./100,100./100))return false;s.steer3=v.at("steer3");
 if(std::abs(s.steer3*100-std::round(s.steer3*100))>0.0001)return false;s.steer3=std::round(s.steer3*100)/100;
 if(!range("steer4",0./100,100./100))return false;s.steer4=v.at("steer4");
 if(std::abs(s.steer4*100-std::round(s.steer4*100))>0.0001)return false;s.steer4=std::round(s.steer4*100)/100;
 if(!range("steer5",0./100,100./100))return false;s.steer5=v.at("steer5");
 if(std::abs(s.steer5*100-std::round(s.steer5*100))>0.0001)return false;s.steer5=std::round(s.steer5*100)/100;
 if(!range("decorrelation",0./100,100./100))return false;s.decorrelation=v.at("decorrelation");
 if(std::abs(s.decorrelation*100-std::round(s.decorrelation*100))>0.0001)return false;s.decorrelation=std::round(s.decorrelation*100)/100;
 if(!range("ambience",0./100,100./100))return false;s.ambience=v.at("ambience");
 if(std::abs(s.ambience*100-std::round(s.ambience*100))>0.0001)return false;s.ambience=std::round(s.ambience*100)/100;
 if(!range("transient",0./100,100./100))return false;s.transient=v.at("transient");
 if(std::abs(s.transient*100-std::round(s.transient*100))>0.0001)return false;s.transient=std::round(s.transient*100)/100;
 if(!range("trimTFL",-30./1,12./1))return false;s.trimTFL=v.at("trimTFL");
 if(std::abs(s.trimTFL*1-std::round(s.trimTFL*1))>0.0001)return false;s.trimTFL=std::round(s.trimTFL*1)/1;
 if(!range("trimTFR",-30./1,12./1))return false;s.trimTFR=v.at("trimTFR");
 if(std::abs(s.trimTFR*1-std::round(s.trimTFR*1))>0.0001)return false;s.trimTFR=std::round(s.trimTFR*1)/1;
 if(!range("trimTRL",-30./1,12./1))return false;s.trimTRL=v.at("trimTRL");
 if(std::abs(s.trimTRL*1-std::round(s.trimTRL*1))>0.0001)return false;s.trimTRL=std::round(s.trimTRL*1)/1;
 if(!range("trimTRR",-30./1,12./1))return false;s.trimTRR=v.at("trimTRR");
 if(std::abs(s.trimTRR*1-std::round(s.trimTRR*1))>0.0001)return false;s.trimTRR=std::round(s.trimTRR*1)/1;
 if(!range("trimBL",-30./1,12./1))return false;s.trimBL=v.at("trimBL");
 if(std::abs(s.trimBL*1-std::round(s.trimBL*1))>0.0001)return false;s.trimBL=std::round(s.trimBL*1)/1;
 if(!range("trimBR",-30./1,12./1))return false;s.trimBR=v.at("trimBR");
 if(std::abs(s.trimBR*1-std::round(s.trimBR*1))>0.0001)return false;s.trimBR=std::round(s.trimBR*1)/1;
 if(!range("heightFront",0./100,100./100))return false;s.heightFront=v.at("heightFront");
 if(std::abs(s.heightFront*100-std::round(s.heightFront*100))>0.0001)return false;s.heightFront=std::round(s.heightFront*100)/100;
 if(!range("heightRear",0./100,100./100))return false;s.heightRear=v.at("heightRear");
 if(std::abs(s.heightRear*100-std::round(s.heightRear*100))>0.0001)return false;s.heightRear=std::round(s.heightRear*100)/100;
 if(!range("hExtract",0./100,100./100))return false;s.hExtract=v.at("hExtract");
 if(std::abs(s.hExtract*100-std::round(s.hExtract*100))>0.0001)return false;s.hExtract=std::round(s.hExtract*100)/100;
 if(!range("hRemoval",0./100,100./100))return false;s.hRemoval=v.at("hRemoval");
 if(std::abs(s.hRemoval*100-std::round(s.hRemoval*100))>0.0001)return false;s.hRemoval=std::round(s.hRemoval*100)/100;
 if(!range("hWidth",0./100,200./100))return false;s.hWidth=v.at("hWidth");
 if(std::abs(s.hWidth*100-std::round(s.hWidth*100))>0.0001)return false;s.hWidth=std::round(s.hWidth*100)/100;
 if(!range("hSeparation",0./100,100./100))return false;s.hSeparation=v.at("hSeparation");
 if(std::abs(s.hSeparation*100-std::round(s.hSeparation*100))>0.0001)return false;s.hSeparation=std::round(s.hSeparation*100)/100;
 if(!range("hDecorrelation",0./100,100./100))return false;s.hDecorrelation=v.at("hDecorrelation");
 if(std::abs(s.hDecorrelation*100-std::round(s.hDecorrelation*100))>0.0001)return false;s.hDecorrelation=std::round(s.hDecorrelation*100)/100;
 if(!range("hAmbience",0./100,100./100))return false;s.hAmbience=v.at("hAmbience");
 if(std::abs(s.hAmbience*100-std::round(s.hAmbience*100))>0.0001)return false;s.hAmbience=std::round(s.hAmbience*100)/100;
 if(!range("hTransient",0./100,100./100))return false;s.hTransient=v.at("hTransient");
 if(std::abs(s.hTransient*100-std::round(s.hTransient*100))>0.0001)return false;s.hTransient=std::round(s.hTransient*100)/100;
 if(!range("hHP",20./1,1000./1))return false;s.hHP=v.at("hHP");
 if(std::abs(s.hHP*1-std::round(s.hHP*1))>0.0001)return false;s.hHP=std::round(s.hHP*1)/1;
 if(!range("hLP",1000./1,20000./1))return false;s.hLP=v.at("hLP");
 if(std::abs(s.hLP*1-std::round(s.hLP*1))>0.0001)return false;s.hLP=std::round(s.hLP*1)/1;
 if(!range("hBalance",-100./100,100./100))return false;s.hBalance=v.at("hBalance");
 if(std::abs(s.hBalance*100-std::round(s.hBalance*100))>0.0001)return false;s.hBalance=std::round(s.hBalance*100)/100;
 if(!range("hBand0",0./100,100./100))return false;s.hBand0=v.at("hBand0");
 if(std::abs(s.hBand0*100-std::round(s.hBand0*100))>0.0001)return false;s.hBand0=std::round(s.hBand0*100)/100;
 if(!range("hBand1",0./100,100./100))return false;s.hBand1=v.at("hBand1");
 if(std::abs(s.hBand1*100-std::round(s.hBand1*100))>0.0001)return false;s.hBand1=std::round(s.hBand1*100)/100;
 if(!range("hBand2",0./100,100./100))return false;s.hBand2=v.at("hBand2");
 if(std::abs(s.hBand2*100-std::round(s.hBand2*100))>0.0001)return false;s.hBand2=std::round(s.hBand2*100)/100;
 if(!range("hBand3",0./100,100./100))return false;s.hBand3=v.at("hBand3");
 if(std::abs(s.hBand3*100-std::round(s.hBand3*100))>0.0001)return false;s.hBand3=std::round(s.hBand3*100)/100;
 if(!range("hBand4",0./100,100./100))return false;s.hBand4=v.at("hBand4");
 if(std::abs(s.hBand4*100-std::round(s.hBand4*100))>0.0001)return false;s.hBand4=std::round(s.hBand4*100)/100;
 if(!range("hBand5",0./100,100./100))return false;s.hBand5=v.at("hBand5");
 if(std::abs(s.hBand5*100-std::round(s.hBand5*100))>0.0001)return false;s.hBand5=std::round(s.hBand5*100)/100;
 if(!range("spSize",0./1,3./1))return false;s.spSize=v.at("spSize");
 if(std::abs(s.spSize*1-std::round(s.spSize*1))>0.0001)return false;s.spSize=std::round(s.spSize*1)/1;
 if(!range("spCenter",0./100,100./100))return false;s.spCenter=v.at("spCenter");
 if(std::abs(s.spCenter*100-std::round(s.spCenter*100))>0.0001)return false;s.spCenter=std::round(s.spCenter*100)/100;
 if(!range("spRear",0./100,100./100))return false;s.spRear=v.at("spRear");
 if(std::abs(s.spRear*100-std::round(s.spRear*100))>0.0001)return false;s.spRear=std::round(s.spRear*100)/100;
 if(!range("spTopFront",0./100,100./100))return false;s.spTopFront=v.at("spTopFront");
 if(std::abs(s.spTopFront*100-std::round(s.spTopFront*100))>0.0001)return false;s.spTopFront=std::round(s.spTopFront*100)/100;
 if(!range("spTopRear",0./100,100./100))return false;s.spTopRear=v.at("spTopRear");
 if(std::abs(s.spTopRear*100-std::round(s.spTopRear*100))>0.0001)return false;s.spTopRear=std::round(s.spTopRear*100)/100;
 if(!range("spDirect",0./100,100./100))return false;s.spDirect=v.at("spDirect");
 if(std::abs(s.spDirect*100-std::round(s.spDirect*100))>0.0001)return false;s.spDirect=std::round(s.spDirect*100)/100;
 if(!range("spSmooth",0./100,100./100))return false;s.spSmooth=v.at("spSmooth");
 if(std::abs(s.spSmooth*100-std::round(s.spSmooth*100))>0.0001)return false;s.spSmooth=std::round(s.spSmooth*100)/100;
 if(!range("hyCenter",0./100,100./100))return false;s.hyCenter=v.at("hyCenter");
 if(std::abs(s.hyCenter*100-std::round(s.hyCenter*100))>0.0001)return false;s.hyCenter=std::round(s.hyCenter*100)/100;
 if(!range("hyRear",0./100,100./100))return false;s.hyRear=v.at("hyRear");
 if(std::abs(s.hyRear*100-std::round(s.hyRear*100))>0.0001)return false;s.hyRear=std::round(s.hyRear*100)/100;
 if(!range("hyFront",0./100,100./100))return false;s.hyFront=v.at("hyFront");
 if(std::abs(s.hyFront*100-std::round(s.hyFront*100))>0.0001)return false;s.hyFront=std::round(s.hyFront*100)/100;
 if(!range("hyTopRear",0./100,100./100))return false;s.hyTopRear=v.at("hyTopRear");
 if(std::abs(s.hyTopRear*100-std::round(s.hyTopRear*100))>0.0001)return false;s.hyTopRear=std::round(s.hyTopRear*100)/100;
 if(!range("residualFront",0./100,100./100))return false;s.residualFront=v.at("residualFront");
 if(std::abs(s.residualFront*100-std::round(s.residualFront*100))>0.0001)return false;s.residualFront=std::round(s.residualFront*100)/100;
 if(!range("residualRear",0./100,100./100))return false;s.residualRear=v.at("residualRear");
 if(std::abs(s.residualRear*100-std::round(s.residualRear*100))>0.0001)return false;s.residualRear=std::round(s.residualRear*100)/100;
 if(!range("residualGuard",0./100,100./100))return false;s.residualGuard=v.at("residualGuard");
 if(std::abs(s.residualGuard*100-std::round(s.residualGuard*100))>0.0001)return false;s.residualGuard=std::round(s.residualGuard*100)/100;
 if(!range("limitCeiling",-60./10,0./10))return false;s.limitCeiling=v.at("limitCeiling");
 if(std::abs(s.limitCeiling*10-std::round(s.limitCeiling*10))>0.0001)return false;s.limitCeiling=std::round(s.limitCeiling*10)/10;
 if(!range("limitRelease",20./1,500./1))return false;s.limitRelease=v.at("limitRelease");
 if(std::abs(s.limitRelease*1-std::round(s.limitRelease*1))>0.0001)return false;s.limitRelease=std::round(s.limitRelease*1)/1;
 if(!range("vocalMethod",0./1,2./1))return false;s.vocalMethod=v.at("vocalMethod");
 if(std::abs(s.vocalMethod*1-std::round(s.vocalMethod*1))>0.0001)return false;s.vocalMethod=std::round(s.vocalMethod*1)/1;
 if(!range("vocalFFT",0./1,3./1))return false;s.vocalFFT=v.at("vocalFFT");
 if(std::abs(s.vocalFFT*1-std::round(s.vocalFFT*1))>0.0001)return false;s.vocalFFT=std::round(s.vocalFFT*1)/1;
 if(!range("vocalLead",0./100,100./100))return false;s.vocalLead=v.at("vocalLead");
 if(std::abs(s.vocalLead*100-std::round(s.vocalLead*100))>0.0001)return false;s.vocalLead=std::round(s.vocalLead*100)/100;
 if(!range("vocalExtract",0./100,100./100))return false;s.vocalExtract=v.at("vocalExtract");
 if(std::abs(s.vocalExtract*100-std::round(s.vocalExtract*100))>0.0001)return false;s.vocalExtract=std::round(s.vocalExtract*100)/100;
 if(!range("vocalProtect",0./100,100./100))return false;s.vocalProtect=v.at("vocalProtect");
 if(std::abs(s.vocalProtect*100-std::round(s.vocalProtect*100))>0.0001)return false;s.vocalProtect=std::round(s.vocalProtect*100)/100;
 if(!range("vocalRemove",0./100,100./100))return false;s.vocalRemove=v.at("vocalRemove");
 if(std::abs(s.vocalRemove*100-std::round(s.vocalRemove*100))>0.0001)return false;s.vocalRemove=std::round(s.vocalRemove*100)/100;
 if(!range("vocalSurround",0./100,100./100))return false;s.vocalSurround=v.at("vocalSurround");
 if(std::abs(s.vocalSurround*100-std::round(s.vocalSurround*100))>0.0001)return false;s.vocalSurround=std::round(s.vocalSurround*100)/100;
 if(!range("vocalTopFront",0./100,100./100))return false;s.vocalTopFront=v.at("vocalTopFront");
 if(std::abs(s.vocalTopFront*100-std::round(s.vocalTopFront*100))>0.0001)return false;s.vocalTopFront=std::round(s.vocalTopFront*100)/100;
 if(!range("vocalTopRear",0./100,100./100))return false;s.vocalTopRear=v.at("vocalTopRear");
 if(std::abs(s.vocalTopRear*100-std::round(s.vocalTopRear*100))>0.0001)return false;s.vocalTopRear=std::round(s.vocalTopRear*100)/100;
 if(!range("vocalAmbience",0./100,100./100))return false;s.vocalAmbience=v.at("vocalAmbience");
 if(std::abs(s.vocalAmbience*100-std::round(s.vocalAmbience*100))>0.0001)return false;s.vocalAmbience=std::round(s.vocalAmbience*100)/100;
 if(!range("vocalWidth",0./100,200./100))return false;s.vocalWidth=v.at("vocalWidth");
 if(std::abs(s.vocalWidth*100-std::round(s.vocalWidth*100))>0.0001)return false;s.vocalWidth=std::round(s.vocalWidth*100)/100;
 if(v.at("adaptive")!=0&&v.at("adaptive")!=1)return false;s.adaptive=v.at("adaptive")!=0;
 if(v.at("invertRear")!=0&&v.at("invertRear")!=1)return false;s.invertRear=v.at("invertRear")!=0;
 if(v.at("sub")!=0&&v.at("sub")!=1)return false;s.sub=v.at("sub")!=0;
 if(v.at("redirect")!=0&&v.at("redirect")!=1)return false;s.redirect=v.at("redirect")!=0;
 if(v.at("quad")!=0&&v.at("quad")!=1)return false;s.quad=v.at("quad")!=0;
 if(v.at("multiband")!=0&&v.at("multiband")!=1)return false;s.multiband=v.at("multiband")!=0;
 if(v.at("delta")!=0&&v.at("delta")!=1)return false;s.delta=v.at("delta")!=0;
 if(v.at("heights")!=0&&v.at("heights")!=1)return false;s.heights=v.at("heights")!=0;
 if(v.at("heightAdvanced")!=0&&v.at("heightAdvanced")!=1)return false;s.heightAdvanced=v.at("heightAdvanced")!=0;
 if(v.at("heightAdaptive")!=0&&v.at("heightAdaptive")!=1)return false;s.heightAdaptive=v.at("heightAdaptive")!=0;
 if(v.at("heightMultiband")!=0&&v.at("heightMultiband")!=1)return false;s.heightMultiband=v.at("heightMultiband")!=0;
 if(v.at("heightNative")!=0&&v.at("heightNative")!=1)return false;s.heightNative=v.at("heightNative")!=0;
 if(v.at("spectral")!=0&&v.at("spectral")!=1)return false;s.spectral=v.at("spectral")!=0;
 if(v.at("hybrid")!=0&&v.at("hybrid")!=1)return false;s.hybrid=v.at("hybrid")!=0;
 if(v.at("limiter")!=0&&v.at("limiter")!=1)return false;s.limiter=v.at("limiter")!=0;
 if(v.at("quadAuto")!=0&&v.at("quadAuto")!=1)return false;s.quadAuto=v.at("quadAuto")!=0;
 if(v.at("quadForce")!=0&&v.at("quadForce")!=1)return false;s.quadForce=v.at("quadForce")!=0;
 if(v.at("nativeLfe")!=0&&v.at("nativeLfe")!=1)return false;s.nativeLfe=v.at("nativeLfe")!=0;
 if(v.at("neural")!=0&&v.at("neural")!=1)return false;s.neural=v.at("neural")!=0;
 if(v.at("neuralSix")!=0&&v.at("neuralSix")!=1)return false;s.neuralSix=v.at("neuralSix")!=0;
 if(v.at("vocalFX")!=0&&v.at("vocalFX")!=1)return false;s.vocalFX=v.at("vocalFX")!=0;
 if(v.at("stereoBypass")!=0&&v.at("stereoBypass")!=1)return false;s.stereoBypass=v.at("stereoBypass")!=0;
 if(v.at("applyPairWidths")!=0&&v.at("applyPairWidths")!=1)return false;s.applyPairWidths=v.at("applyPairWidths")!=0;
 if(!range("slope",0,24)||std::floor(v.at("slope"))!=v.at("slope"))return false;s.slope=static_cast<unsigned>(v.at("slope"));
 if(!range("soloMask",0,4095)||std::floor(v.at("soloMask"))!=v.at("soloMask"))return false;s.soloMask=static_cast<unsigned>(v.at("soloMask"));
 if(!range("muteMask",0,4095)||std::floor(v.at("muteMask"))!=v.at("muteMask"))return false;s.muteMask=static_cast<unsigned>(v.at("muteMask"));
 if(!range("bassSources",0,31)||std::floor(v.at("bassSources"))!=v.at("bassSources"))return false;s.bassSources=static_cast<unsigned>(v.at("bassSources"));
 if(!range("instrumentSolo",0,127)||std::floor(v.at("instrumentSolo"))!=v.at("instrumentSolo"))return false;s.instrumentSolo=static_cast<unsigned>(v.at("instrumentSolo"));
 if(!range("instrumentMute",0,127)||std::floor(v.at("instrumentMute"))!=v.at("instrumentMute"))return false;s.instrumentMute=static_cast<unsigned>(v.at("instrumentMute"));
 if(s.slope!=12&&s.slope!=24)return false;if((s.neural&&(s.spectral||s.hybrid))||(s.hybrid&&!s.spectral))return false;
 const char* stems[]={"drums","bass","other","vocals","guitar","piano","residual"};const char* ch[]={"FL","FR","C","LFE","SL","SR","TFL","TFR","TRL","TRR"};for(int i=0;i<7;i++)for(int j=0;j<10;j++){double x=v.at(std::string("send.")+stems[i]+"."+ch[j]);if(x<0||x>2)return false;s.instrumentSends[i][j]=x;}
 if(!legacy)for(unsigned k=0;k<7;k++){auto c=getInstrumentFX(s,k);std::string prefix=std::string("fx.")+fxStemNames[k]+".";
  auto flag=[&](const std::string& key,bool& dst){double x=v.at(key);if(x!=0&&x!=1)return false;dst=x!=0;return true;};
  if(k!=3){if(!flag(prefix+"enabled",c.enabled))return false;for(unsigned j=0;j<11;j++)c.value[j]=v.at(prefix+fxNames[j]);}
  for(unsigned j=0;j<5;j++)c.extra[j]=v.at(prefix+fxExtraNames[j]);if(!flag(prefix+"delta",c.delta)||!validInstrumentFX(c))return false;
  setInstrumentFX(s,k,c);
 }
 if(!oldGroups)for(unsigned i=0;i<6;i++){double x=v.at(std::string("group.")+groupNames[i]);if(x<0||x>2||std::abs(x*100-std::round(x*100))>0.0001)return false;s.groupGain[i]=std::round(x*100)/100;}
 if(!oldBus){for(auto key:{"bus.solo","bus.mute"})if(!range(key,0,16383)||std::floor(v.at(key))!=v.at(key))return false;s.busSolo=unsigned(v.at("bus.solo"));s.busMute=unsigned(v.at("bus.mute"));for(unsigned k=0;k<7;k++){std::string b=std::string("bus.")+stems[k]+".";double dual=v.at(b+"dual"),sub=v.at(b+"subtract");if((dual!=0&&dual!=1)||sub<0||sub>1)return false;s.dualBus[k]=dual!=0;s.fxSubtract[k]=sub;for(unsigned j=0;j<10;j++){double x=v.at(b+ch[j]);if(x<0||x>2)return false;s.fxSends[k][j]=x;}}}
 if(!oldGain)for(unsigned k=0;k<7;k++){double db=v.at(std::string("bus.")+stems[k]+".gainDb");if(!validFXGain(db))return false;s.fxGainDb[k]=db;}
 if(oldBus)initLegacyBusSends(s);
 if(schema->second<6)migrateLegacyGroupGains(s);else if(!hasUnityGroupBase(s))return false;
 if(oldChannel)seedChannelFX(s);else{double enabled=v.at("channelFX.enabled");if(enabled!=0&&enabled!=1)return false;s.channelFX=enabled!=0;for(unsigned k=0;k<5;k++){for(unsigned j=0;j<7;j++)s.channelFXGroupsConfig[k][j]=v.at(std::string("channelFX.")+channelFXGroups[k]+"."+channelFXNames[j]);if(!validChannelFX(s.channelFXGroupsConfig[k],k))return false;}}
 out=s;return true;
}
}
