#include "running_window.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
using namespace cyd_dma::experimental;
using R=RunningWindow::Result;
using T=RunningWindow::Time;
struct Model {
    T now; unsigned gen=0,q=4,scan=0,draw=0,tx=0,produced=0,cancelled=0;
    bool active=true,fault=false;
    unsigned last_draw=999,last_tx=999;
    bool running(){return active;} bool failed(){return fault;}
    unsigned generation(){return gen;} unsigned queued(){return q;}
    T now_us(){return now;}
    bool produce(){++produced;++q;now+=100;return true;}
    bool touch(T deadline){++scan;now+=100;return now<deadline;}
    bool raster(unsigned y,unsigned n){assert(n==8);last_draw=y;++draw;now+=100;return true;}
    bool transfer(unsigned y,unsigned n){assert(n==8&&y==last_draw);last_tx=y;++tx;now+=100;return true;}
    bool cancel(){++cancelled;active=false;++gen;return true;}
    bool poll_lease(bool healthy){if(!healthy)fault=true;return healthy&&active;}
};
int main(){
    constexpr Cooperative::Budget b{1000,500,1500,6000,500};
    unsigned cases=0;
    for(T base:{T(0),T(1000000000000ULL),std::numeric_limits<T>::max()-T(20000)}){
        for(int off:{-1,0,1}){
            // At transfer admission, remaining time must strictly exceed 7000 us.
            Model m{base};RunningWindow w(b,8000,10000);
            assert(w.step(m,base).result==R::progress&&m.tx==1);
            m.now=base+2900+off; // raster consumes 100 us
            auto a=w.step(m,base);assert(a.renew&&m.cancelled==0&&m.draw==2);
            if(off<0){assert(a.result==R::progress&&m.tx==2&&!w.pending_strip());}
            else {
                assert(a.result==R::pressure&&m.tx==1&&w.pending_strip());
                m.now=base+8000;
                assert(w.step(m,base).result==R::progress&&m.tx==2&&m.draw==2&&m.scan==2&&m.last_tx==8&&!w.pending_strip());
            }
            ++cases;
            // Raster admission at remaining 2500 us: equality must defer.
            Model n{base};RunningWindow z(b,9000,10000);
            assert(z.step(n,base).result==R::progress);
            n.now=base+7500+off;
            auto c=z.step(n,base);assert(c.result==R::pressure&&c.renew&&n.tx==1);
            assert(n.draw==(off<0?2u:1u)&&z.pending_strip()==(off<0));
            ++cases;
            // Producer cost must be observed before the visual check; both
            // operations would fit on the previous timestamp.
            Model p{base};RunningWindow v(b,8000,10000);
            assert(v.step(p,base).result==R::progress);
            p.now=base+2800+off;p.q=3;
            auto d=v.step(p,base);assert(p.produced==1&&p.q==4&&d.renew);
            assert(d.result==(off<0?R::progress:R::pressure));
            assert(p.tx==(off<0?2u:1u));++cases;
        }
    }
    std::cout<<"PASS independent strict visual reserve boundaries, producer elapsed cost and retained-strip identity: "<<cases<<" cases\n";
}
