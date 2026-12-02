// Actual portable touch/PCM/strip workload; Arduino build is serial-only, never enables outputs.
#include "../../panel.hpp"
#include <cstdio>
#ifdef ARDUINO
#include <Arduino.h>
#else
#include <chrono>
#endif
using morph::performance::cyd::Surface;
static int16_t pcm[128];
static uint16_t pixels[Surface::width*Surface::strip];
static uint32_t clock_us(){
#ifdef ARDUINO
    return micros();
#else
    return uint32_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
#endif
}
static bool bench(){
    Surface s(321);uint32_t now=0,stepmax=0,pcmmax=0,stripmax=0;uint64_t audio=0,video=0;unsigned audible=0;
    for(unsigned b=0;b<120;++b){
        if(b<90)s.contact(true,20+(b/15)*30,30+(b/15)*20,now);else s.contact(false,0,0,now);
        for(unsigned i=0;i<21;++i){auto t=clock_us();s.service(now);auto d=uint32_t(clock_us()-t);if(d>stepmax)stepmax=d;now+=250;}
        auto t=clock_us();s.pcm(pcm);auto d=uint32_t(clock_us()-t);if(d>pcmmax)pcmmax=d;
        bool nonzero=false;for(auto a:pcm){audio+=uint16_t(a);nonzero|=a!=0;}audible+=nonzero;
        if(b%4==0){const auto v=s.snapshot();for(unsigned y=0;y<240;y+=8){t=clock_us();if(!Surface::raster(v,y,8,pixels))return false;d=uint32_t(clock_us()-t);if(d>stripmax)stripmax=d;for(auto p:pixels)video+=p;}}
#ifdef ARDUINO
        if(b%16==0)delay(1);
#endif
    }
    bool silent=true;for(auto a:pcm)silent&=a==0;
    const bool ok=s.spectra()==6&&s.expired()==0&&silent&&audible>70;
    std::printf("%s surface_bytes=%u strip_bytes=%u spectra=%lu expired=%lu audible=%u audio=%llu video=%llu step_max_us=%lu pcm_max_us=%lu strip_max_us=%lu\n",ok?"PASS":"FAIL",unsigned(sizeof(Surface)),unsigned(sizeof(pixels)),(unsigned long)s.spectra(),(unsigned long)s.expired(),audible,(unsigned long long)audio,(unsigned long long)video,(unsigned long)stepmax,(unsigned long)pcmmax,(unsigned long)stripmax);
    return ok;
}
#ifdef ARDUINO
void setup(){Serial.begin(115200);delay(500);Serial.println("Spectral CYD digital bench: r to run; no DAC/display/radio");}
void loop(){if(Serial.available()&&Serial.read()=='r')bench();delay(1);}
#else
int main(){return bench()?0:1;}
#endif
