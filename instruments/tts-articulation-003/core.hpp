#pragma once
#include "../tts-articulation/common/speech.hpp"
#include <array>
#include <algorithm>
#include <cstdint>
#include <cmath>
namespace tts3 {
using namespace ttsart;
enum class State : uint8_t { Stopped, Playing, Paused, Completed, Looping, Cancelled };
struct Rng { uint32_t v=1; unsigned pick(unsigned n){v^=v<<13;v^=v>>17;v^=v<<5;return v%n;} };
struct Motif { std::array<Phone,4> p{}; };
struct Agent {
    std::array<Phone,4> inventory{};
    Motif motif{};
    uint8_t x=0,y=0,pitch=0,persistence=0;
    unsigned utterances=0,imitations=0;
};
struct Ecology {
    std::array<Agent,8> agents{};
    std::array<uint8_t,32> walls{};
    unsigned pressure=70,selected=0,turn=7,step=0,remaining=0;
    unsigned rejected=0,mutated=0,heard=0,events=0;
    unsigned lastSource=8;
    Motif spoken{};
    Rng rng{};
    State state=State::Stopped;
    bool autonomous=true;
    FormantVoice voice{};
    Ecology(){reset(1);}
    void reset(uint32_t seed){
        rng.v=seed?seed:1;walls.fill(0);pressure=70;selected=0;turn=7;step=remaining=0;
        rejected=mutated=heard=events=0;lastSource=8;spoken={};state=State::Stopped;autonomous=true;voice.reset();
        constexpr Phone inv[8][4]={
            {Phone::MM,Phone::AA,Phone::LL,Phone::EE},{Phone::KK,Phone::OO,Phone::LL,Phone::EE},
            {Phone::SS,Phone::OO,Phone::NN,Phone::AW},{Phone::CH,Phone::UH,Phone::WW,Phone::EY},
            {Phone::BB,Phone::ER,Phone::WW,Phone::AA},{Phone::FF,Phone::EE,Phone::YY,Phone::AA},
            {Phone::TT,Phone::AE,Phone::LL,Phone::OY},{Phone::HH,Phone::OO,Phone::LL,Phone::AY}};
        for(unsigned i=0;i<8;++i){auto& a=agents[i];a={};a.x=uint8_t(i);a.y=uint8_t(i%3);
            a.pitch=uint8_t(85+i*21);a.persistence=uint8_t(20+i*9);
            for(unsigned j=0;j<4;++j)a.inventory[j]=a.motif.p[j]=inv[i][j];}
    }
    bool linked(unsigned a,unsigned b) const {
        const auto& x=agents[a];const auto& y=agents[b];
        if(a==b||std::abs(int(x.y)-int(y.y))>1||std::abs(int(x.x)-int(y.x))>2)return false;
        // Manhattan path through habitat cells; a blocked cell refuses contact.
        for(unsigned k=std::min(x.x,y.x);k<=std::max(x.x,y.x);++k)if(walls[x.y*8+k])return false;
        for(unsigned k=std::min(x.y,y.y);k<=std::max(x.y,y.y);++k)if(walls[k*8+y.x])return false;
        return true;
    }
    void begin(unsigned who){
        const unsigned previous=turn;turn=who%8;auto& a=agents[turn];lastSource=8;
        if(events){
            if(linked(previous,turn)&&rng.pick(100)<pressure){
                // Imitation is symbolic. Foreign phones outside the local inventory
                // are refused, so a proposed convention can fail to propagate.
                const unsigned slot=rng.pick(4);const auto p=spoken.p[slot];
                bool known=false;for(auto v:a.inventory)known|=v==p;
                if(known){a.motif.p[slot]=p;++a.imitations;++heard;lastSource=previous;}
                else ++rejected;
            }else ++rejected;
        }
        if(rng.pick(100)>=a.persistence){const unsigned slot=rng.pick(4);const unsigned choice=rng.pick(4);
            if(a.motif.p[slot]!=a.inventory[choice])++mutated;
            a.motif.p[slot]=a.inventory[choice];}
        spoken=a.motif;++a.utterances;++events;step=0;remaining=2400;
    }
    void play(bool automatic){autonomous=automatic;voice.reset();remaining=0;state=State::Playing;begin(automatic?(turn+1)%8:selected);}
    void inject(unsigned slot){
        auto& a=agents[selected];slot%=4;
        for(unsigned i=0;i<4;++i)if(a.motif.p[slot]==a.inventory[i]){a.motif.p[slot]=a.inventory[(i+1)%4];return;}
        a.motif.p[slot]=a.inventory[0];
    }
    void cancel(){state=State::Cancelled;remaining=0;step=0;voice.reset();}
    void render(int16_t* out,size_t n){
        while(n){
            if(state!=State::Playing&&state!=State::Looping){std::fill(out,out+n,int16_t(0));return;}
            if(!remaining){if(++step==4){if(!autonomous){state=State::Completed;voice.reset();continue;}begin((turn+1)%8);}else remaining=2400;}
            VoiceControl c{};c.panic=false;c.gate=remaining>240;c.phone=spoken.p[step];
            c.pitch_hz=float(agents[turn].pitch)+(step%2?16.f:0.f);c.effort=.7f;c.breath=.08f;
            const auto q=std::min<size_t>({n,remaining,32});voice.render(c,out,q);out+=q;n-=q;remaining-=unsigned(q);
        }
    }
};

struct Cell {
    std::array<uint16_t,3> hz{{500,1400,2600}};
    std::array<uint8_t,3> gain{{180,110,70}};
    uint16_t ms=120,pitch=135;
    uint8_t voiced=255,noise=12;
};
struct Scene { std::array<Cell,48> cells{}; unsigned count=0; };
inline Cell from_phone(Token t){
    const auto& p=phone_def(t.phone);Cell c;
    c.hz={{uint16_t(p.f1),uint16_t(p.f2),uint16_t(p.f3)}};
    c.ms=std::clamp<uint16_t>(t.ms,20,600);
    c.pitch=uint16_t(std::clamp(135+int(t.pitch)*5,65,400));
    c.voiced=uint8_t(p.voiced*255);c.noise=uint8_t(p.noise*255);
    if(t.phone==Phone::SIL)c.gain={{0,0,0}};
    return c;
}
struct Spectral {
    Scene requested{},applied{},undo{},recorded{};
    unsigned pos=0,offset=0,band=0;
    uint32_t revision=0,appliedRevision=0;
    bool loop=false,hasUndo=false,hasRecording=false,freeMode=false;
    State state=State::Stopped;
    ParseOutcome outcome=ParseOutcome::Empty;
    Resonator resonators[3]{};
    uint32_t phase=0;
    Rng rng{0x734ad129u};
    float env=0,hpIn=0,hpOut=0,outputMean=0;
    // The voice owns its coefficient clock; arbitrary caller fragments do not
    // alter articulation. These smoothed frequencies also drive live markers.
    unsigned quantumRemaining=0;
    uint32_t quantumDelta=0;
    std::array<float,3> soundingHz{},soundingGain{};
    float soundingPitch=0,quantumVoiced=0,quantumNoise=0;
    bool soundingReady=false;
    void reset_voice(){for(auto& r:resonators)r.reset();phase=0;rng.v=0x734ad129u;env=hpIn=hpOut=outputMean=0;
        quantumRemaining=0;quantumDelta=0;soundingReady=false;soundingHz={};soundingGain={};
        soundingPitch=quantumVoiced=quantumNoise=0;}
    void save(){undo=requested;hasUndo=true;}
    void changed(){++revision;}
    void cancel(){state=State::Cancelled;pos=offset=0;reset_voice();}
    bool import(const char* text,bool phonetic){
        const auto p=phonetic?parse_phonetic_detailed(text):parse_text_detailed(text);
        outcome=p.outcome;cancel();
        if(!p.phrase.count){save();requested={};changed();return false;}
        save();requested={};requested.count=p.phrase.count;
        for(unsigned i=0;i<requested.count;++i)requested.cells[i]=from_phone(p.phrase.token[i]);
        freeMode=false;changed();return true;
    }
    void free_scene(){
        save();cancel();requested={};requested.count=32;freeMode=true;
        for(unsigned i=0;i<32;++i){auto& c=requested.cells[i];c.ms=90;c.pitch=uint16_t(100+3*i);c.hz[0]=uint16_t(250+20*i);c.hz[1]=uint16_t(2400-30*i);c.noise=55;}
        changed();
    }
    void restore(){if(hasUndo){std::swap(requested,undo);changed();}}
    void record(){recorded=requested;hasRecording=true;}
    void recall(){if(hasRecording){save();requested=recorded;changed();}}
    void start(unsigned at=0){
        reset_voice();pos=std::min(at,requested.count?requested.count-1:0u);offset=0;
        state=requested.count?(loop?State::Looping:State::Playing):State::Completed;
    }
    void pause(){if(state==State::Playing||state==State::Looping)state=State::Paused;}
    void resume(){if(state==State::Paused)state=loop?State::Looping:State::Playing;}
    void paint(unsigned col,unsigned hz,bool erase){
        if(col>=requested.count||col>=requested.cells.size()||band>=3)return;
        auto& c=requested.cells[col];
        c.hz[band]=uint16_t(std::clamp(hz,100u,5500u));
        c.gain[band]=erase?0:uint8_t(220);changed();
    }
    void pitch(unsigned col,unsigned hz){if(col<requested.count){requested.cells[col].pitch=uint16_t(std::clamp(hz,65u,400u));changed();}}
    void duration(unsigned col,unsigned ms){if(col<requested.count){requested.cells[col].ms=uint16_t(std::clamp(ms,20u,600u));changed();}}
    void voicing(unsigned col,unsigned value){if(col<requested.count){auto& c=requested.cells[col];c.voiced=uint8_t(std::min(value,255u));c.noise=uint8_t(255-c.voiced);changed();}}
    void render(int16_t* out,size_t n){
        if(!out||!n)return;
        // Same serialized owner. Publication is once per producer block, not
        // a pointer into a concurrently mutable scene. Applied revision is
        // digital synthesis state, not hardware playback acknowledgement.
        applied=requested;appliedRevision=revision;
        while(n){
            if((state!=State::Playing&&state!=State::Looping)||!applied.count){std::fill(out,out+n,int16_t(0));return;}
            if(pos>=applied.count){state=State::Completed;reset_voice();continue;}
            const Cell& c=applied.cells[pos];
            const unsigned total=unsigned(c.ms)*24;
            if(offset>=total){
                offset=0;quantumRemaining=0;if(++pos==applied.count){if(loop)pos=0;else{state=State::Completed;reset_voice();}}
                continue;
            }
            if(!quantumRemaining){
                const auto& next=applied.cells[pos+1<applied.count?pos+1:pos];
                const float a=float(offset)/float(total);
                auto mix=[a](float x,float y){return x+(y-x)*a;};
                auto glide=[this](float old,float target){return soundingReady?old+(target-old)*.25f:target;};
                for(unsigned i=0;i<3;++i){
                    soundingHz[i]=glide(soundingHz[i],mix(c.hz[i],next.hz[i]));
                    soundingGain[i]=glide(soundingGain[i],mix(c.gain[i],next.gain[i])/255.f);
                    resonators[i].configure(soundingHz[i],150.f+35.f*i,soundingGain[i]);
                }
                soundingPitch=glide(soundingPitch,mix(c.pitch,next.pitch));
                quantumVoiced=glide(quantumVoiced,mix(c.voiced,next.voiced)/255.f);
                quantumNoise=glide(quantumNoise,mix(c.noise,next.noise)/255.f);
                quantumDelta=uint32_t(soundingPitch*(4294967296.0/double(kRate)));
                quantumRemaining=std::min(32u,total-offset);soundingReady=true;
            }
            const auto q=std::min<size_t>({n,size_t(total-offset),size_t(quantumRemaining)});
            for(size_t i=0;i<q;++i){
                phase+=quantumDelta;const float saw=1.f-2.f*float(phase>>16)/65535.f;
                const float white=float(rng.pick(65536))/32767.5f-1.f;
                env=std::min(1.f,env+1.f/120.f);
                const float x=(saw*quantumVoiced+white*quantumNoise*.6f)*env;
                float y=0;for(auto& r:resonators)y+=r.tick(x);
                const float hp=y-hpIn+.992f*hpOut;hpIn=y;hpOut=hp;
                // Asymmetric limiting can reintroduce DC after the input HP.
                // Keep bounded grit, then remove its mean. The convex mean
                // stays within +/-12000; half gain reserves the subtraction
                // excursion without another normal limiting stage.
                const float limited=std::clamp(hp*7500.f,-12000.f,12000.f);
                outputMean+=(limited-outputMean)*.005f;
                out[i]=int16_t(std::clamp((limited-outputMean)*.5f,-12000.f,12000.f));
            }
            out+=q;n-=q;offset+=unsigned(q);quantumRemaining-=unsigned(q);
        }
    }
};

// Fixed-capacity gesture timeline: event times are producer blocks, not
// milliseconds or an estimate of audible presentation.
struct Gesture {
    uint32_t block=0;uint8_t col=0,kind=0,band=0;uint16_t value=0;
};
struct Panel {
    Ecology eco{};Spectral spec{};
    bool spectral=false,held=false,blocked=false,erase=false;
    uint32_t epoch=0,blockClock=0,gestureStart=0;
    unsigned blockOffset=0;
    std::array<Gesture,96> gesture{};
    Scene gestureBase{};
    unsigned gestureCount=0,gestureCursor=0;
    bool recording=false,replaying=false,gestureFull=false;
    void stop_gestures(){recording=replaying=false;gestureCursor=0;}
    void begin_record(){
        stop_gestures();gestureCount=0;gestureFull=false;
        gestureBase=spec.requested;gestureStart=blockClock;blockOffset=0;recording=true;
    }
    void toggle_record(){if(recording)recording=false;else begin_record();}
    void begin_replay(){
        if(!gestureCount||!gestureBase.count)return;
        stop_gestures();spec.save();spec.requested=gestureBase;spec.changed();
        spec.start();++epoch;gestureStart=blockClock;blockOffset=0;replaying=true;
    }
    void apply(Gesture g,bool capture){
        if(g.col>=spec.requested.count||g.col>=spec.requested.cells.size()||g.kind>4||g.band>=3)return;
        if(g.kind==0||g.kind==1){unsigned old=spec.band;spec.band=g.band;spec.paint(g.col,g.value,g.kind==1);spec.band=old;}
        else if(g.kind==2)spec.pitch(g.col,g.value);
        else if(g.kind==3)spec.voicing(g.col,g.value);
        else if(g.kind==4)spec.duration(g.col,g.value);
        if(capture&&recording){
            if(gestureCount==gesture.size()){gestureFull=true;recording=false;}
            else{g.block=blockClock-gestureStart;gesture[gestureCount++]=g;}
        }
    }
    Panel(){spec.import("The word becomes music.",false);}
    void cancel(){eco.cancel();spec.cancel();stop_gestures();held=false;blocked=true;++epoch;}
    void toggle(){cancel();spectral=!spectral;}
    void release(){held=false;blocked=false;}
    void touch(bool down,int x,int y){
        if(!down){release();return;}
        if(x<0||x>=320||y<0||y>=240){cancel();return;}
        // Safety control stays reachable during an existing edit gesture.
        if(y<24&&x>=240){if(!blocked)cancel();return;}
        if(blocked)return;
        bool first=!held;held=true;
        if(y<24){
            if(!first)return;
            if(x<80){toggle();return;}
            if(spectral){if(x<160){spec.start();++epoch;}
                else if(x<200){if(spec.state==State::Paused)spec.resume();else{spec.pause();++epoch;}}
                else{spec.loop=!spec.loop;if(spec.state==State::Playing||spec.state==State::Looping)spec.state=spec.loop?State::Looping:State::Playing;}}
            else{eco.play(x<160);++epoch;}
            return;
        }
        if(!spectral){
            if(y<144){const unsigned col=unsigned(x)/40,row=unsigned(y-24)/30;const unsigned idx=row*8+col;
                if(first&&row==eco.agents[col].y)eco.selected=col;
                else eco.walls[idx]=erase?0:1;}
            else if(y<174)eco.pressure=unsigned(x)*100/319;
            else if(y<204&&first)eco.inject(unsigned(x)/80);
            else if(y>=204&&first)erase=x>=160;
        }else{
            if(y>=204){
                if(!first)return;
                const unsigned key=unsigned(x)/40;
                if(key<3)spec.band=key;
                else if(key==3)erase=!erase;
                else if(key==4){stop_gestures();spec.restore();}
                else if(key==5)toggle_record();
                else if(key==6)begin_replay();
                else{stop_gestures();if(spec.freeMode)spec.import("The word becomes music.",false);else spec.free_scene();++epoch;}
                return;
            }
            if(!spec.requested.count)return;
            const unsigned col=std::min(spec.requested.count-1,unsigned(x)*spec.requested.count/320);
            if(y>=184){if(first){spec.start(col);++epoch;}return;}
            if(replaying)return;
            if(first)spec.save();
            Gesture g{};g.col=uint8_t(col);g.band=uint8_t(spec.band);
            if(y<144){g.kind=erase?1:0;g.value=uint16_t(100+(143u-unsigned(y))*5400/119);}
            else if(y<158){g.kind=2;g.value=uint16_t(65+(157u-unsigned(y))*335/13);}
            else if(y<171){g.kind=3;g.value=uint16_t((170u-unsigned(y))*255/12);}
            else{g.kind=4;g.value=uint16_t(20+(183u-unsigned(y))*580/12);}
            apply(g,true);
        }
    }
    void render(int16_t* out,size_t n){
        if(!out||!n)return;
        while(n){
            if(spectral&&replaying&&blockOffset==0){
                while(gestureCursor<gestureCount&&gesture[gestureCursor].block<=blockClock-gestureStart)
                    apply(gesture[gestureCursor++],false);
                if(gestureCursor==gestureCount)replaying=false;
            }
            const size_t q=std::min(n,size_t(kBlock-blockOffset));
            if(spectral)spec.render(out,q);else eco.render(out,q);
            out+=q;n-=q;blockOffset+=unsigned(q);
            if(blockOffset==kBlock){blockOffset=0;++blockClock;}
        }
    }
};

struct View {
    bool spectral=false,erase=false;unsigned selected=0,turn=0,step=0,pressure=0,events=0,rejected=0,band=0,pos=0;
    bool pending=false,recording=false,replaying=false,gestureFull=false,loop=false;State state=State::Stopped;Scene requested{},applied{};
    std::array<uint8_t,32> walls{};
    std::array<Agent,8> agents{};Motif spoken{};
    std::array<float,3> soundingHz{};
};
inline View snapshot(const Panel& p){
    View v;v.spectral=p.spectral;v.erase=p.erase;v.selected=p.eco.selected;v.turn=p.eco.turn;v.step=p.eco.step;
    v.pressure=p.eco.pressure;v.events=p.eco.events;v.rejected=p.eco.rejected;v.walls=p.eco.walls;v.agents=p.eco.agents;v.spoken=p.eco.spoken;
    v.band=p.spec.band;v.pos=p.spec.pos;v.pending=p.spec.appliedRevision!=p.spec.revision;v.soundingHz=p.spec.soundingHz;
    v.recording=p.recording;v.replaying=p.replaying;v.gestureFull=p.gestureFull;v.loop=p.spec.loop;v.requested=p.spec.requested;v.applied=p.spec.applied;v.state=p.spectral?p.spec.state:p.eco.state;return v;
}
// Minimal strip-only font. No framebuffer or per-row allocation on board.
inline unsigned glyph(char c,unsigned y){
    static constexpr uint8_t g[37][5]={
        {2,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},{7,4,6,4,7},{7,4,6,4,4},{3,4,5,5,3},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,2},{5,5,6,5,5},{4,4,4,4,7},{5,7,7,5,5},{5,7,7,7,5},{2,5,5,5,2},{6,5,6,4,4},{2,5,5,7,3},{6,5,6,5,5},{3,4,2,1,6},{7,2,2,2,2},{5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},{5,5,2,2,2},{7,1,2,4,7},
        {7,5,5,5,7},{2,6,2,2,7},{6,1,7,4,7},{6,1,3,1,6},{5,5,7,1,1},{7,4,6,1,6},{3,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,6},{0,0,0,0,0}};
    const unsigned i=c>='A'&&c<='Z'?unsigned(c-'A'):c>='0'&&c<='9'?26u+unsigned(c-'0'):36u;return g[i][y];
}
inline void textrow(unsigned y,uint16_t* line,int x,int top,const char* s,uint16_t col=0xffff){
    if(int(y)<top||int(y)>=top+10)return;
    for(;*s;++s,x+=8){const unsigned bits=glyph(*s,unsigned(int(y)-top)/2);
        for(int i=0;i<6;++i)if(x+i>=0&&x+i<320&&(bits&(4u>>(i/2))))line[x+i]=col;}
}
inline void row(const View& v,unsigned y,uint16_t* line){
    if(y>=240)return;
    for(unsigned x=0;x<320;++x){
        uint16_t c=0x1082;
        if(y<24)c=x>=240?0x7800:(x/80)%2?0x2947:0x18c5;
        else if(!v.spectral){
            if(y<144){unsigned col=x/40,r=(y-24)/30;c=v.walls[r*8+col]?0x630c:0x0925;
                if(x%40==0||(y-24)%30==0)c=0x3186;
                if(r==v.agents[col].y&&x%40>5&&x%40<34&&(y-24)%30>4&&(y-24)%30<25)
                    c=col==v.turn&&v.state==State::Playing?0xffe0:col==v.selected?0x07ff:phone_def(v.agents[col].motif.p[0]).colour;
            }else if(y<174)c=x*100/320<v.pressure?0x45a8:0x18c5;
            else if(y<204)c=phone_def(v.agents[v.selected].motif.p[x/80]).colour;
            else c=(x>=160)==v.erase?0x39c7:0x18c5;
        }else{
            if(y<144&&v.requested.count){
                unsigned col=x*v.requested.count/320;const auto& cell=v.requested.cells[col];
                c=((y-24)%20==0)?0x3186:0x0863;
                constexpr uint16_t colors[3]={0x07ff,0xff80,0xf81f};
                for(unsigned k=0;k<3;++k){
                    int yy=143-int((std::clamp<unsigned>(cell.hz[k],100,5500)-100)*119/5400);
                    if(cell.gain[k]&&std::abs(int(y)-yy)<=2)c=colors[k];
                    if(v.pending&&col<v.applied.count&&v.applied.cells[col].gain[k]){
                        int ay=143-int((std::clamp<unsigned>(v.applied.cells[col].hz[k],100,5500)-100)*119/5400);
                        if(std::abs(int(y)-ay)<=1)c=0x7bef;}
                }
                if(col==v.pos&&(v.state==State::Playing||v.state==State::Looping)&&x%6==0)c=0xffff;
                if(col==v.pos&&(v.state==State::Playing||v.state==State::Looping)){
                    for(unsigned k=0;k<3;++k){
                        const int liveY=143-int((std::clamp(v.soundingHz[k],100.f,5500.f)-100.f)*119.f/5400.f);
                        if(std::abs(int(y)-liveY)<=3)c=colors[k];
                    }
                }
            }else if(y<184&&v.requested.count){
                const auto& a=v.requested.cells[x*v.requested.count/320];
                unsigned value=y<158?(a.pitch-65)*255/335:y<171?a.voiced:(a.ms-20)*255/580;
                c=value>unsigned((y%13)*19)?0x4d2b:0x18c5;
            }else if(y<204)c=0x2947;
            else c=x/40==v.band?0x447f:0x18c5;
        }
        line[x]=c;
    }
    textrow(y,line,3,7,v.spectral?"SPECTRAL":"XENOLALIA");
    textrow(y,line,83,7,v.spectral?"PLAY":"AUTO");
    textrow(y,line,163,7,v.spectral?"PAUS":"SOLO");
    if(v.spectral)textrow(y,line,202,7,"LOOP",v.loop?0x07ff:0xffff);
    textrow(y,line,243,7,"PANIC");
    if(!v.spectral){
        for(unsigned i=0;i<8;++i){char n[2]={char('1'+i),0};textrow(y,line,int(i*40+14),30+30*v.agents[i].y,n,0);}
        textrow(y,line,4,151,"PRESSURE");
        for(unsigned i=0;i<4;++i)textrow(y,line,int(80*i+8),181,phone_def(v.agents[v.selected].motif.p[i]).name,0);
        textrow(y,line,4,208,"WALL");textrow(y,line,164,208,"ERASE");
        for(unsigned i=0;i<4;++i)textrow(y,line,4+int(i*28),224,phone_def(v.spoken.p[i]).name,i==v.step&&v.state==State::Playing?0xffe0:0x9cf3);
        char stats[24]{};const unsigned ev=v.events%10000,rj=v.rejected%10000;
        stats[0]='E';stats[1]=char('0'+ev/1000);stats[2]=char('0'+ev/100%10);stats[3]=char('0'+ev/10%10);stats[4]=char('0'+ev%10);
        stats[6]='R';stats[5]=' ';stats[7]=char('0'+rj/1000);stats[8]=char('0'+rj/100%10);stats[9]=char('0'+rj/10%10);stats[10]=char('0'+rj%10);
        textrow(y,line,224,224,stats);
    }else{
        textrow(y,line,3,146,"PITCH");textrow(y,line,3,158,"VOICE");textrow(y,line,3,171,"TIME");
        textrow(y,line,3,188,v.pending?"PENDING":"PLANNED");textrow(y,line,130,188,"SCRUB");
        const char* labels[8]={"F1","F2","F3","ERAS","UNDO",v.gestureFull?"FULL":v.recording?"STOP":"REC",v.replaying?"RUN":"RPLY","MODE"};
        for(unsigned i=0;i<8;++i)textrow(y,line,int(40*i+2),216,labels[i]);
    }
}
} // namespace tts3
