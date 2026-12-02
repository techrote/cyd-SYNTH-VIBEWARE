#include "recorder.hpp"
#include <cassert>
#include <iostream>
#include <string>
using cyd_dma::evidence::ServiceRecorder;
using R = ServiceRecorder<2>;
using S = R::Result;
static unsigned checks=0;
#define CHECK(x) do { ++checks; if (!(x)) { std::cerr << "FAIL line " << __LINE__ << '\n'; std::abort(); } } while (0)

template<std::size_t N> void json(const ServiceRecorder<N>& r) {
    CHECK(r.exportable());
    std::cout << "{\"schema\":\"p27-service-trace-v1\",\"source_sha\":\"" << std::string(40,'a')
        << "\",\"artifact_sha256\":\"" << std::string(64,'b')
        << "\",\"origin\":\"synthetic\",\"clock\":\"extended-monotonic-us-floor\",\"frames\":128,\"sample_rate\":24000,\"epoch_us\":" << r.epoch()
        << ",\"expected_blocks\":" << r.planned() << ",\"capture_dropped\":" << r.dropped()
        << ",\"reported_underruns\":" << r.underruns() << ",\"rows\":[";
    for (std::uint32_t i=0;i<r.size();++i) {
        auto p=r.row(i); CHECK(p);
        if (i) std::cout << ',';
        std::cout << "{\"seq\":" << p->seq << ",\"start_us\":" << r.epoch()+p->start_offset_us
            << ",\"finish_us\":" << r.epoch()+p->finish_offset_us << '}';
    }
    std::cout << "]}\n";
}
int main() {
    // High extended epoch; no truncation to a 32-bit absolute clock.
    constexpr std::uint64_t epoch=5000000000ULL;
    R nominal(epoch,2);
    CHECK(!nominal.exportable() && nominal.row(0)==nullptr);
    CHECK(nominal.record(0,epoch,epoch+100)==S::stored);
    CHECK(nominal.record(1,epoch+5334,epoch+5434)==S::stored);
    CHECK(nominal.seal(0) && nominal.exportable() && nominal.size()==2);
    CHECK(nominal.row(1)->start_offset_us==5334 && nominal.row(2)==nullptr);
    CHECK(nominal.record(1,epoch,epoch)==S::rejected && !nominal.seal(1));
    CHECK(nominal.exportable() && nominal.underruns()==0); json(nominal);
    R saturated(epoch,5);
    CHECK(saturated.record(1,epoch+5334,epoch+5400)==S::stored);
    CHECK(saturated.record(2,epoch+10667,epoch+10800)==S::stored);
    CHECK(saturated.record(3,epoch+16000,epoch+16100)==S::dropped);
    CHECK(saturated.record(4,epoch+21334,epoch+21400)==S::dropped);
    CHECK(saturated.seal(1) && saturated.dropped()==2 && saturated.size()==2);
    CHECK(saturated.row(0)->seq==1 && saturated.row(1)->seq==2); json(saturated);
    R late(epoch,1); CHECK(late.record(0,epoch,epoch+5334)==S::stored);
    CHECK(late.seal(0)); json(late);
    R empty(epoch,2); CHECK(empty.seal(0)); json(empty);
    // Refuse invalid plan/clock, order, overlap, duplicate even after full,
    // out-of-window seq, relative-offset overflow and invalid underrun source.
    R zero(epoch,0); CHECK(!zero.seal(0));
    R large(epoch,100001); CHECK(!large.seal(0));
    R horizon(R::max_us-1,1); CHECK(!horizon.seal(0));
    R huge(UINT64_MAX,1); CHECK(!huge.seal(0));
    R early(epoch,1); CHECK(early.record(0,epoch-1,epoch)==S::rejected && !early.seal(0));
    R reversed(epoch,1); CHECK(reversed.record(0,epoch+2,epoch+1)==S::rejected && !reversed.seal(0));
    R out(epoch,1); CHECK(out.record(1,epoch,epoch)==S::rejected && !out.seal(0));
    R overflow(epoch,1); CHECK(overflow.record(0,epoch,epoch+UINT32_MAX+1ULL)==S::rejected && !overflow.seal(0));
    R bound(R::max_us-10000,1); CHECK(bound.record(0,R::max_us,R::max_us+1)==S::rejected && !bound.seal(0));
    R overlap(epoch,2); CHECK(overlap.record(0,epoch,epoch+2)==S::stored);
    CHECK(overlap.record(1,epoch+1,epoch+3)==S::rejected && !overlap.seal(0));
    R dup(epoch,4); CHECK(dup.record(0,epoch,epoch)==S::stored);
    CHECK(dup.record(1,epoch+1,epoch+1)==S::stored);
    CHECK(dup.record(2,epoch+2,epoch+2)==S::dropped);
    CHECK(dup.record(2,epoch+3,epoch+3)==S::rejected && !dup.seal(0));
    R bad_count(epoch,1); CHECK(!bad_count.seal(100001) && !bad_count.exportable());
    ServiceRecorder<> full(epoch,100000);
    for(std::uint32_t i=0;i<100000;++i) {
        auto t=epoch+(std::uint64_t(i)*16000+2)/3;
        auto result=full.record(i,t,t+20);
        CHECK(result==(i<256?ServiceRecorder<>::Result::stored:ServiceRecorder<>::Result::dropped));
    }
    CHECK(full.seal(0) && full.size()==256 && full.dropped()==99744);
    CHECK(full.row(255)->seq==255 && full.row(256)==nullptr);
    std::cerr << "PASS " << checks << " checks; sizeof(ServiceRecorder<256>)=" << sizeof(full) << " bytes (host only)\n";
}
