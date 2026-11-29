#include "dma_block.hpp"
#include "clock_sink.hpp"
#include "core.hpp"
#include <cassert>
#include <cstdio>
#include <algorithm>
using namespace cyd_platform;
int main() {
    DmaBlock block;
    for(auto w:block.data) assert(w==0x8000);
    for(int v=-32768;v<=32767;++v)
        assert(DmaBlock::encode(std::int16_t(v))==std::uint16_t(ClockSink::encode(std::int16_t(v))*256u));
    // Legacy SDK descriptor auto-clear writes zero bytes, not DAC midpoint.
    assert(DmaBlock::encode(0)==0x8000 && std::uint16_t(0)!=DmaBlock::encode(0));
    std::array<std::int16_t,DmaBlock::frames> pcm{};
    std::size_t exact=0,nonneutral=0,panic_neutral=0;
    for(int material=0;material<3;++material) {
        grimoire::Engine engine;
        engine.material(material); engine.start_orbit();
        DmaAdmission admission;
        for(int i=0;i<192;++i) {
            if(i==16) engine.down({14,120});
            if(i>16 && i<100) engine.move({(i*13)%128,(i*7)%128});
            if(i==100) engine.up();
            if(i==160) engine.panic();
            engine.process(pcm.data(),pcm.size());
            const auto status=admission.submit(pcm.data(),[&](const std::uint16_t* data,std::size_t bytes){
                assert(bytes==512);
                for(std::size_t j=0;j<pcm.size();++j) {
                    auto expected=std::uint16_t(ClockSink::encode(pcm[j])*256u);
                    assert(data[2*j]==expected && data[2*j+1]==expected);
                    exact+=2;
                    nonneutral+=(expected!=DmaBlock::neutral);
                    if(i>=160) { assert(expected==DmaBlock::neutral); ++panic_neutral; }
                }
                return DmaWriteResult{true,bytes};
            });
            assert(status==DmaAdmissionResult::complete);
        }
        admission.inhibit();
        assert(admission.output_may_be_pending()); // not a drain witness
        assert(admission.submit(pcm.data(),[](const std::uint16_t*,std::size_t){assert(false);return DmaWriteResult{};})==DmaAdmissionResult::inhibited);
    }
    unsigned cases=0;
    for(bool ok:{false,true}) for(std::size_t bytes=0;bytes<=DmaBlock::bytes+1;++bytes) {
        DmaAdmission a;
        auto result=a.submit(pcm.data(),[&](const std::uint16_t*,std::size_t){return DmaWriteResult{ok,bytes};});
        bool full=ok&&bytes==DmaBlock::bytes;
        assert((result==DmaAdmissionResult::complete)==full);
        assert(a.inhibited()!=full && a.output_may_be_pending());
        if(!full) assert(a.submit(pcm.data(),[](const std::uint16_t*,std::size_t){assert(false);return DmaWriteResult{};})==DmaAdmissionResult::inhibited);
        ++cases;
    }
    DmaAdmission invalid;
    assert(invalid.submit(nullptr,[](const std::uint16_t*,std::size_t){assert(false);return DmaWriteResult{};})==DmaAdmissionResult::invalid);
    assert(invalid.inhibited() && !invalid.output_may_be_pending());
    DmaAdmission panic;
    panic.inhibit();
    assert(panic.submit(pcm.data(),[](const std::uint16_t*,std::size_t){assert(false);return DmaWriteResult{};})==DmaAdmissionResult::inhibited);
    assert(!panic.output_may_be_pending());
    assert(nonneutral>0 && panic_neutral==3u*32*128);
    std::printf("P19: 65536 PCM codes, %zu exact stereo words, %zu nonneutral frames, %zu post-core-panic neutral frames, %u write outcomes, sizeof admission=%zu\n",exact,nonneutral,panic_neutral,cases,sizeof(DmaAdmission));
}
