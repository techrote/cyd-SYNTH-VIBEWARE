// Serial-only benchmark. No radio, DAC, display or board-specific GPIO activation.
#include "../../voice.hpp"
#include <cstdio>
#ifdef ARDUINO
#include <Arduino.h>
#else
#include <chrono>
#endif
using namespace morph;
using voice::Voice;
static uint32_t clock_us(){
#ifdef ARDUINO
    return micros();
#else
    return uint32_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
#endif
}
static void bench(){
    Voice voice;Reply r{};head(r.data(),2,1,1,2*B);
    for(unsigned i=0;i<B;++i)put16(r.data()+H+2*i,32767);
    if(!voice.pitch(180)||!voice.spectrum(r))return;
    int16_t pcm[128];uint32_t maximum=0,over=0,peak=0;uint64_t total=0,digest=0;
    for(unsigned j=0;j<2000;++j){
        if(j%19==0&&!voice.spectrum(r,j%256))return;
        const auto start=clock_us();voice.render(pcm,128);const auto elapsed=uint32_t(clock_us()-start);
        total+=elapsed;if(elapsed>maximum)maximum=elapsed;if(elapsed>5333u)++over;
        for(auto s:pcm){const auto a=uint32_t(s<0?-int32_t(s):s);if(a>peak)peak=a;digest+=uint16_t(s);}
#ifdef ARDUINO
        if(j%32==0)delay(1);
#endif
    }
#ifdef ARDUINO
    Serial.printf(
#else
    std::printf(
#endif
        "dense128 blocks=2000 voice_bytes=%u mean_us=%lu max_us=%lu over_5333us=%lu peak=%lu digest=%llu\n",unsigned(sizeof(Voice)),(unsigned long)(total/2000),(unsigned long)maximum,(unsigned long)over,(unsigned long)peak,(unsigned long long)digest);
}
#ifdef ARDUINO
void setup(){Serial.begin(115200);delay(500);Serial.println("spectral voice bench: send r to run; no audio output");}
void loop(){if(Serial.available()&&Serial.read()=='r')bench();delay(1);}
#else
int main(){bench();}
#endif
