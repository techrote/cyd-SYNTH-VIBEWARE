// Integration-only co-residency test. No scheduler/peripheral binding or timing claim.
#include "panel.hpp"
#include "reaction_view.hpp"
#include "reaction_sound.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>
namespace sf = cluster::spatial;
using Surface = morph::performance::cyd::Surface;
constexpr unsigned duration_ms = 8000, ticks = duration_ms * 4, samples = duration_ms * 24;
static void require(bool ok, const char* why) {
    if (!ok) { std::fprintf(stderr, "FAIL %s\n", why); std::exit(1); }
}
struct ReactionRun {
    sf::ReactionView view{91}; sf::ReactionField worker;
    sf::ReactionField::Checkpoint saved{}, actual{};
    sf::sound::Voice voice;
    std::vector<int16_t> pcm;
    std::vector<uint8_t> frames;
    bool loss=false, rejoin=false;
    ReactionRun() { view.allow_remote(true); view.present(0); pcm.reserve(samples); }
    void step(unsigned ms) {
        const bool connected = ms < 2400 || ms >= 4000;
        if (ms % 50 == 0) {
            require(worker.advance(), "worker advance");
            if (connected) {
                const auto packet=sf::encode(91,worker);
                require(view.receive(packet.data(),packet.size(),ms), "image admission");
                if (worker.sequence()%5==0) {
                    sf::ReactionField::Checkpoint state{};
                    require(worker.export_checkpoint(state), "export");
                    sf::checkpoint::Prepared prepared(state);
                    for (std::size_t i=0;i<sf::checkpoint::parts;++i) {
                        const auto part=prepared.packet(91,worker.sequence(),i);
                        require(view.receive(part.data(),part.size(),ms), "checkpoint admission");
                    }
                }
                if (worker.sequence()==48) require(worker.export_checkpoint(saved), "saved reference");
            }
        }
        if (ms==2400) view.transport_lost();
        const auto caught=view.follower().caught_up;
        view.step(ms); view.present(ms);
        if (view.follower().caught_up!=caught) {
            require(view.follower().local().sequence()==48, "catchup sequence");
            require(view.follower().local().export_checkpoint(actual)&&actual==saved,"catchup concentrations");
        }
        if (!connected&&!view.follower().remote()) loss=true;
        if (loss&&connected&&view.follower().remote()) rejoin=true;
        const auto word=sf::sound::controls(view.image(),2,ms<7800);
        std::array<int16_t,24> block{}; voice.render(word,block.data(),block.size());
        pcm.insert(pcm.end(),block.begin(),block.end());
        if (ms%40==0) frames.insert(frames.end(),view.image().begin(),view.image().end());
    }
    void finish() const {
        require(loss&&rejoin&&view.follower().caught_up==1&&view.follower().cold_losses==0,"reaction loss/rejoin");
        require(pcm.size()==samples&&std::any_of(pcm.begin(),pcm.end(),[](auto v){return v!=0;}),"reaction actual PCM");
        require(std::all_of(pcm.end()-2400,pcm.end(),[](auto v){return v==0;}),"reaction final silence");
    }
};
struct SpectralRun {
    Surface surface{123}; std::vector<int16_t> pcm; std::vector<uint16_t> frames;
    unsigned last_contact=0;
    SpectralRun(){pcm.reserve(samples);}
    void step(unsigned q) {
        const unsigned us=q*250, ms=us/1000;
        // Repeat calibrated contact every 5 ms while held. Two musical gestures,
        // with release during ReactionField blackout, then fresh rearm.
        if (q%20==0) {
            const bool down=(ms>=100&&ms<2800)||(ms>=3300&&ms<7000);
            const unsigned segment=ms/150;
            surface.contact(down,20+(segment*23)%200,20+(segment*17)%136,us);
            last_contact=us;
        }
        surface.service(us);
        if (pcm.size()<=std::size_t(q)*6 && pcm.size()<samples) {
            std::array<int16_t,128> block{}; surface.pcm(block.data());
            pcm.insert(pcm.end(),block.begin(),block.end());
        }
        if (q%160==0) {
            const auto v=surface.snapshot(); std::array<uint16_t,320*8> strip{};
            for (unsigned y=0;y<240;y+=8) {
                require(Surface::raster(v,y,8,strip.data()),"spectral raster");
                frames.insert(frames.end(),strip.begin(),strip.end());
            }
        }
    }
    void finish() const {
        require(last_contact>0&&surface.spectra()>20&&surface.expired()==0,"spectral results");
        require(pcm.size()==samples&&std::any_of(pcm.begin(),pcm.end(),[](auto v){return v!=0;}),"spectral actual PCM");
        require(std::all_of(pcm.begin()+2900*24,pcm.begin()+3200*24,[](auto v){return v==0;}),"spectral release gap");
        require(std::all_of(pcm.end()-2400,pcm.end(),[](auto v){return v==0;}),"spectral final silence");
    }
};
int main() {
    ReactionRun r0,r1; SpectralRun s0,s1;
    for(unsigned ms=0;ms<duration_ms;++ms) r0.step(ms);
    for(unsigned q=0;q<ticks;++q) s0.step(q);
    for(unsigned q=0;q<ticks;++q) { if(q%4==0)r1.step(q/4); s1.step(q); }
    r0.finish();r1.finish();s0.finish();s1.finish();
    require(r0.pcm==r1.pcm&&r0.frames==r1.frames,"reaction isolated vs interleaved");
    require(s0.pcm==s1.pcm&&s0.frames==s1.frames,"spectral isolated vs interleaved");
    std::printf("PASS co-resident ReactionField + Spectral Surface: each %zu PCM samples, reaction %zu projected pixels, spectral %zu RGB565 pixels, spectral publications %u, exact isolated/interleaved output, checkpoint catch-up/rejoin, silence gap and final mute\n",r1.pcm.size(),r1.frames.size(),s1.frames.size(),s1.surface.spectra());
}
