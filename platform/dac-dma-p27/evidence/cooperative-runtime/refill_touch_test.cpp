#include "running_window.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace cyd_dma::experimental;
struct Model {
    std::uint64_t t=0, first_produce=0, last_scan=0;
    unsigned q=4, scans=0, cancels=0, renders=0, transfers=0, produces=0;
    bool live=true;
    bool running(){return live;}
    bool failed(){return false;}
    unsigned generation(){return 1;}
    unsigned queued(){return q;}
    std::uint64_t now_us(){return t;}
    bool produce(){if(!produces)first_produce=t; ++produces; t+=1000; ++q;return true;}
    bool touch(std::uint64_t deadline){last_scan=t;++scans;t+=200;return t<deadline;}
    bool raster(unsigned,unsigned){++renders;t+=100;return true;}
    bool transfer(unsigned,unsigned){++transfers;t+=100;return true;}
    bool cancel(){++cancels;live=false;return true;}
    bool poll_lease(bool healthy){return healthy&&live;}
};
static void case_cross(std::uint64_t before,bool baseline){
    RunningWindow w({1000,500,2000,2000,100},8000,10000);
    Model a;
    assert(w.step(a,0).result==RunningWindow::Result::progress);
    assert(a.scans==1 && a.last_scan==0);
    a.t=before; a.q=3; // one modeled EOF since arm
    const auto second=w.step(a,0);
    assert(a.produces==1 && a.first_produce==before && a.q==4);
    if(baseline){
        assert(second.result==RunningWindow::Result::pressure && a.scans==1);
        a.t=10000;
        assert(w.step(a,0).result==RunningWindow::Result::cancelled);
        assert(a.cancels==1&&!a.live);
    }else{
        assert(second.result==RunningWindow::Result::progress && a.scans==2);
        assert(a.last_scan==before+1000 && a.renders==2 && a.transfers==2);
        a.t=10000;
        assert(w.step(a,0).result==RunningWindow::Result::progress);
        assert(a.cancels==0&&a.live);
    }
}
int main(int argc,char** argv){
    const bool baseline=argc==2&&std::strcmp(argv[1],"baseline")==0;
    case_cross(7500,baseline); case_cross(7000,baseline);
    // Below the exact due threshold, do not acquire early merely because of refill.
    RunningWindow w({1000,500,2000,2000,100},8000,10000);
    Model a; assert(w.step(a,0).result==RunningWindow::Result::progress);
    a.t=6999;a.q=3;
    assert(w.step(a,0).result==RunningWindow::Result::pressure);
    assert(a.scans==1&&a.cancels==0);
    // An actually expired acquisition is still cancelled, not accepted after refill.
    a.t=10000;
    assert(w.step(a,0).result==RunningWindow::Result::cancelled);
    assert(a.cancels==1&&a.scans==1);
    // Refill itself crossing absolute expiry must not dispatch stale input.
    RunningWindow late({1000,500,2000,2000,100},8000,10000);
    Model b;assert(late.step(b,0).result==RunningWindow::Result::progress);
    b.t=9500;b.q=3;
    assert(late.step(b,0).result==RunningWindow::Result::cancelled);
    assert(b.produces==1&&b.scans==1&&b.cancels==1);
    std::puts(baseline?"baseline stale-due cancellation reproduced":"post-refill due, strict threshold and true expiry PASS");
}
