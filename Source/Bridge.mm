// SPDX-License-Identifier: AGPL-3.0-only
#import <Cocoa/Cocoa.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Session.h"
namespace {
using namespace juce;
constexpr bool instrument=JucePlugin_IsSynth;
struct Slot final : AudioProcessorParameterWithID {
    std::atomic<float> value{0},pending{-1},initial{0};
    mutable std::mutex titleLock;
    String title;
    void configure(String next,float def){
        std::lock_guard lock(titleLock);
        title=next.trim();
        initial=def;
    }
    String getName(int n) const override {
        std::lock_guard lock(titleLock);
        if(title.isEmpty())return AudioProcessorParameterWithID::getName(n);
        return n>0?title.substring(0,n):title;
    }
    explicit Slot(int i):AudioProcessorParameterWithID(ParameterID{"kub"+String(i+1),1},
        "Control "+String(i+1).paddedLeft('0',2)){}
    float getValue() const override{return value.load();}
    float getDefaultValue() const override{return initial.load();}
    void setValue(float v) override{
        if(!std::isfinite(v))return;
        v=jlimit(0.f,1.f,v);
        value=v;pending=v;
    }
    float getValueForText(const String& t) const override{return jlimit(0.f,1.f,t.getFloatValue()/100.f);}
    String getText(float v,int) const override{return String(v*100,2)+"%";}
};
class Bridge final : public AudioProcessor, private Timer {
    std::unique_ptr<kub::Session> session;
    std::mutex control;
    SpinLock gate;
    std::array<Slot*,kub::slots> knobs{};
    std::atomic<uint64_t> revision{0};
    uint64_t displayed=0;
    bool wasConnected=false;
    enum Origin : unsigned { guest=1, local=2 };
    unsigned touches[kub::slots]{};
    void touch(int index,Origin source,bool down){
        auto& mask=touches[index];
        const bool wasDown=mask!=0;
        mask=down?(mask|source):(mask&~source);
        if(!wasDown && mask)knobs[index]->beginChangeGesture();
        if(wasDown && !mask)knobs[index]->endChangeGesture();
    }
    void releaseGuest(){
        for(int i=0;i<kub::slots;++i)touch(i,guest,false);
    }
    void timerCallback() override {
        // Copy a bounded batch. Host callbacks can synchronously ask for
        // state, so never call them with control or the audio gate held.
        kub::Edit batch[256];
        int n=0;
        bool online;
        uint64_t current;
        {
            std::unique_lock lock(control,std::try_to_lock);
            if(!lock)return;
            current=revision.load();
            online=session && !session->failed;
            if(online)
                while(n<256 && session->automation->pop(batch[n]))++n;
        }
        if(current!=displayed || (wasConnected && !online))releaseGuest();
        wasConnected=online;
        if(current!=displayed){
            displayed=current;
            updateHostDisplay(ChangeDetails().withParameterInfoChanged(true));
        }
        for(int j=0;j<n && current==revision.load();++j){
            const auto& e=batch[j];
            if(!isPositiveAndBelow(e.index,kub::slots))continue;
            if(e.action==kub::Edit::begin)touch(e.index,guest,true);
            if(e.action==kub::Edit::end)touch(e.index,guest,false);
            if(e.action==kub::Edit::change && (touches[e.index]&guest)
                && e.value>=0 && e.value<=1){
                auto* slot=knobs[e.index];
                // The guest already applied this value. Avoid setValue(),
                // which would enqueue the same edit for the next block.
                slot->value=e.value;
                slot->sendValueChangedMessageToListeners(e.value);
            }
        }
    }
    String key,message="Select an Intel VST3";
    MemoryBlock snapshot;
    double rate=0;
    bool active=false, stateWarning=false;
    int64_t timeline=0;
    static BusesProperties buses() {
        BusesProperties b;
        if(!instrument)b.addBus(true,"Input",AudioChannelSet::stereo(),true);
        b.addBus(false,"Output",AudioChannelSet::stereo(),true);
        return b;
    }
    void capture() {
        if(session)stateWarning=session->failed || !session->save(snapshot);
    }
    void swapSession(std::unique_ptr<kub::Session> next) {
        int latency=0;
        {
            SpinLock::ScopedLockType lock(gate);
            session.swap(next);
            for(int i=0;i<kub::slots;++i){
                knobs[i]->pending=-1;
                knobs[i]->value=(session && i<session->data->parameterCount)?
                    session->data->params[i].fromGuest.load():0.f;
            }
            if(session)latency=session->data->latency;
        }
        for(int i=0;i<kub::slots;++i){
            const bool mapped=session && i<session->data->parameterCount;
            knobs[i]->configure(mapped?String::fromUTF8(session->data->params[i].name):String{},
                                mapped?session->automation->defaults[i]:0.f);
        }
        ++revision;
        setLatencySamples(latency);
    }
    bool load(const String& id,const MemoryBlock& saved,bool keepOld) {
        if(id.isEmpty()){stateWarning=false;swapSession({});key.clear();snapshot.reset();message="Select an Intel VST3";return true;}
        File file=kub::resolve(id);
        auto candidate=std::make_unique<kub::Session>();
        String error=file==File()?"Intel VST3 missing or incompatible":candidate->start(id,file,instrument,rate,saved);
        if(error.isNotEmpty()){
            if(!keepOld){swapSession({});key=id;snapshot=saved;}
            message=error;return false;
        }
        message="Connected";key=id;snapshot=saved;stateWarning=false;
        swapSession(std::move(candidate));return true;
    }
public:
    std::atomic<float> peak{0};
    Bridge():AudioProcessor(buses()) {
        for(int i=0;i<kub::slots;++i)addParameter(knobs[i]=new Slot(i));
        startTimerHz(100);
    }
    ~Bridge() override {
        stopTimer();
        releaseGuest();
        session.reset();
    }
    const String getName() const override{return JucePlugin_Name;}
    bool acceptsMidi() const override{return true;}
    bool producesMidi() const override{return false;}
    double getTailLengthSeconds() const override{return 10;}
    int getNumPrograms() override{return 1;}
    int getCurrentProgram() override{return 0;}
    void setCurrentProgram(int) override{}
    const String getProgramName(int) override{return {};}
    void changeProgramName(int,const String&) override{}
    bool isBusesLayoutSupported(const BusesLayout& l)const override{
        auto o=l.getMainOutputChannelSet();
        return (o==AudioChannelSet::stereo() || o==AudioChannelSet::mono()) &&
               (instrument || o==l.getMainInputChannelSet());
    }
    void prepareToPlay(double hz,int) override{
        std::lock_guard lock(control);
        active=true;timeline=0;
        if(rate!=hz || !session || session->failed){
            capture();rate=hz;
            if(key.isNotEmpty())load(key,snapshot,false);
        } else session->data->reset=1;
    }
    void releaseResources() override{
        std::lock_guard lock(control); active=false;
        if(session)session->data->reset=1;
    }
    void reset() override{
        SpinLock::ScopedTryLockType lock(gate);
        if(lock.isLocked() && session)session->data->reset=1;
    }
    void processBlock(juce::AudioBuffer<float>& buffer,MidiBuffer& midi) override {
        ScopedNoDenormals denormals;
        if(instrument)buffer.clear();
        SpinLock::ScopedTryLockType lock(gate);
        if(!lock.isLocked() || !session || session->failed || !buffer.getNumChannels()){
            midi.clear();return;
        }
        auto& s=*session->data;
        const int channels=buffer.getNumChannels();
        s.playing=0;s.recording=0;s.bpm=120;s.ppq=0;
        if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()){
            s.playing=pos->getIsPlaying();s.recording=pos->getIsRecording();
            if(auto t=pos->getTimeInSamples())timeline=*t;
            if(auto t=pos->getBpm())s.bpm=*t;
            if(auto t=pos->getPpqPosition())s.ppq=*t;
        }
        float level=0;
        for(int offset=0;offset<buffer.getNumSamples();offset+=kub::frames) {
            s.timeline=timeline;
            int n=s.count=jmin(kub::frames,buffer.getNumSamples()-offset);
            for(int c=0;c<2;++c)std::memcpy(s.samples[c],buffer.getReadPointer(jmin(c,channels-1),offset),n*sizeof(float));
            s.midiCount=0;
            for(auto event:midi){
                int at=event.samplePosition-offset;
                if(at<0 || at>=n || event.numBytes<1 || event.numBytes>3 || s.midiCount>=kub::events)continue;
                auto& e=s.midi[s.midiCount++];e.at=at;e.length=event.numBytes;
                std::memcpy(e.bytes,event.data,e.length);
            }
            for(int i=0;i<s.parameterCount;++i){
                float v=knobs[i]->pending.exchange(-1);
                if(v>=0)s.params[i].fromHost=v;
            }
            if(!session->exchange(isNonRealtime())){
                if(instrument)buffer.clear();
                break;
            }
            timeline+=n;s.ppq+=n*s.bpm/(60.0*rate);
            for(int i=0;i<s.parameterCount;++i)
                if(knobs[i]->pending.load()<0)knobs[i]->value=s.params[i].fromGuest.load();
            for(int c=0;c<channels;++c){
                auto* dst=buffer.getWritePointer(c,offset);
                for(int j=0;j<n;++j){
                    float v=channels==1?0.5f*(s.samples[0][j]+s.samples[1][j]):s.samples[c][j];
                    dst[j]=std::isfinite(v)?v:0.f;
                    level=jmax(level,std::abs(dst[j]));
                }
            }
        }
        peak=level;midi.clear();
    }
    void getStateInformation(MemoryBlock& dest) override {
        std::lock_guard lock(control);capture();
        MemoryOutputStream out(dest,false);
        out.write("KUB01",5);
        char id[1024]={};key.copyToUTF8(id,sizeof id);
        out.write(id,sizeof id);
        out.writeInt((int)snapshot.getSize());
        if(snapshot.getSize())out.write(snapshot.getData(),snapshot.getSize());
    }
    void setStateInformation(const void* ptr,int bytes) override {
        if(!ptr || bytes<1033 || bytes>1033+kub::stateBytes || std::memcmp(ptr,"KUB01",5))return;
        MemoryInputStream stream(ptr,(size_t)bytes,false);
        stream.skipNextBytes(5);char id[1024];stream.read(id,1024);
        int n=stream.readInt();
        if(id[1023] || !CharPointer_UTF8::isValidString(id,1024) || n!=bytes-1033)return;
        String next=String::fromUTF8(id);
        MemoryBlock saved;stream.readIntoMemoryBlock(saved,n);
        std::lock_guard lock(control);
        if(active || session)load(next,saved,false);
        else {swapSession({});key=next;snapshot=saved;}
    }
    bool hasEditor() const override{return true;}
    AudioProcessorEditor* createEditor() override;
    void choose(String id) {
        {std::lock_guard lock(control);
            if(!rate)rate=44100;
            load(id,{},true);}
        updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
    }
    void show(bool focus=true){
        std::lock_guard lock(control);
        if(!session || session->failed)return;
        if(focus)session->requestEditor();
        else session->data->editor=2;
    }
    void hideEditor(){
        std::lock_guard lock(control);
        if(session)session->data->editor=-1;
    }
    struct Info {String name,detail,id;StringArray labels;uint64_t revision=0;bool online=false;};
    Info info(){
        std::lock_guard lock(control);
        Info out;
        out.revision=revision.load();
        out.id=key;out.detail=message;
        out.name=key.isEmpty()?"No plug-in loaded":key.fromLastOccurrenceOf("/",false,false);
        if(session && session->failed)out.detail="Guest stopped. Reload to reconnect.";
        if(session && !session->failed){
            auto& s=*session->data;out.online=true;out.name=String::fromUTF8(s.name);
            if(stateWarning)out.detail="Could not save guest state";
            for(int i=0;i<s.parameterCount;++i)out.labels.add(String::fromUTF8(s.params[i].name));
        }
        return out;
    }
    void uiTouch(int i,bool down){touch(i,local,down);}
    void setFromUI(int i,float v){knobs[i]->setValueNotifyingHost(v);}
    float value(int i)const{return knobs[i]->getValue();}
};

