#pragma once
#include <memory>
#include <mutex>
#include <utility>
#include <cstdint>
namespace cmx {
// An exclusive lease, never a shared active client. A returned worker may still
// have a retired request; its new owner must reap it before starting a stream.
// The slot holds at most one idle worker. Never destroy a worker under the lock.
template<class Worker> class IdleWorkerCache {
 std::mutex mutex;
 std::unique_ptr<Worker> idle;
 bool closed=false;
 uint64_t epoch=1;
public:
 uint64_t generation(){std::lock_guard<std::mutex> l(mutex);return epoch;}
 // Invalidate idle workers and outstanding leases without touching active sessions.
 void clear(){std::unique_ptr<Worker> old;{std::lock_guard<std::mutex> l(mutex);if(!closed){++epoch;old=std::move(idle);}}}
 std::unique_ptr<Worker> take(unsigned stems){
  std::unique_ptr<Worker> result;
  {std::lock_guard<std::mutex> l(mutex);if(!closed)result=std::move(idle);}
  if(result&&(result->stems()!=stems||!result->healthy()))result.reset();
  return result;
 }
 bool put(std::unique_ptr<Worker> worker,uint64_t lease){
  if(!worker||!worker->healthy())return false;
  worker->retire();
  {std::lock_guard<std::mutex> l(mutex);if(closed||lease!=epoch)return false;idle.swap(worker);}
  return true;
 }
 void shutdown(){std::unique_ptr<Worker> old;{std::lock_guard<std::mutex> l(mutex);closed=true;old=std::move(idle);}}
};
}
