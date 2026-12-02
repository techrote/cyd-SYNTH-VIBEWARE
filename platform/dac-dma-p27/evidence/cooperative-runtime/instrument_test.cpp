// Actual pinned Session + Grimoire core/panel. EOF/SPI/touch acquisition modeled.
#include "cooperative.hpp"
#include "dma_session.hpp"
#include "panel.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <deque>
#include <iostream>
using C=cyd_dma::experimental::Cooperative;
using S=cyd_dma::Session;
using Clock=std::chrono::steady_clock;
struct Instrument {
    S session;
    grimoire::Engine engine, reference;
    grimoire::Touch input{engine}, ref_input{reference};
    grimoire::PanelRaster panel;
    grimoire::PanelFrame frame{};
    std::array<std::uint16_t,grimoire::width*8+2> strip{};
    std::array<std::array<std::uint8_t,256>,4> dma{};
    std::deque<S::Block> expected;
    unsigned slot=0, touch_count=0, consumed=0, audible=0, transferred=0;
    std::uint64_t t=0,next,max_dsp_ns=0,max_raster_ns=0,max_touch_ns=0;
    bool cancel=false;
    explicit Instrument(unsigned phase):next(phase){
        for(unsigned i=0;i<8;++i)eof();
        assert(session.primed());
        assert(!input.down(120,100)&&!ref_input.down(120,100));
        for(unsigned i=0;i<4;++i)push();
        assert(session.arm(true)); // software model only; not fresh-intent or electrical permission
    }
    bool running()const{return session.is_running();}
    bool failed()const{return session.failed();}
    unsigned queued()const{return session.queued();}
    std::uint64_t now_us()const{return t/3;}
    void eof(){
        auto& d=dma[slot++%4];const bool active=running();
        assert(session.begin_callback());
        session.eof(d.data(),d.size(),d.size(),[&](void* dst,std::size_t bytes,const std::uint8_t* data,std::size_t n){
            assert(dst==d.data()&&bytes==256&&n==128);
            if(active){assert(!expected.empty());for(unsigned i=0;i<n;++i){assert(data[i]==expected.front()[i]);audible+=data[i]!=S::midpoint;}expected.pop_front();++consumed;}
            else for(unsigned i=0;i<n;++i)assert(data[i]==S::midpoint);
            return true;
        });
        session.end_callback();assert(!failed());
    }
    void advance(unsigned us){auto end=t+3ull*us;while(next<=end){eof();next+=16000;}t=end;}
    static void measure(std::uint64_t& max,Clock::time_point start){auto n=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();if(std::uint64_t(n)>max)max=std::uint64_t(n);}
    void push(){
        std::array<std::int16_t,S::frames> pcm{};auto start=Clock::now();engine.process(pcm.data(),pcm.size());bool ok=session.push(pcm.data());measure(max_dsp_ns,start);assert(ok);
        S::Block codes{};for(unsigned i=0;i<pcm.size();++i){assert(pcm[i]==reference.sample());codes[i]=S::encode(pcm[i]);}expected.push_back(codes);
    }
    bool produce(){advance(1000);push();return true;}
    bool touch(){advance(500);++touch_count;auto start=Clock::now();
        if(cancel){input.cancel();measure(max_touch_ns,start);ref_input.cancel();assert(session.request_mute(true));expected.clear();return true;}
        int x=16+int(touch_count*17%280),y=40+int(touch_count*11%160);
        bool flush=input.move(x,y);measure(max_touch_ns,start);assert(!flush&&!ref_input.move(x,y));return true;
    }
    bool raster(unsigned y,unsigned n){advance(1500);strip.front()=0x5aa5;strip.back()=0xa55a;auto start=Clock::now();
        if(y==0){frame=grimoire::capture_panel(engine,input);panel.begin(frame);}
        bool ok=panel.render(int(y),int(n),strip.data()+1);measure(max_raster_ns,start);return ok;
    }
    bool transfer(unsigned y,unsigned n){
        assert(strip.front()==0x5aa5&&strip.back()==0xa55a);
        std::array<std::uint16_t,grimoire::width> line{};
        for(unsigned j=0;j<n;++j){int sy=grimoire::source_y(int(y+j));if(sy>=0)grimoire::row(frame.engine,sy,line.data());else for(int x=0;x<grimoire::width;++x){int g=x*6/grimoire::width;line[x]=(x==0||g!=(x-1)*6/grimoire::width||y+j==grimoire::pad_end)?0x0842:frame.buttons[g];}
            assert(std::equal(line.begin(),line.end(),strip.begin()+1+j*grimoire::width));}
        advance(1076);++transferred;return true;
    }
};
int main(){
    std::uint64_t frames=0,blocks=0,audible=0,dsp=0,raster=0,touch=0;
    for(unsigned phase=1;phase<=16000;phase+=1000){Instrument a(phase);C c({1000,500,1500,1076,500});
        for(unsigned f=0;f<8;++f)for(unsigned s=0;s<30;++s)assert(c.step(a,s%5==0)==C::Result::progress);
        assert(c.stats().frames==8&&a.transferred==240&&a.audible>0);
        frames+=c.stats().frames;blocks+=a.consumed;audible+=a.audible;
        a.cancel=true;assert(c.step(a,true)==C::Result::inactive);assert(a.transferred==240);
        for(unsigned i=0;i<8;++i){a.eof();}assert(a.session.primed()&&!a.running()&&a.queued()==0);
        assert(c.step(a,true)==C::Result::inactive);assert(a.session.close_callbacks()&&!a.session.begin_callback());
        dsp=std::max(dsp,a.max_dsp_ns);raster=std::max(raster,a.max_raster_ns);touch=std::max(touch,a.max_touch_ns);
    }
    std::cout<<"actual core frames="<<frames<<" checked running EOF="<<blocks<<" nonneutral DAC samples="<<audible<<"; all PCM/565 comparisons, mute/drain, callback close PASS\n"
             <<"host maximum ns: DSP+queue="<<dsp<<" panel="<<raster<<" touch dispatch="<<touch<<" (not target bounds)\n";
}
