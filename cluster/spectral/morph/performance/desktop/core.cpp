// HYBRID093 desktop-only C ABI. One calling thread owns Panel and Voice.
#include "../performance.hpp"
#include <chrono>
#include <new>
#ifdef _WIN32
#define API extern "C" __declspec(dllexport)
#else
#define API extern "C" __attribute__((visibility("default")))
#endif
using morph::performance::Panel;
using Clock=std::chrono::steady_clock;
struct Session {
    Panel panel{123};
    Clock::time_point start=Clock::now();
    uint32_t now() const {return uint32_t(std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count());}
};
API void* spectral_create(){return new(std::nothrow) Session;}
API void spectral_destroy(void* h){delete static_cast<Session*>(h);}
API int spectral_touch(void* h,unsigned x,unsigned y,unsigned pitch,unsigned level){return h&&static_cast<Session*>(h)->panel.touch({x,y,pitch,level});}
API void spectral_release(void* h){if(h)static_cast<Session*>(h)->panel.release();}
API void spectral_pump(void* h){
    if(!h)return;
    auto& s=*static_cast<Session*>(h);
    // One bounded host dispatch (begin + 24 computation slices + take).
    for(unsigned i=0;i<26;++i)s.panel.tick(s.now(),[](const morph::Request&){return false;});
}
API int spectral_render(void* h,int16_t* dst,unsigned count){
    if(!h||!dst||count!=128)return 0;
    static_cast<Session*>(h)->panel.render(dst,count);return 1;
}
API uint32_t spectral_stat(void* h,unsigned which){
    if(!h)return 0;
    const auto& p=static_cast<Session*>(h)->panel;
    switch(which){case 0:return p.local_count;case 1:return p.expired;case 2:return p.sounding();default:return 0;}
}
