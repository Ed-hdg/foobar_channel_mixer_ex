#pragma once
#include <utility>
namespace cmx {
// An interrupted host call may have already consumed input, polled a result,
// or rendered a partial output. Never leave that stream available to the next
// call, even if the host has not called flush() yet. Preserve the original
// exception (including the host's abort exception).
template<class Work,class Reset> decltype(auto) guardedDspCall(Work&& work,Reset&& reset){
 try{return std::forward<Work>(work)();}
 catch(...){try{std::forward<Reset>(reset)();}catch(...){}throw;}
}
}
