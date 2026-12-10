#pragma once
#include <array>
#include <memory>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <atomic>
namespace cmx {
// Meter-only clock. Freezes during pause; never consulted by audio scheduling.
class MeterClock {
 mutable std::mutex mutex;
 double offset=0, pausedAt=0;
 bool paused=false, playing=false;
public:
 struct State {double time;bool playing,paused;};
 static double wall(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
 void set(bool play,bool pause,double t=wall()){
  std::lock_guard<std::mutex> l(mutex);
  if(paused&&!pause)offset+=t-pausedAt;
  if(!paused&&pause)pausedAt=t;
  playing=play;paused=pause;
 }
 State get(double t=wall())const{std::lock_guard<std::mutex> l(mutex);return { (paused?pausedAt:t)-offset,playing,paused};}
};
inline MeterClock meterClock;
// Offset relative to the SDK playback clock. Positive = show older samples.
inline std::atomic<int> meterDelayMs{0};
inline std::atomic<double> meterWallOrigin{-1};
class MeterSampleTimeline {
 double seconds=0; bool anchored=false;
public:
 double position() const { return seconds; }
 double begin(double wall=meterClock.get().time) {
  if(!anchored){meterWallOrigin.store(wall-seconds);anchored=true;}
  return seconds;
 }
 void advance(size_t frames,unsigned rate){if(rate)seconds+=double(frames)/rate;}
 void reset(){seconds=0;anchored=false;meterWallOrigin.store(-1);}
};
// When the host clock is unavailable, estimate using the first output time and
// the previous 3-second calibration; never re-anchor to individual bursts.
inline double meterTarget(double absolute,bool sdk,double wall,int offset,double origin){
 if(!sdk&&origin<0)return -1.;
 return (sdk?absolute:wall-origin-3.)-offset*.001;
}
// Non-destructive fixed-size history. Each HUD may independently read the same timeline.
// Entries are positioned in sample time, not one wall-clock timestamp per inference burst.
template<class Frame,unsigned Capacity=900> struct MeterHistory {
 struct Entry {Frame frame{};double time=0;uint64_t serial=0;};
 // Allocate once at history construction (component load for global histories).
 // Keep the large ring out of the DLL's initialized static data section.
 // push/clear/read do not allocate; storage stays fixed for the full lifetime.
 std::unique_ptr<Entry[]> entries=std::make_unique<Entry[]>(Capacity);
 unsigned head=0,count=0;uint64_t nextSerial=1;double nextTime=0;
 bool empty()const{return !count;} unsigned size()const{return count;}
 void clear(){head=count=0;nextTime=0;}
 const Entry& at(unsigned i)const{return entries[(head+i)%Capacity];}
 void pushAt(const Frame& f,double time){
  if(count&&time<at(count-1).time-1e-8)clear();
  if(count==Capacity){head=(head+1)%Capacity;--count;}
  entries[(head+count)%Capacity]={f,time,nextSerial++};++count;
 }
 // Compatibility helpers used by standalone tests only; production producers
 // use explicit sample timestamps and never re-anchor on a wall-clock gap.
 void push(const Frame& f,double now,double period=1./60.){
  if(!count||now-nextTime>.5)nextTime=now;
  const double t=nextTime;pushAt(f,t);nextTime=t+period;
 }
 // Index of newest frame at or before target, or -1 if the target is too early.
 int find(double target)const{
  unsigned lo=0,hi=count;while(lo<hi){unsigned mid=lo+(hi-lo)/2;if(at(mid).time<=target)lo=mid+1;else hi=mid;}
  return lo?int(lo-1):-1;
 }
 // Keep these aliases for existing portable meter tests.
 void push(const Frame& f){push(f,meterClock.get().time);}
 Frame pop(){auto f=at(0).frame;head=(head+1)%Capacity;--count;return f;}
};
struct MeterReadCursor {uint64_t serial=0;int delay=-1;void reset(){serial=0;delay=-1;}};
// Ballistics are updated from due frames only. On re-calibration/reopening, jump to
// the chosen time rather than replaying an entire history of peaks.
template<class History,class Fn> bool readMeterHistory(const History& h,MeterReadCursor& cursor,double target,int delay,Fn consume){
 int last=h.find(target);
 if(last<0){cursor.serial=0;cursor.delay=delay;return false;}
 const auto& end=h.at(unsigned(last));
 if(target-end.time>.15){cursor.serial=end.serial;cursor.delay=delay;return false;}
 bool jump=cursor.delay!=delay||!cursor.serial||cursor.serial>end.serial||end.serial-cursor.serial>15;
 if(jump){consume(end.frame,true);cursor.serial=end.serial;cursor.delay=delay;return true;}
 if(cursor.serial==end.serial)return true;
 for(int i=(std::max)(0,last-15);i<=last;++i){const auto& e=h.at(unsigned(i));if(e.serial>cursor.serial)consume(e.frame,false);}
 cursor.serial=end.serial;cursor.delay=delay;return true;
}
}
