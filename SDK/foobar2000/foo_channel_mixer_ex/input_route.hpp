#pragma once
namespace cmx {
// WAVEFORMATEXTENSIBLE masks, checked against the foobar2000 SDK in component.cpp.
constexpr unsigned stereoMask=3, quadBackMask=0x33, quadSideMask=0x603;
constexpr unsigned surroundBackMask=0x3f, surroundSideMask=0x60f;
enum class Route { bypass, stereo, quadBack, quadSide };
constexpr Route route(unsigned channels,unsigned mask,bool quadEnabled){
 if(channels==2&&mask==stereoMask)return Route::stereo;
 if(quadEnabled&&channels==4){if(mask==quadBackMask)return Route::quadBack;if(mask==quadSideMask)return Route::quadSide;}
 return Route::bypass;
}
constexpr unsigned outputMask(Route r){return r==Route::quadSide?surroundSideMask:surroundBackMask;}
}
