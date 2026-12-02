#include "../../morph.hpp"
#include <cstdio>
#ifdef ARDUINO
#include <Arduino.h>
#else
#include <chrono>
#endif
using namespace morph;
static uint32_t clock_us() {
#ifdef ARDUINO
    return micros();
#else
    return uint32_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
#endif
}
static Request gesture(unsigned seq) {
    Request q{}; head(q.data(),1,123,seq,20);
    for(unsigned i=0;i<4;++i) {
        q[16+i]=uint8_t(seq*(i+3)); q[20+4*i]=uint8_t(4+i*3+seq/40);
        q[21+4*i]=uint8_t(1+i); q[22+4*i]=uint8_t((seq%40)*64/39); q[23+4*i]=uint8_t(240-i*30);
    }
    return q;
}
static void emit(const char* line) {
#ifdef ARDUINO
    Serial.println(line);
#else
    std::puts(line);
#endif
}
static int benchmark() {
    uint64_t digest=0, full_us=0, sliced_us=0;
    uint32_t full_max=0, slice_max=0;
    Job job; Scheduler scheduler(123); Reply result{};
    for(unsigned seq=1;seq<=120;++seq) {
        const auto q=gesture(seq);
        if(!job.start(q)) return 1;
        auto start=clock_us();
        for(unsigned k=0;k<24;++k) if(job.step()!=(k==23)) return 2;
        const uint32_t dt=clock_us()-start; full_us+=dt; if(dt>full_max) full_max=dt;
        // Synthetic clock isolates exact cooperative work from unqualified target deadlines.
        const uint32_t t=seq*25000u;
        if(!scheduler.begin(q,t)) return 3;
        for(unsigned k=0;k<24;++k) {
            start=clock_us(); const auto state=scheduler.step(t+k*100u);
            const uint32_t elapsed=clock_us()-start; sliced_us+=elapsed; if(elapsed>slice_max) slice_max=elapsed;
            if(state!=(k==23?State::ready:State::local)) return 4;
        }
        if(!scheduler.take(result,t+2400)||result!=job.result||scheduler.remote) return 5;
        for(unsigned k=0;k<B;++k) digest+=u16(result.data()+H+2*k);
    }
    char line[320];
    std::snprintf(line,sizeof(line),"PASS frames=120 digest=%llu full_us=%llu full_max_us=%lu sliced_us=%llu slice_max_us=%lu job_bytes=%u scheduler_bytes=%u request_bytes=%u reply_bytes=%u",static_cast<unsigned long long>(digest),static_cast<unsigned long long>(full_us),static_cast<unsigned long>(full_max),static_cast<unsigned long long>(sliced_us),static_cast<unsigned long>(slice_max),unsigned(sizeof(Job)),unsigned(sizeof(Scheduler)),unsigned(sizeof(Request)),unsigned(sizeof(Reply)));
    emit(line); return 0;
}
#ifdef ARDUINO
void setup() { Serial.begin(115200); const int rc=benchmark(); if(rc) emit("FAIL benchmark"); }
void loop() { delay(1000); }
#else
int main() { return benchmark(); }
#endif
