// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <atomic>
#include <cstdint>
#include <sys/mman.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>

namespace kub {
constexpr int frames=2048, slots=64, events=512, stateBytes=8388608;
constexpr int memoryFD=3, audioFD=4;
constexpr uint32_t magic=0x4b554231;
using Atomic=std::atomic<int32_t>;
static_assert(Atomic::is_always_lock_free && std::atomic<float>::is_always_lock_free);
struct Note { int32_t at, length; uint8_t bytes[4]; };
struct Param {
    char name[64]{};
    std::atomic<float> fromHost{-1}, fromGuest{0};
};
struct alignas(64) Shared {
    uint32_t version=magic;
    int32_t instrument=0, latency=0, parameterCount=0, size=0;
    double rate=0;
    Atomic ready{0}, editor{0}, snapshot{0}, reset{0};
    char path[4096]{}, error[256]{}, name[128]{};
    Param params[slots];
    int32_t count=0, midiCount=0, playing=0, recording=0;
    double bpm=120, ppq=0;
    int64_t timeline=0;
    Note midi[events];
    float samples[2][frames];
    unsigned char state[stateBytes];
};
// Keep the entire 0.1.x memory layout intact. The helper detects the
// optional extension by mapping length, including during a live upgrade.
struct Edit {
    int32_t index;
    enum Action : int32_t { begin, change, end } action;
    float value;
};
struct alignas(64) Automation {
    static constexpr uint32_t capacity=2048;
    static_assert(std::atomic<uint32_t>::is_always_lock_free);
    uint8_t canEdit[slots]{};
    float defaults[slots]{};
    alignas(64) std::atomic<uint32_t> write{0};
    alignas(64) std::atomic<uint32_t> read{0};
    Edit queue[capacity]{};

    bool push(Edit e){
        const auto w=write.load(std::memory_order_relaxed);
        if(w-read.load(std::memory_order_acquire)>=capacity)return false;
        queue[w%capacity]=e;
        write.store(w+1,std::memory_order_release);
        return true;
    }
    bool pop(Edit& e){
        const auto r=read.load(std::memory_order_relaxed);
        if(r==write.load(std::memory_order_acquire))return false;
        e=queue[r%capacity];
        read.store(r+1,std::memory_order_release);
        return true;
    }
};
struct SharedBlock {
    Shared core;
    Automation automation;
};
inline bool transfer(int fd, bool sendByte) {
    char c='b';
    ssize_t n;
    do { n=sendByte?::send(fd,&c,1,0) : ::recv(fd,&c,1,0); } while (n<0 && errno==EINTR);
    return n==1;
}
inline void noPipe(int fd) { int on=1; setsockopt(fd,SOL_SOCKET,SO_NOSIGPIPE,&on,sizeof(on)); }
}
