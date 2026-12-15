// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "Protocol.h"
#include <dlfcn.h>
#include <fcntl.h>
#include <poll.h>
#include <spawn.h>
#include <sys/wait.h>
#include <crt_externs.h>
#include <signal.h>
#include <limits.h>
#include <thread>
#include <mutex>
#include <cmath>

namespace kub {
using namespace juce;
struct Entry { String key, title; File file; };

inline bool intel(const File& file) {
    @autoreleasepool {
        auto* path=[NSString stringWithUTF8String:file.getFullPathName().toRawUTF8()];
        auto* arch=[NSBundle bundleWithPath:path].executableArchitectures;
        return [arch containsObject:@(NSBundleExecutableArchitectureX86_64)]
            && ![arch containsObject:@(NSBundleExecutableArchitectureARM64)];
    }
}
inline File root(bool user) {
    return (user?File::getSpecialLocation(File::userHomeDirectory):File("/")).getChildFile("Library/Audio/Plug-Ins/VST3");
}
inline File resolve(const String& key) {
    if(!(key.startsWith("U/") || key.startsWith("S/")) || !key.endsWithIgnoreCase(".vst3"))return {};
    auto rel=key.substring(2);
    if(rel.isEmpty() || rel.startsWithChar('/') || rel.contains("..") || rel.containsChar('\\'))return {};
    auto base=root(key.startsWithChar('U'));
    auto f=base.getChildFile(rel);
    char path[PATH_MAX],dir[PATH_MAX];
    if(!realpath(f.getFullPathName().toRawUTF8(),path) || !realpath(base.getFullPathName().toRawUTF8(),dir))return {};
    File verified(String::fromUTF8(path));
    if(!verified.isAChildOf(File(String::fromUTF8(dir))) || !verified.isDirectory() || !intel(verified))return {};
    return verified;
}
inline std::vector<Entry> scan() {
    std::vector<Entry> results;
    for(bool user:{true,false}) {
        auto base=root(user);
        auto visit=[&](auto&& self,const File& dir,int depth)->void {
            if(depth>8)return;
            for(auto& child:dir.findChildFiles(File::findDirectories|File::ignoreHiddenFiles,false)) {
                if(child.isSymbolicLink())continue;
                if(!child.hasFileExtension("vst3")) { self(self,child,depth+1);continue; }
                if(intel(child))results.push_back({String(user?"U/":"S/")+child.getRelativePathFrom(base),
                   child.getFileNameWithoutExtension(),child});
            }
        };
        visit(visit,base,0);
    }
    std::sort(results.begin(),results.end(),[](auto& a,auto& b){return a.title.compareIgnoreCase(b.title)<0;});
    return results;
}

class Session {
    pid_t pid=-1;
    int socket=-1;
    static File worker() {
        Dl_info d{};
        if(!dladdr((const void*)&worker,&d))return {};
        return File(String::fromUTF8(d.dli_fname)).getParentDirectory().getParentDirectory()
            .getChildFile("Helpers/KUBHost");
    }
    bool exited() {
        if(pid<=0)return true;
        int code=0;
        auto r=waitpid(pid,&code,WNOHANG);
        if(r==pid || (r<0 && errno==ECHILD)){pid=-1;return true;}
        return false;
    }
public:
    Shared* data=nullptr;
    Automation* automation=nullptr;
    std::atomic<bool> failed{false};
    String key;
    Session()=default;
    Session(const Session&)=delete;
    ~Session() {
        if(socket>=0){shutdown(socket,SHUT_RDWR);close(socket);}
        for(int i=0;i<60&&!exited();++i)Thread::sleep(5);
        if(!exited()){kill(pid,SIGKILL);while(waitpid(pid,nullptr,0)<0&&errno==EINTR){}}
        if(data)munmap(data,sizeof(SharedBlock));
    }
    String start(String id, const File& file, bool synth,double rate,const MemoryBlock& restore) {
        key=id;
        auto helper=worker();
        if(!helper.existsAsFile())return "KUBHost missing. Reinstall the bridge.";
        auto path=File::getSpecialLocation(File::tempDirectory).getChildFile("kub.XXXXXX").getFullPathName().toStdString();
        int mem=mkstemp(path.data());
        if(mem<0)return "Cannot create audio buffer";
        unlink(path.c_str());
        fcntl(mem,F_SETFD,FD_CLOEXEC);
        void* map=MAP_FAILED;
        if(!ftruncate(mem,sizeof(SharedBlock)))map=mmap(nullptr,sizeof(SharedBlock),PROT_READ|PROT_WRITE,MAP_SHARED,mem,0);
        if(map==MAP_FAILED){close(mem);return "Cannot map audio buffer";}
        auto* block=new(map) SharedBlock;
        data=&block->core;
        automation=&block->automation;
        auto& s=*data;
        s.instrument=synth; s.rate=rate;
        file.getFullPathName().copyToUTF8(s.path,sizeof s.path);
        if(restore.getSize()<=stateBytes && restore.getSize()) {
            s.size=(int)restore.getSize();
            std::memcpy(s.state,restore.getData(),restore.getSize());
        }
        int pair[2];
        if(socketpair(AF_UNIX,SOCK_STREAM,0,pair)){close(mem);return "Cannot open audio channel";}
        socket=pair[0]; noPipe(socket);
        fcntl(socket,F_SETFD,FD_CLOEXEC);
        // Keep the sources clear of the two well-known child descriptor numbers.
        int a=fcntl(mem,F_DUPFD_CLOEXEC,10),b=fcntl(pair[1],F_DUPFD_CLOEXEC,10);
        close(mem); close(pair[1]);
        if(a<0 || b<0){if(a>=0)close(a);if(b>=0)close(b);return "Descriptor limit reached";}
        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        posix_spawn_file_actions_adddup2(&actions,a,memoryFD);
        posix_spawn_file_actions_adddup2(&actions,b,audioFD);
        posix_spawnattr_t attr; posix_spawnattr_init(&attr);
        posix_spawnattr_setflags(&attr,POSIX_SPAWN_CLOEXEC_DEFAULT);
        auto exe=helper.getFullPathName().toStdString();
        char* args[]={exe.data(),nullptr};
        int rc=posix_spawn(&pid,exe.c_str(),&actions,&attr,args,*_NSGetEnviron());
        posix_spawn_file_actions_destroy(&actions);posix_spawnattr_destroy(&attr);
        close(a);close(b);
        if(rc){pid=-1;return "Intel helper unavailable. Check Rosetta and signing.";}
        for(int i=0;i<2000;++i) {
            if(s.ready==1)return {};
            if(s.ready<0)return String::fromUTF8(s.error);
            if(exited())return "Guest stopped during loading";
            Thread::sleep(5);
        }
        return "Guest load timeout";
    }
    void requestEditor() {
        if (failed || !data || pid <= 0) return;
        if (@available(macOS 14.0, *)) {
            if (NSApp.active) {
                auto* helper = [NSRunningApplication runningApplicationWithProcessIdentifier:pid];
                if (helper) [NSApp yieldActivationToApplication:helper];
            }
        }
        data->editor = 1;
    }
    bool exchange(bool offline) {
        std::atomic_thread_fence(std::memory_order_release);
        pollfd p{socket,POLLIN,0};
        if(!transfer(socket,true) || poll(&p,1,offline?2000:50)<=0 || !transfer(socket,false)) {
            failed=true; return false;
        }
        std::atomic_thread_fence(std::memory_order_acquire);
        return true;
    }
    bool save(MemoryBlock& state) {
        if(failed)return false;
        auto& s=*data;
        if(s.snapshot.load()!=1)s.snapshot=1;
        for(int i=0;i<250 && s.snapshot==1;++i)Thread::sleep(2);
        if(s.snapshot!=2 || s.size<0 || s.size>stateBytes)return false;
        state.setSize((size_t)s.size);
        if(s.size)std::memcpy(state.getData(),s.state,s.size);
        s.snapshot=0;
        return true;
    }
};
}
