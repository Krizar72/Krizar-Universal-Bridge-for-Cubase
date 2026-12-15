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
    component(blank,key);
    p->setStateInformation(blank.getData(),(int)blank.getSize());
    std::cout<<key<<" "<<rate<<" Hz / "<<n<<std::endl;
    {std::unique_ptr<AudioProcessorEditor> panel(p->createEditorIfNeeded());
     check(panel && panel->getWidth()>0,"bridge panel");
     DocumentWindow w("KUB Verify",Colours::black,0);
     w.setContentNonOwned(panel.get(),true);
     w.setVisible(true);
     MessageManager::getInstance()->runDispatchLoopUntil(140);
     w.clearContentComponent();}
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
                if(synth)check(std::abs(v-((i==0&&j<12)?0.f:expected))<.00001f,"MIDI gain/timing");
                sum+=v*v;diff+=std::abs(v-wave(j));
            }
        }
        std::cout<<"RMS "<<std::sqrt(sum/(64*n))<<" delta "<<diff<<std::endl;
        check(sum>1e-8 && diff>1e-5,"no processing");
    };
    render(.05f);
    if(synth){
        auto* q=p->getParameters()[0];
        check(q->getName(64).contains("01"),"control mapping");
        q->setValueNotifyingHost(.25f);
        audio.clear();midi.clear();p->processBlock(audio,midi);
        check(std::abs(audio.getSample(0,n-1)-.025f)<.00001f,"automation");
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
    render(.025f);
    if(synth){
        midi.clear();midi.addEvent(MidiMessage::noteOn(1,127,1.f),0);
        p->processBlock(audio,midi);midi.clear();p->processBlock(audio,midi);
        check(audio.getMagnitude(0,n)==0.f,"exit fallback");
    }
    p->releaseResources();std::cout<<"PASS"<<std::endl;
    return 0;
} catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}
