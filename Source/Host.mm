// SPDX-License-Identifier: AGPL-3.0-only
#import <Cocoa/Cocoa.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <sys/stat.h>
#include <thread>
#include "Protocol.h"

namespace {
using namespace juce;
struct Clock final : AudioPlayHead {
    PositionInfo info;
    Optional<PositionInfo> getPosition() const override { return info; }
};
struct Window final : DocumentWindow {
    explicit Window(AudioPluginInstance& p)
        : DocumentWindow("Krizar Bridge  /  "+p.getName(),Colour(0xff171a22),closeButton) {
        setUsingNativeTitleBar(true);
        auto* panel=p.createEditorIfNeeded();
        if (!panel) panel=new GenericAudioProcessorEditor(p);
        setContentOwned(panel,true);
        setResizable(panel->isResizable(),false);
        centreWithSize(panel->getWidth(),panel->getHeight());
    }
    void closeButtonPressed() override { setVisible(false); }
};

struct Host {
    kub::Shared& s;
    VST3PluginFormat format;
    Clock playhead;
    std::unique_ptr<AudioPluginInstance> plugin;
    std::unique_ptr<Window> window;
    AudioBuffer<float> data;
    MidiBuffer midi;
    std::atomic<bool> done{false};
    int ins=0, outs=0;
    explicit Host(kub::Shared& sh):s(sh) {}
    bool fail(String message) {
        message.copyToUTF8(s.error,sizeof s.error); s.ready=-1; return false;
    }
    bool open() {
        OwnedArray<PluginDescription> types;
        format.findAllTypesForFile(types,String::fromUTF8(s.path));
        String error;
        for(auto* d:types) {
            if(d->isInstrument!=bool(s.instrument)) continue;
            plugin=format.createInstanceFromDescription(*d,s.rate,kub::frames,error);
            if(plugin)break;
        }
        if(!plugin) return fail(error.isNotEmpty()?error:types.isEmpty()?"Cannot load this VST3":
            "Wrong plug-in type. Try the other bridge.");
        auto& p=*plugin;
        p.releaseResources();
        p.disableNonMainBuses();
        for(bool input:{false,true}) {
            if (input && s.instrument) continue;
            auto* bus=p.getBus(input,0);
            if(!bus)return fail("Main bus missing");
            if(!bus->setCurrentLayout(AudioChannelSet::stereo()))
                bus->setCurrentLayout(AudioChannelSet::mono());
        }
        ins=p.getTotalNumInputChannels(); outs=p.getTotalNumOutputChannels();
        if ((!s.instrument && !ins) || outs<1 || outs>2 || ins>2)
            return fail("Requires a mono or stereo main bus");
        p.setRateAndBufferSizeDetails(s.rate,kub::frames);
        p.setPlayHead(&playhead);
        if(s.size>0 && s.size<=kub::stateBytes)p.setStateInformation(s.state,s.size);
        p.prepareToPlay(s.rate,kub::frames);
        data.setSize(jmax(ins,outs),kub::frames);
        midi.ensureSize(32768);
        s.latency=jmax(0,p.getLatencySamples());
        s.parameterCount=jmin(kub::slots,p.getParameters().size());
        for(int i=0;i<s.parameterCount;++i) {
            auto* q=p.getParameters()[i];
            q->getName(48).copyToUTF8(s.params[i].name,sizeof s.params[i].name);
            s.params[i].fromGuest=q->getValue();
        }
        p.getName().copyToUTF8(s.name,sizeof s.name);
        return true;
    }
    void render() {
        auto& p=*plugin;
        while(kub::transfer(kub::audioFD,false)) {
            std::atomic_thread_fence(std::memory_order_acquire);
            int n=s.count;
            if(n<=0 || n>kub::frames) break;
            auto& info=playhead.info;
            info.setBpm(s.bpm); info.setPpqPosition(s.ppq);
            info.setIsPlaying(s.playing); info.setIsRecording(s.recording);
            info.setTimeInSamples(s.timeline); info.setTimeInSeconds(s.timeline/s.rate);
            data.setSize(jmax(ins,outs),n,false,false,true);
            data.clear(); midi.clear();
            if (!s.instrument) {
                if(ins==1) {
                    data.copyFrom(0,0,s.samples[0],n,0.5f);
                    data.addFrom(0,0,s.samples[1],n,0.5f);
                } else for(int c=0;c<ins;++c)data.copyFrom(c,0,s.samples[c],n);
            }
            for(int i=0;i<jmin(s.midiCount,kub::events);++i){
                auto& e=s.midi[i];
                if(e.at>=0 && e.at<n && e.length>=1 && e.length<=3)
                    midi.addEvent(e.bytes,e.length,e.at);
            }
            if(s.reset.exchange(0))p.reset();
            for(int i=0;i<s.parameterCount;++i){
                float v=s.params[i].fromHost.exchange(-1);
                if(v>=0 && v<=1)p.getParameters()[i]->setValue(v);
            }
            { const ScopedLock l(p.getCallbackLock()); p.processBlock(data,midi); }
            for(int c=0;c<2;++c)std::memcpy(s.samples[c],data.getReadPointer(jmin(c,outs-1)),n*sizeof(float));
            for(int i=0;i<s.parameterCount;++i)s.params[i].fromGuest=p.getParameters()[i]->getValue();
            std::atomic_thread_fence(std::memory_order_release);
            if(!kub::transfer(kub::audioFD,true))break;
        }
        done=true;
    }
    void control() {
        if(s.editor.exchange(0)) {
            if (!window) window=std::make_unique<Window>(*plugin);
            window->setVisible(true); window->toFront(true);
            [NSApp activateIgnoringOtherApps:YES];
        }
        if(s.snapshot.load()==1) {
            MemoryBlock m;
            plugin->getStateInformation(m);
            if (m.getSize()<=kub::stateBytes) {
                s.size=(int)m.getSize();
                if(s.size)std::memcpy(s.state,m.getData(),m.getSize());
                s.snapshot=2;
            } else s.snapshot=-1;
        }
    }
    int run() {
        if(!open())return 2;
        std::thread audio([this]{
            pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE,0);
            render();
        });
        s.ready=1;
        while(!done) {
            @autoreleasepool {
                control();
                MessageManager::getInstance()->runDispatchLoopUntil(12);
            }
        }
        audio.join(); window.reset();
        plugin->releaseResources(); plugin->setPlayHead(nullptr);
        return 0;
    }
};
}
int main() {
    @autoreleasepool {
        struct stat st{};
        if(fstat(kub::memoryFD,&st)!=0 || st.st_size!=sizeof(kub::Shared))return 1;
        auto* s=(kub::Shared*)mmap(nullptr,sizeof(kub::Shared),PROT_READ|PROT_WRITE,MAP_SHARED,kub::memoryFD,0);
        if(s==MAP_FAILED || s->version!=kub::magic || s->rate<8000 || s->rate>384000)return 1;
        close(kub::memoryFD); kub::noPipe(kub::audioFD);
        ScopedJuceInitialiser_GUI gui;
        [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
        Host host(*s);
        return host.run();
    }
}