class Panel final : public AudioProcessorEditor, private Timer {
    Bridge& host;
    ComboBox menu,bank;
    TextButton refresh{"Scan"},connect{"Load"},open{"Open editor"},remove{"Unload"},toggle{"Controls"};
    std::array<Slider,8> controls;
    std::vector<kub::Entry> entries;
    Bridge::Info status;
    Colour mint{0xff71e5bf},white{0xffedf2fa},soft{0xffa4afc3},card{0xff202734};
    bool compact=false, presented=false;
    int page=0;
    void layout(bool slim){
        compact=slim;
        menu.setVisible(!slim);refresh.setVisible(!slim);connect.setVisible(!slim);
        bank.setVisible(!slim);remove.setVisible(!slim);
        for(auto& c:controls)c.setVisible(!slim);
        toggle.setVisible(status.online);
        toggle.setButtonText(slim?"Controls":"Collapse");
        open.setButtonText(slim?"Editor":"Open editor");
        if(slim){
            open.setBounds(230,10,78,32);
            toggle.setBounds(316,10,88,32);
            setSize(416,52);
        } else {
            open.setBounds(502,149,126,36);
            toggle.setBounds(442,225,112,30);
            setSize(766,426);
        }
        repaint();
    }
    float level=0;
    void scan(){
        auto selected=menu.getSelectedItemIndex();
        auto id=selected>=0?entries[(size_t)selected].key:host.info().id;
        entries=kub::scan();
        menu.clear(dontSendNotification);
        menu.setTextWhenNothingSelected(entries.empty()?"No Intel-only VST3 found":"Choose an Intel VST3");
        int idx=0;
        for(auto& e:entries){
            menu.addItem(e.title+"   /   "+e.key.substring(0,1),++idx);
            if(e.key==id)menu.setSelectedId(idx,dontSendNotification);
        }
        connect.setEnabled(menu.getSelectedId()>0);
    }
    void timerCallback() override {
        const auto previous=status.revision;
        status=host.info();
        if(status.revision!=previous || (!status.online && compact)){
            if(!status.online && entries.empty())scan();
            presented=false;
            layout(status.online);
        }
        if(status.online && !presented && isShowing()){
            presented=true;
            host.show(false);
        }
        level=jmin(1.f,jmax(level*0.82f,host.peak.exchange(0.f)));
        open.setEnabled(status.online);
        remove.setEnabled(status.id.isNotEmpty());
        if(compact){repaint();return;}
        for(int i=0;i<8;i++){
            int index=page*8+i;
            auto& c=controls[i];
            c.setEnabled(index<status.labels.size());
            if(!c.isMouseButtonDown())c.setValue(host.value(index),dontSendNotification);
        }
        repaint();
    }
public:
    explicit Panel(Bridge& b):AudioProcessorEditor(b),host(b) {
        for(auto* c:{&menu,&bank}){
            addAndMakeVisible(c);
            c->setColour(ComboBox::backgroundColourId,card);
            c->setColour(ComboBox::outlineColourId,Colour(0xff3a4659));
        }
        for(auto* c:{&refresh,&connect,&open,&remove,&toggle}){
            addAndMakeVisible(c);
            c->setColour(TextButton::buttonColourId,c==&connect?mint:card.brighter(.11f));
            c->setColour(TextButton::textColourOffId,c==&connect?card:white);
        }
        for(int i=0;i<8;i++){
            bank.addItem("Controls "+String(i*8+1).paddedLeft('0',2)+" - "+String(i*8+8),i+1);
            auto& c=controls[i];
            addAndMakeVisible(c);
            c.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            c.setTextBoxStyle(Slider::NoTextBox,false,0,0);
            c.setRange(0,1,0.0001);
            c.setColour(Slider::rotarySliderFillColourId,mint);
            c.setColour(Slider::rotarySliderOutlineColourId,Colour(0xff374356));
            c.setColour(Slider::thumbColourId,white);
            c.onDragStart=[this,i]{host.uiTouch(page*8+i,true);};
            c.onDragEnd=[this,i]{host.uiTouch(page*8+i,false);};
            c.onValueChange=[this,i]{host.setFromUI(page*8+i,(float)controls[i].getValue());};
            c.setBounds(24+i*90,267,82,82);
        }
        bank.setSelectedId(1,dontSendNotification);
        bank.onChange=[this]{page=bank.getSelectedId()-1;timerCallback();};
        menu.onChange=[this]{connect.setEnabled(menu.getSelectedId()>0);};
        refresh.onClick=[this]{scan();};
        connect.onClick=[this]{int i=menu.getSelectedItemIndex();if(i>=0)host.choose(entries[(size_t)i].key);timerCallback();};
        open.onClick=[this]{presented=true;host.show();};
        remove.onClick=[this]{host.choose({});timerCallback();};
        menu.setBounds(26,79,504,36);refresh.setBounds(540,79,86,36);
        connect.setBounds(636,79,104,36);open.setBounds(502,149,126,36);
        remove.setBounds(638,149,90,36);bank.setBounds(568,225,172,30);
        status=host.info();
        layout(status.online);
        if(!compact)scan();
        toggle.onClick=[this]{if(compact)scan();layout(!compact);};
        timerCallback();
        startTimerHz(12);
    }
    ~Panel() override {
        stopTimer();
        for(int i=0;i<8;++i)host.uiTouch(page*8+i,false);
        if(presented)host.hideEditor();
    }
    void visibilityChanged() override {
        if(!isShowing() && presented){
            host.hideEditor();
            presented=false;
        }
    }
    void paint(Graphics& g) override {
        g.fillAll(Colour(0xff111722));
        auto text=[&](String s,Colour c,float size,int x,int y,int w,bool centre=false){
            g.setColour(c);g.setFont(FontOptions(size));
            g.drawFittedText(s,x,y,w,24,centre?Justification::centred:Justification::centredLeft,1);
        };
        if(compact){
            const bool warning=status.detail!="Connected";
            g.setColour(warning?Colour(0xffefb764):mint);g.fillEllipse(14,22,8,8);
            text(status.name,white,16,32,warning?4:14,188);
            if(warning)text(status.detail,soft,12,32,24,188);
            return;
        }
        text("K R I Z A R",mint,16,26,23,106);
        text(instrument?"Universal Bridge   /   Instrument":"Universal Bridge   /   FX",white,23,136,23,422);
        text(String::fromUTF8("ARM64   →   INTEL 64"),soft,14,586,23,154,true);
        g.setColour(card);g.fillRoundedRectangle(26,134,714,68,8);
        g.setColour(status.online?mint:Colour(0xffefb764));g.fillEllipse(42,151,9,9);
        text(status.name,white,18,64,144,420);text(status.detail,soft,14,64,168,420);
        text("AUTOMATION",soft,14,26,228,138);
        for(int i=0;i<8;i++){
            int n=page*8+i,x=22+i*90;
            text(status.labels[n],white,13,x,349,86,true);
            text(String(n+1).paddedLeft('0',2)+(controls[i].isEnabled()?"   "+String(roundToInt(host.value(n)*100))+"%":""),soft,13,x,372,86,true);
        }
        g.setColour(card);g.fillRect(26,405,714,3);
        g.setColour(mint);g.fillRect(26,405,roundToInt(level*714),3);
    }
};
AudioProcessorEditor* Bridge::createEditor(){return new Panel(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Bridge();}
