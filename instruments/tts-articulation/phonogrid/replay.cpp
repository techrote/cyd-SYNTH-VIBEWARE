#include "core.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>

using namespace phonogrid;
using namespace ttsart;

static void write_wav(const char* path,const std::vector<std::int16_t>& pcm){
    std::ofstream f(path,std::ios::binary);std::array<std::uint8_t,44> h{};
    write_wav_header(h.data(),std::uint32_t(pcm.size()));f.write(reinterpret_cast<char*>(h.data()),h.size());
    f.write(reinterpret_cast<const char*>(pcm.data()),std::streamsize(pcm.size()*sizeof(std::int16_t)));
}
static void write_ppm(const char* path,const Control& c,const Grid& g,unsigned head,std::uint32_t snap){
    std::ofstream f(path,std::ios::binary);f<<"P6\n320 240\n255\n";
    std::array<std::uint16_t,kWidth> line{};
    for(unsigned y=0;y<kHeight;++y){row(c,g,head,snap,y,line.data());for(auto v:line){
        const unsigned char rgb[3]{(unsigned char)(((v>>11)&31)*255/31),(unsigned char)(((v>>5)&63)*255/63),(unsigned char)((v&31)*255/31)};
        f.write(reinterpret_cast<const char*>(rgb),3);
    }}
}
static bool all_zero(const std::vector<std::int16_t>& v){return std::all_of(v.begin(),v.end(),[](auto x){return x==0;});}
static void require(bool ok,const char* what){if(!ok){std::cerr<<"PHONOGRID FAIL: "<<what<<"\n";std::exit(2);}}

