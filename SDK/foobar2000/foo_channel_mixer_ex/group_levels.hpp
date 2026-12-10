#pragma once
#include "factory_presets.hpp"
#include <array>
#include <algorithm>
#include <cmath>
namespace cmx {
struct GroupLevel { const wchar_t* label; int lo,hi,scale; };
inline constexpr std::array<GroupLevel,7> groupLevels{{
 {L"Front L/R",0,200,100}, {L"Center",0,200,100},
 {L"Surround L/R",0,200,100}, {L"Top Front L/R",0,200,100},
 {L"Top Rear L/R",0,200,100}, {L"LFE",0,200,100},
 {L"Headroom",-30,0,1}
}};
// Legacy mix levels are fixed at unity; only headroom shares a legacy control.
inline constexpr bool isGroupField(size_t i){return i==1||i==2||i==4||i==48||i==49||i==14||i==12;}
inline int groupLevelValue(const Settings& s,unsigned i){return i<6?int(std::lround(s.groupGain[i]*100)):int(std::lround(s.headroomDb));}
inline void setGroupLevel(Settings& s,unsigned i,int value){if(i>=groupLevels.size())return;const auto& g=groupLevels[i];double x=double(std::clamp(value,g.lo,g.hi))/g.scale;if(i<6)s.groupGain[i]=x;else s.headroomDb=x;}
inline void resetGroupLevels(Settings& s){unityGroupBase(s);s.groupGain.fill(1.);s.headroomDb=-6;}
}
