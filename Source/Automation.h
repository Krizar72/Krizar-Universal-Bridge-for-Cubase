// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#import <Cocoa/Cocoa.h>
#include "Protocol.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <pthread.h>

namespace kub {
// One producer (Intel message thread). The render thread only writes the
// existing value cache. A value from automation playback is not a new edit.
class GuestEdits final : private juce::AudioProcessorParameter::Listener {
    struct Pending {
        bool touching=false, sent=false, dirty=false;
        float value=0;
    };
    Pending state[slots];
    juce::AudioProcessor* processor=nullptr;
    Automation* output=nullptr;
    int count=0;
    bool active=false;

    bool valid(int i) const {
        return pthread_main_np() && active && i>=0 && i<count && output && output->canEdit[i];
    }
    void flush(int i) {
        auto& p=state[i];
        // Under pressure retain the final value and release, even if a whole
        // drag fits between two host ticks. Never wait for the other process.
        if(!p.sent && (p.touching || p.dirty)){
            if(!output->push({i,Edit::begin,0}))return;
            p.sent=true;
        }
        if(p.dirty){
            if(!output->push({i,Edit::change,p.value}))return;
            p.dirty=false;
        }
        if(p.sent && !p.touching && output->push({i,Edit::end,0}))p.sent=false;
    }
    void parameterGestureChanged(int i,bool start) override {
        if(!valid(i))return;
        state[i].touching=start;
        flush(i);
    }
    void parameterValueChanged(int i,float v) override {
        if(!valid(i) || !std::isfinite(v))return;
        auto& p=state[i];
        if(!p.touching) {
            // Some editors send only performEdit on a click or scroll.
            // Ignore unsolicited parameter sync, meters and preset refreshes.
            auto* event=NSApp.currentEvent;
            if(!event.window || NSProcessInfo.processInfo.systemUptime-event.timestamp>0.25)return;
            switch(event.type) {
                case NSEventTypeLeftMouseDown: case NSEventTypeLeftMouseDragged:
                case NSEventTypeLeftMouseUp: case NSEventTypeScrollWheel:
                case NSEventTypeKeyDown: break;
                default: return;
            }
        }
        p.value=juce::jlimit(0.f,1.f,v);
        p.dirty=true;
        flush(i);
    }
public:
    void attach(juce::AudioProcessor& p,Automation* channel,int n) {
        if(!channel)return; // A 0.1.x bridge can still launch this helper.
        processor=&p;output=channel;count=n;
        for(int i=0;i<n;++i){
            auto* q=p.getParameters()[i];
            output->canEdit[i]=q->isAutomatable();
            auto v=q->getDefaultValue();
            output->defaults[i]=std::isfinite(v)?juce::jlimit(0.f,1.f,v):0.f;
            jassert(i==q->getParameterIndex());
            q->addListener(this);
        }
    }
    void retry(){
        for(int i=0;i<count;++i)flush(i);
    }
    void start(){active=true;}
    void finish(){
        active=false;
        for(int i=0;i<count;++i){
            state[i].touching=false;
            flush(i);
        }
    }
    ~GuestEdits() override {
        for(int i=0;i<count;++i)processor->getParameters()[i]->removeListener(this);
    }
};
}