int main(){
    Surface s;s.c.panic=false;s.c.play=true;
    auto phrase=parse_text("painted phonetic rhythm");
    import_phrase(s.grid,phrase);
    for(int i=0;i<16;++i){
        s.touch(true,i*20+10,(i%8)*20+8);s.touch(false,0,0);
        s.touch(true,i*20+10,160+((i*11)%45));s.touch(false,0,0);
    }
    s.mutate();auto g=s.grid;

    Engine e;std::vector<std::int16_t> pcm(kRate*4);
    auto t0=std::chrono::steady_clock::now();
    for(std::size_t p=0;p<pcm.size();p+=kBlock)e.render(s.c,g,pcm.data()+p,std::min<std::size_t>(kBlock,pcm.size()-p));
    auto t1=std::chrono::steady_clock::now();
    require(!all_zero(pcm),"grid rendered silence");
    for(auto v:pcm)require(std::abs(int(v))<=12000,"output exceeded bounded peak");

    Surface m1,m2;for(unsigned i=0;i<12;++i){m1.mutate();m2.mutate();}
    for(unsigned i=0;i<kSteps;++i){
        require(m1.grid.step[i].phone==m2.grid.step[i].phone,"mutation phone determinism");
        require(m1.grid.step[i].pitch==m2.grid.step[i].pitch,"mutation pitch determinism");
        require(m1.grid.step[i].duration==m2.grid.step[i].duration,"mutation duration determinism");
        require(m1.grid.step[i].transition==m2.grid.step[i].transition,"mutation transition determinism");
    }

    Engine a,b;std::vector<std::int16_t> pa(kRate),pb(kRate);
    for(std::size_t p=0;p<pa.size();p+=128)a.render(s.c,g,pa.data()+p,std::min<std::size_t>(128,pa.size()-p));
    const unsigned parts[]{19,53,7,211,97,32};unsigned pi=0;
    for(std::size_t p=0;p<pb.size();){auto n=std::min<std::size_t>(parts[pi++%6],pb.size()-p);b.render(s.c,g,pb.data()+p,n);p+=n;}
    require(pa==pb,"partition parity");

    Control panic=s.c;panic.panic=true;panic.play=false;std::vector<std::int16_t> muted(333,77);
    e.render(panic,g,muted.data(),muted.size());require(all_zero(muted),"panic not immediately silent");

    const auto empty=parse_text_detailed("",true);
    require(empty.outcome==ParseOutcome::Empty&&empty.phrase.count==0,"empty text must remain silent");
    const auto unsupported=parse_text_detailed("@@@",true);
    require(unsupported.outcome==ParseOutcome::UnsupportedCharacters&&unsupported.phrase.count==0,"unsupported text outcome");
    const std::array<unsigned char,3> foreign_text{{0xc3u,0xa9u,0u}};
    const auto foreign=parse_text_detailed(reinterpret_cast<const char*>(foreign_text.data()),true);
    require(foreign.outcome==ParseOutcome::UnsupportedLanguage&&foreign.phrase.count==0,"unsupported language outcome");
    const auto bad_phonetic=parse_phonetic_detailed("AA NOPE",false);
    require(bad_phonetic.outcome==ParseOutcome::InvalidPhonetic&&bad_phonetic.phrase.count==0,"invalid phonetic input outcome");
    const auto partial=parse_text_detailed("speech @ grid",true);
    require(partial.outcome==ParseOutcome::AcceptedPartial&&partial.phrase.count>0,"accepted partial text outcome");

    const auto long_phrase=parse_phonetic_detailed(
        "AA EE OO MM FF SS KK RR AA EE OO MM FF SS KK RR AA EE OO MM",false);
    require(long_phrase.outcome==ParseOutcome::Valid&&long_phrase.phrase.count==20,"long phonetic phrase parse");
    Grid paged=factory_grid();const auto imported=import_phrase(paged,long_phrase);
    require(imported.accepted==20&&imported.pages==2&&paged.used_steps==20&&paged.page_count==2,"phrase pages retain beyond sixteen tokens");

    const auto overflow=parse_phonetic_detailed(
        "AA EE OO MM FF SS KK RR AA EE OO MM FF SS KK RR "
        "AA EE OO MM FF SS KK RR AA EE OO MM FF SS KK RR "
        "AA EE OO MM FF SS KK RR AA EE OO MM FF SS KK RR "
        "AA EE",false);
    require(overflow.outcome==ParseOutcome::Truncated&&overflow.phrase.count==48,"bounded phrase capacity feedback");

    Grid one=factory_grid();one.used_steps=1;one.page_count=1;one.step[0]=Step{Phone::AA,0,0,220,0};
    Control onec{};onec.panic=false;onec.play=true;onec.loop=false;onec.base_pitch_hz=145;
    Engine once;std::vector<std::int16_t> first(9000),silence(64,7),again(512);
    once.render(onec,one,first.data(),first.size());
    require(once.playback_state()==PlaybackState::Completed,"one-shot reaches completed");
    onec.play=false;once.render(onec,one,silence.data(),silence.size());
    require(all_zero(silence)&&once.playback_state()==PlaybackState::Completed,"completed one-shot pause is silent");
    onec.play=true;once.render(onec,one,again.data(),again.size());
    require(!all_zero(again)&&once.playback_state()!=PlaybackState::Completed,"new play request restarts completed one-shot");

    Engine explicit_restart;onec.play=true;onec.restart_revision=0;
    explicit_restart.render(onec,one,first.data(),first.size());
    require(explicit_restart.playback_state()==PlaybackState::Completed,"explicit restart setup completed");
    ++onec.restart_revision;
    std::fill(again.begin(),again.end(),std::int16_t(0));
    explicit_restart.render(onec,one,again.data(),again.size());
    require(!all_zero(again),"explicit restart revision restarts without stop cycle");

    Grid articulation=factory_grid();articulation.used_steps=2;articulation.page_count=1;
    articulation.step[0]=Step{Phone::AA,0,180,220,255};
    articulation.step[1]=Step{Phone::SS,0,180,180,255};
    Control ac{};ac.panic=false;ac.play=true;ac.loop=false;ac.restart_revision=1;
    Engine dirty,fresh;std::array<std::int16_t,17> lead{};dirty.render(ac,articulation,lead.data(),lead.size());
    Control inhibited=ac;inhibited.panic=true;std::array<std::int16_t,37> killed{};dirty.render(inhibited,articulation,killed.data(),killed.size());
    require(std::all_of(killed.begin(),killed.end(),[](auto v){return v==0;}),"panic clears articulation quantum output");
    ac.restart_revision=2;std::array<std::int16_t,256> post{},reference{};
    dirty.render(ac,articulation,post.data(),post.size());fresh.render(ac,articulation,reference.data(),reference.size());
    require(post==reference,"panic restart must not restore stale articulation state");

    write_wav("phonogrid.wav",pcm);write_ppm("phonogrid.ppm",s.c,g,e.playhead(),e.snapshot());
    const auto us=std::chrono::duration_cast<std::chrono::microseconds>(t1-t0).count();
    std::cout<<"PHONOGRID PASS samples="<<pcm.size()<<" render_us="<<us
             <<" x_realtime="<<(double(pcm.size())/double(kRate))/(double(us)/1e6)<<"\n";
    return 0;
}
