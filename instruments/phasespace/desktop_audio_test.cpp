#include "desktop_audio.hpp"
#include <cstdio>
#include <cstdlib>
using namespace phase;
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"line %d: %s\n",__LINE__,#x);std::abort();}} while(0)
struct Model {
    Surface ui;
    DesktopIntent intent;
    Engine engine;
    DesktopPump pump;
    DesktopPump::Blocks pcm{};
    std::array<bool,4> inQueue{};
    unsigned resets=0,writes=0;
    bool failReset=false,panicDuringWrite=false;
    void touch(bool down,int x,int y){ui.touch(down,x,y);intent.publish(ui.c);}
    void panic(){touch(true,310,230);touch(false,310,230);}
    void restart(){touch(true,160,60);}
    bool available(unsigned i){return !inQueue[i];}
    bool reset(){++resets;if(failReset)return false;inQueue.fill(false);return true;}
    bool write(unsigned i){CHECK(!inQueue[i]);inQueue[i]=true;++writes;
        if(panicDuringWrite){panicDuringWrite=false;panic();restart();}return true;}
    PumpResult step(){return pump.step(intent,engine,nullptr,pcm,*this);}
    void start(){restart();CHECK(step()==PumpResult::Queued);CHECK(writes==4);CHECK(audible());}
    bool audible()const {for(unsigned i=0;i<pcm.size();++i)if(inQueue[i])for(auto v:pcm[i])if(v)return true;return false;}
};
int main(){
    // Negative control: the old adapter only reads final control when a
    // header is free, never resets the queue on panic. All four old buffers
    // are still nonzero and a quick new contact hides the panic bit.
    {Model m;m.start();m.panic();m.restart();CHECK(!m.ui.c.panic);const auto writes=m.writes;
        for(unsigned i=0;i<m.pcm.size();++i)if(m.available(i)){
            m.engine.render(m.ui.c.pack(),m.pcm[i].data(),block);m.write(i);}
        CHECK(m.audible()&&m.writes==writes&&m.resets==0);}
    for(unsigned occupancy=1;occupancy<=4;++occupancy){
        Model m;m.start();for(unsigned i=occupancy;i<4;++i)m.inQueue[i]=false;
        m.panic();m.restart();CHECK(!m.ui.c.panic);
        const auto writes=m.writes;CHECK(m.step()==PumpResult::Drained);
        CHECK(m.resets==1&&m.writes==writes&&!m.audible());
        CHECK(m.step()==PumpResult::Queued);CHECK(m.audible());CHECK(m.resets==1);
        m.touch(false,160,60);m.inQueue.fill(false);
        CHECK(m.step()==PumpResult::Queued);CHECK(m.audible());CHECK(m.resets==1); // normal release tail
    }
    {Model m;m.start();m.panic();m.failReset=true;const auto writes=m.writes;
        CHECK(m.step()==PumpResult::Failed);m.failReset=false;m.restart();
        CHECK(m.step()==PumpResult::Failed);CHECK(m.writes==writes&&m.resets==1);}
    {Model m;m.start();m.inQueue[2]=false;m.panicDuringWrite=true;
        CHECK(m.step()==PumpResult::Drained);CHECK(m.resets==1&&!m.audible());
        CHECK(m.step()==PumpResult::Queued&&m.audible());}
    {Model m;m.start();m.touch(true,310,230);CHECK(m.step()==PumpResult::Drained);
        m.touch(true,100,100);CHECK(m.ui.c.panic);CHECK(m.step()==PumpResult::Queued&&!m.audible());
        m.touch(true,310,230);CHECK(m.step()==PumpResult::Idle&&m.resets==1);
        m.touch(false,310,230);m.restart();m.inQueue.fill(false);
        CHECK(m.step()==PumpResult::Queued&&m.audible());}
    std::puts("PASS: coalesced panic, all four occupancies, normal release tail, failed reset, panic during write, held contact");
}
