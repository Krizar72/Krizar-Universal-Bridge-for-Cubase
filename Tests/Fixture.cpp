// SPDX-License-Identifier: AGPL-3.0-only
// Test-only MIDI instrument. Note 127 exits the helper to exercise failure handling.
#include <juce_audio_processors/juce_audio_processors.h>
#include <unistd.h>
using namespace juce;
struct Fixture final : AudioProcessor {
    AudioParameterFloat* gain;
    bool on=false;
    Fixture():AudioProcessor(BusesProperties().withOutput("Out",AudioChannelSet::stereo(),true)){
        addParameter(gain=new AudioParameterFloat(ParameterID{"gain",1},"Gain",NormalisableRange<float>(0.f,1.f),.5f));
    }
    const String getName() const override{return "KUBFixture";}
    bool acceptsMidi() const override{return true;}
    bool producesMidi() const override{return false;}
    double getTailLengthSeconds() const override{return 0;}
    int getNumPrograms() override{return 1;}
    int getCurrentProgram() override{return 0;}
    void setCurrentProgram(int) override{}
    const String getProgramName(int) override{return {};}
    void changeProgramName(int,const String&) override{}
    void prepareToPlay(double,int) override{on=false;}
    void releaseResources() override{}
    void processBlock(AudioBuffer<float>& b,MidiBuffer& midi) override {
        b.clear();
        int at=0;
        auto fill=[&](int end){for(;at<end;++at)if(on)
            for(int i=0;i<b.getNumChannels();i++)b.setSample(i,at,gain->get()*.1f);};
        for(auto e:midi){
            auto m=e.getMessage();fill(e.samplePosition);
            if(m.isNoteOn() && m.getNoteNumber()==127)_exit(77);
            if(m.isNoteOnOrOff())on=m.isNoteOn();
        }
        fill(b.getNumSamples());midi.clear();
    }
    void getStateInformation(MemoryBlock& b) override{MemoryOutputStream(b,false).writeFloat(gain->get());}
    void setStateInformation(const void* ptr,int n) override{if(n==4)*gain=MemoryInputStream(ptr,4,false).readFloat();}
    // A real Intel VST3 editor emits one two-step edit when it is visible.
    // The test host must receive it through both VST3 wrappers without
    // issuing a MIDI command or touching the bridge controls.
    struct Editor final : AudioProcessorEditor, private Timer {
        Fixture& synth;
        explicit Editor(Fixture& f):AudioProcessorEditor(f),synth(f){
            setSize(250,110);
            startTimer(35);
        }
        void timerCallback() override{
            if(!isShowing())return;
            stopTimer();
            auto* q=synth.gain;
            q->beginChangeGesture();
            q->setValueNotifyingHost(.75f);
            q->setValueNotifyingHost(.625f);
            q->endChangeGesture();
        }
    };
    bool hasEditor() const override{return true;}
    AudioProcessorEditor* createEditor() override{return new Editor(*this);}
};
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Fixture();}
