// SPDX-License-Identifier: AGPL-3.0-only
#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
using namespace juce;
static void check(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
static MemoryBlock component(MemoryBlock& state,const String& id={}){
    auto xml=AudioProcessor::getXmlFromBinary(state.getData(),(int)state.getSize());
    auto* node=xml?xml->getChildByName("IComponent"):nullptr;
    MemoryBlock data;
    check(node && data.fromBase64Encoding(node->getAllSubText()),"component unavailable");
    check(data.getSize()>=1033 && !std::memcmp(data.getData(),"KUB01",5),"invalid bridge state");
    if(id.isNotEmpty()){
        id.copyToUTF8((char*)data.getData()+5,1024);
        node->deleteAllChildElements();node->addTextElement(data.toBase64Encoding());
        AudioProcessor::copyXmlToBinary(*xml,state);
    }
    return data;
}
struct Capture final : AudioProcessorParameter::Listener {
    AudioProcessorParameter& q;
    std::vector<float> events;
    explicit Capture(AudioProcessorParameter& x):q(x){q.addListener(this);}
    ~Capture() override{q.removeListener(this);}
    void parameterGestureChanged(int,bool begin) override{events.push_back(begin?-1.f:-2.f);}
    void parameterValueChanged(int,float v) override{events.push_back(v);}
};
int main(int argc,char** argv) try {
    check(argc>=3,"Verify /absolute/bridge.vst3 S/Effect.vst3 [rate block [offline]]");
    ScopedJuceInitialiser_GUI gui;
    VST3PluginFormat fmt;
    OwnedArray<PluginDescription> types;
    fmt.findAllTypesForFile(types,argv[1]);
    check(types.size()==1,"missing bridge");
    bool synth=types[0]->isInstrument;
    String key=argv[2];
    check(!synth || key=="U/KUBFixture.vst3","expected test instrument");
    int rate=argc>3?atoi(argv[3]):48000,n=argc>4?atoi(argv[4]):512;
    check(n>=32 && n<=8192 && rate>0,"invalid configuration");
    auto create=[&]{
        String error;
        auto p=fmt.createInstanceFromDescription(*types[0],rate,n,error);
        check(bool(p),"create failed");
        p->releaseResources();p->enableAllBuses();p->prepareToPlay(rate,n);
        p->setNonRealtime(argc>5 && String(argv[5])=="offline");
        check(p->getTotalNumOutputChannels()==2,"expected stereo");
        return p;
    };
    auto p=create();
    AudioBuffer<float> audio(2,n);
    MidiBuffer midi;
    for(int c=0;c<2;++c)FloatVectorOperations::fill(audio.getWritePointer(c),.05f,n);
    p->processBlock(audio,midi);
    check(audio.getSample(0,0)==(synth?0.f:.05f),"empty fallback");
    MemoryBlock blank;
    p->getStateInformation(blank);
    const bool loadWhileOpen=rate==44100;
    auto pump=[](int ms){MessageManager::getInstance()->runDispatchLoopUntil(ms);};
    std::unique_ptr<AudioProcessorEditor> panel;
    DocumentWindow w("KUB Verify",Colours::black,0);
    w.setResizeLimits(1,1,4096,4096);
    auto openPanel=[&]{
        panel.reset(p->createEditorIfNeeded());
        check(panel && panel->getWidth()>0,"bridge panel");
        w.setContentNonOwned(panel.get(),true);
        w.setVisible(true);
    };
    if(loadWhileOpen){
        openPanel();
        pump(100);
        check(panel->getWidth()==766 && panel->getHeight()==426,"initial selector");
    }
    component(blank,key);
    p->setStateInformation(blank.getData(),(int)blank.getSize());
    std::cout<<key<<" "<<rate<<" Hz / "<<n<<std::endl;
    {
        auto* mapped=p->getParameters()[0];
        Capture capture(*mapped);
        pump(80);
        std::cout<<"Map "<<mapped->getName(64)<<" / "<<mapped->getDefaultValue()<<std::endl;
        check(mapped->getName(64)!="Control 01","guest name not published");
        if(synth){
            check(mapped->getName(64)=="Gain" && mapped->getDefaultValue()==.5f,"gain metadata");
            check(p->getParameters()[1]->getName(64)=="Bypass","second slot mapping");
            if(!panel)check(mapped->getValue()==.5f,"guest edited without opening panel");
        }
        if(!panel)openPanel();
        pump(360);
        std::cout<<"Panel "<<panel->getWidth()<<"x"<<panel->getHeight()<<std::endl;
        check(panel->getHeight()==52 && panel->getWidth()==416,"compact panel");
        if(synth){
            for(int i=0;i<20 && capture.events.size()<4;++i)pump(50);
            std::cout<<"Edit ";
            for(float v:capture.events)std::cout<<v<<" ";
            std::cout<<std::endl;
            check(capture.events==std::vector<float>{-1,.75f,.625f,-2},"guest gesture sequence");
            check(mapped->getValue()==.625f,"guest value");
        }
        w.clearContentComponent();
        w.setVisible(false);
        panel.reset();
    }
    auto render=[&](float expected){
        double sum=0,diff=0;
        for(int i=0;i<32;++i){
            auto wave=[&](int j){return float(.05*std::sin((i*n+j)*2*MathConstants<double>::pi*440./rate));};
            for(int c=0;c<2;++c)for(int j=0;j<n;++j)audio.setSample(c,j,wave(j));
            midi.clear();
            if(synth && i==0)midi.addEvent(MidiMessage::noteOn(1,60,1.f),12);
            p->processBlock(audio,midi);
            for(int c=0;c<2;++c)for(int j=0;j<n;++j){
                float v=audio.getSample(c,j);
                check(std::isfinite(v),"nonfinite");
                if(synth && std::abs(v-((i==0&&j<12)?0.f:expected))>=.00001f){
                    std::cout<<"FAIL block "<<i<<" sample "<<j<<" value "<<v<<" expected "<<expected<<std::endl;
                    check(false,"MIDI gain/timing");
                }
                sum+=v*v;diff+=std::abs(v-wave(j));
            }
        }
        std::cout<<"RMS "<<std::sqrt(sum/(64*n))<<" delta "<<diff<<std::endl;
        check(sum>1e-8 && diff>1e-5,"no processing");
    };
    render(.0625f);
    if(synth){
        auto* q=p->getParameters()[0];
        Capture capture(*q);
        q->setValue(.25f);
        audio.clear();midi.clear();p->processBlock(audio,midi);
        check(std::abs(audio.getSample(0,n-1)-.025f)<.00001f,"automation");
        pump(180);
        check(capture.events.empty(),"automation playback echoed an edit");
        check(q->getValue()==.25f,"readback");
        midi.addEvent(MidiMessage::noteOff(1,60),0);p->processBlock(audio,midi);
        check(audio.getMagnitude(0,n)==0.f,"note off");
    }
    MemoryBlock saved;p->getStateInformation(saved);
    auto data=component(saved);
    std::cout<<"guest bytes "<<data.getSize()-1033<<std::endl;
    check(data.getSize()>1033,"missing guest state");
    p->releaseResources();p.reset();
    p=create();
    p->setStateInformation(saved.getData(),(int)saved.getSize());
    pump(100);
    if(synth)check(p->getParameters()[0]->getName(64)=="Gain","title recall");
    render(.025f);
    if(synth){
        midi.clear();midi.addEvent(MidiMessage::noteOn(1,127,1.f),0);
        p->processBlock(audio,midi);midi.clear();p->processBlock(audio,midi);
        check(audio.getMagnitude(0,n)==0.f,"exit fallback");
    }
    p->releaseResources();std::cout<<"PASS"<<std::endl;
    return 0;
} catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}
