#include "desktop_audio.hpp"
#include <cstdio>
#include <cstdlib>
using namespace gridseq;
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"line %d: %s\n",__LINE__,#x);std::abort();}} while(0)
struct Model {
    Surface ui;DesktopIntent intent;Engine engine;DesktopPump pump;
    DesktopPump::Blocks pcm{};std::array<bool,4> inQueue{};
    unsigned resets=0,writes=0;bool failReset=false,failWrite=false,panicDuringWrite=false;
    void touch(bool down,int x,int y){ui.touch(down,x,y);intent.publish(ui.c);}
    void tap(int x,int y){touch(true,x,y);touch(false,x,y);}
    void panic(){tap(310,230);}
    void transport(){tap(32,220);}
    bool available(unsigned i){return !inQueue[i];}
    bool reset(){++resets;if(failReset)return false;inQueue.fill(false);return true;}
    bool write(unsigned i){CHECK(!inQueue[i]);if(failWrite)return false;
        inQueue[i]=true;++writes;if(panicDuringWrite){panicDuringWrite=false;panic();transport();}return true;}
    PumpResult step(){return pump.step(intent,engine,nullptr,pcm,*this);}
    bool audible()const {for(unsigned i=0;i<pcm.size();++i)if(inQueue[i])for(auto v:pcm[i])if(v)return true;return false;}
    void start(){transport();CHECK(step()==PumpResult::Queued);CHECK(writes==4&&audible());}
};
int main(){
    // INTEGRATION037 negative: original free-header-only loop cannot
    // observe a panic/restart when the whole queue remains occupied.
    {Model m;m.start();m.panic();m.transport();const auto w=m.writes;
        for(unsigned i=0;i<m.pcm.size();++i)if(m.available(i)){m.engine.render(m.ui.c,m.pcm[i].data(),block);m.write(i);}
        CHECK(m.ui.c.play&&m.audible()&&m.writes==w&&m.resets==0);}
    for(unsigned occupancy=1;occupancy<=4;++occupancy){
        Model m;m.start();for(unsigned i=occupancy;i<4;++i)m.inQueue[i]=false;
        m.panic();m.transport();const auto w=m.writes;
        CHECK(m.step()==PumpResult::Drained&&m.resets==1&&m.writes==w&&!m.audible());
        CHECK(m.step()==PumpResult::Queued&&m.audible());
        m.touch(true,100,35);m.touch(false,100,35);m.inQueue.fill(false);
        CHECK(m.ui.c.play&&m.step()==PumpResult::Queued&&m.resets==1);
    }
    {Model m;m.start();m.transport();m.transport();CHECK(m.step()==PumpResult::Drained);
        CHECK(m.step()==PumpResult::Queued&&m.audible());m.tap(96,220);
        CHECK(m.step()==PumpResult::Drained&&m.resets==2&&!m.audible());}
    {Model m;m.start();m.panic();m.failReset=true;const auto w=m.writes;
        CHECK(m.step()==PumpResult::Failed);m.failReset=false;m.transport();
        CHECK(m.step()==PumpResult::Failed&&m.writes==w&&m.resets==1);}
    {Model m;m.start();m.inQueue[1]=false;m.failWrite=true;const auto w=m.writes;
        CHECK(m.step()==PumpResult::Failed);m.failWrite=false;CHECK(m.step()==PumpResult::Failed&&m.writes==w);}
    {Model m;m.start();m.inQueue[2]=false;m.panicDuringWrite=true;
        CHECK(m.step()==PumpResult::Drained&&m.resets==1&&!m.audible());CHECK(m.step()==PumpResult::Queued&&m.audible());}
    {Model m;m.start();m.touch(true,100,35);m.touch(true,310,230);
        CHECK(m.step()==PumpResult::Drained);m.touch(true,32,220);CHECK(!m.ui.c.play);
        CHECK(m.step()==PumpResult::Queued&&!m.audible());m.touch(false,32,220);m.transport();m.inQueue.fill(false);
        CHECK(m.step()==PumpResult::Queued&&m.audible());}
    {Model m;m.start();const auto epoch=m.ui.c.epoch;for(unsigned i=0;i<256;++i)m.panic();
        CHECK(m.ui.c.epoch==epoch);CHECK(m.step()==PumpResult::Drained&&!m.audible());}
    std::puts("PASS: full/partial queues, panic and transport coalescing, phase reset, ordinary release, held contact, failed reset/write, concurrent submit, epoch wrap");
}
