#include "main/probe.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace cyd_dma::evidence;
extern "C" void app_main();
static std::int64_t values[2]{};
static unsigned reads=0;
extern "C" std::int64_t esp_timer_get_time() { assert(reads<2); return values[reads++]; }
static void set(std::int64_t a,std::int64_t b) { values[0]=a; values[1]=b; reads=0; }
int main() {
    app_main(); assert(reads==0);
    assert(!cyd_clock_record(0,0,0).clock.valid && reads==0);
    set(10,10); auto b=cyd_clock_empty(); assert(b.valid && b.elapsed_us==0 && reads==2);
    set(100,107); b=cyd_clock_empty(); assert(b.valid && b.elapsed_us==7 && reads==2);
    set(8,7); assert(!cyd_clock_empty().valid && reads==2);
    set(-1,1); assert(!cyd_clock_empty().valid && reads==2);
    set(0,std::numeric_limits<std::int64_t>::max()); b=cyd_clock_empty();
    assert(b.valid && b.elapsed_us==std::uint64_t(std::numeric_limits<std::int64_t>::max()));
    auto* p=cyd_clock_begin(100,300); assert(p && reads==2);
    for(unsigned i=0;i<300;++i) {
        set(500,503); auto x=cyd_clock_record(i,100+2*i,101+2*i);
        assert(x.clock.valid && x.clock.elapsed_us==3 && reads==2);
        assert(x.result==(i<256?Recorder::Result::stored:Recorder::Result::dropped));
    }
    assert(p->seal(0) && p->size()==256 && p->dropped()==44);
    p=cyd_clock_begin(100,2); set(500,499); auto x=cyd_clock_record(0,100,101);
    assert(!x.clock.valid && x.result==Recorder::Result::stored && reads==2);
    assert(!cyd_clock_record(1,102,103).clock.valid && reads==2);
    p=cyd_clock_begin(100,2); set(-1,500); x=cyd_clock_record(0,100,101);
    assert(!x.clock.valid && x.result==Recorder::Result::rejected && reads==1);
    assert(!cyd_clock_record(1,102,103).clock.valid && reads==1);
    p=cyd_clock_begin(100,2); set(500,503); x=cyd_clock_record(2,100,101);
    assert(x.clock.valid && x.result==Recorder::Result::rejected && !p->seal(0));
    std::puts("PASS: inert entry, signed clock, equal/reversed time, 300 record brackets, fault revocation, invalid record");
}
