#include "vocalis/core.hpp"
#include "phonogrid/core.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>

static void require(bool ok,const char* what){
    if(!ok){std::cerr<<"RESOURCE FAIL: "<<what<<"\n";std::exit(2);}
}

template<class Engine,class Control,class State>
static std::int64_t bench_audio(Engine& e,const Control& c,const State& state,std::size_t samples){
    std::array<std::int16_t,ttsart::kBlock> pcm{};
    auto start=std::chrono::steady_clock::now();
    for(std::size_t done=0;done<samples;done+=ttsart::kBlock){
        const auto n=std::min<std::size_t>(ttsart::kBlock,samples-done);
        e.render(c,state,pcm.data(),n);
    }
    return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
}

int main(){
    constexpr std::size_t samples=ttsart::kRate*5u;
    const auto phrase=ttsart::parse_text_detailed("The machine has found its voice.",true);
    require(phrase.phrase.count>0,"speech phrase");

    vocalis::Engine ve;
    vocalis::Control vc{};
    vc.panic=false;vc.autoplay=true;vc.gate=true;
    const auto vus=bench_audio(ve,vc,phrase.phrase,samples);

    phonogrid::Engine pe;
    phonogrid::Control pc{};
    pc.panic=false;pc.play=true;pc.loop=true;
    auto grid=phonogrid::factory_grid();
    phonogrid::import_phrase(grid,phrase);
    const auto pus=bench_audio(pe,pc,grid,samples);

    require(vus>0&&pus>0,"positive timing");
    std::array<std::uint16_t,ttsart::kWidth> line{};
    std::uint32_t hash=2166136261u;
    auto r0=std::chrono::steady_clock::now();
    constexpr unsigned frames=100;
    for(unsigned frame=0;frame<frames;++frame){
        for(unsigned y=0;y<ttsart::kHeight;++y){
            vocalis::row(vc,ve.snapshot(),y,line.data());
            for(auto pixel:line)hash=(hash^pixel)*16777619u;
        }
    }
    const auto render_us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-r0).count();
    require(hash!=0&&render_us>0,"RGB565 workload");

    vocalis::Control panic=vc;panic.panic=true;
    std::array<std::int16_t,ttsart::kBlock> silent{};
    std::fill(silent.begin(),silent.end(),std::int16_t(123));
    ve.render(panic,phrase.phrase,silent.data(),silent.size());
    require(std::all_of(silent.begin(),silent.end(),[](auto v){return v==0;}),"panic block");

    const double seconds=double(samples)/double(ttsart::kRate);
    const double vx=seconds/(double(vus)/1e6);
    const double px=seconds/(double(pus)/1e6);
    const double block_ms=1000.0*double(ttsart::kBlock)/double(ttsart::kRate);

    std::cout
        <<"TTS RESOURCE PASS\n"
        <<"sample_rate_hz="<<ttsart::kRate<<" block_samples="<<ttsart::kBlock
        <<" block_duration_ms="<<block_ms<<"\n"
        <<"sizeof_phrase="<<sizeof(ttsart::Phrase)
        <<" sizeof_vocalis_engine="<<sizeof(vocalis::Engine)
        <<" sizeof_vocalis_surface="<<sizeof(vocalis::Surface)
        <<" sizeof_phonogrid_engine="<<sizeof(phonogrid::Engine)
        <<" sizeof_phonogrid_surface="<<sizeof(phonogrid::Surface)
        <<" sizeof_phonogrid_grid="<<sizeof(phonogrid::Grid)<<"\n"
        <<"vocalis_samples="<<samples<<" vocalis_render_us="<<vus<<" vocalis_x_realtime="<<vx<<"\n"
        <<"phonogrid_samples="<<samples<<" phonogrid_render_us="<<pus<<" phonogrid_x_realtime="<<px<<"\n"
        <<"rgb565_frames="<<frames<<" rgb565_rows="<<(frames*ttsart::kHeight)
        <<" rgb565_pixels="<<(std::uint64_t(frames)*ttsart::kWidth*ttsart::kHeight)
        <<" rgb565_render_us="<<render_us<<" rgb565_hash="<<hash<<"\n"
        <<"control_granularity_note=128-sample producer block; not physical input or output latency\n"
        <<"timing_note=host process timing only; not ESP32/CYD performance\n";
    return 0;
}
