#pragma once
#include <cstddef>
#include <stdexcept>
namespace cmxbridge {
struct StreamProfile {unsigned windowMs,hopMs;};
inline constexpr StreamProfile referenceStreamProfile{6000,2000};
// IDs 0..3 were serialized before v0.9.3. All migrate to Reference.
inline constexpr bool validLegacyStreamProfile(unsigned i){return i<4;}
inline StreamProfile streamProfile(unsigned i){if(i!=0)throw std::invalid_argument("Only Reference streaming is supported");return referenceStreamProfile;}
inline size_t profileFrames(unsigned rate,unsigned ms){return size_t((static_cast<unsigned long long>(rate)*ms+500)/1000);}
}
