#include "platform/radio/radio_surface_binding.hpp"
#include <cstring>
#include <new>
#ifdef _WIN32
#define EXPORT extern "C" __declspec(dllexport)
#else
#define EXPORT extern "C" __attribute__((visibility("default")))
#endif
namespace {
using Binding=cyd::platform::RadioSurfaceBinding;
struct Frame { uint16_t size=0; uint8_t bytes[morph::Reply{}.size()]{}; };
struct Queue {
    std::array<Frame,4> slots{}; unsigned rd=0,count=0;
    template<class P> bool push(const P& p){if(count==slots.size())return false;auto& f=slots[(rd+count)%slots.size()];f.size=uint16_t(p.size());std::copy(p.begin(),p.end(),f.bytes);++count;return true;}
    bool pop(Frame& f){if(!count)return false;f=slots[rd];rd=(rd+1)%slots.size();--count;return true;}
    void clear(){rd=count=0;}
};
struct App {
    Binding host{1};morph::radio::Node node{1};Queue to_node,to_host;
    uint64_t samples=0,tick=0;unsigned mode=0;uint32_t drops=0,refused=0;
    uint32_t now()const{return uint32_t(samples*1000000/24000);}
    void set_mode(unsigned m){if(m>2||m==mode)return;mode=m;to_node.clear();to_host.clear();host.enable(mode!=0,true);}
    void service(uint32_t t){
        auto transmit=[&](Queue& q,const auto& p){if(mode==2){++drops;return true;}if(mode==0)return false;if(!q.push(p)){++refused;return false;}return true;};
        Frame f{};for(unsigned i=0;i<4&&to_node.pop(f);++i)if(mode==1)node.receive(f.bytes,f.size,t);
        if(mode!=0)node.step(t,[&](const auto& p){return transmit(to_host,p);});
        host.service<Frame>(true,[&]{return t;},[&](Frame& p){return to_host.pop(p);},[&](const auto& p){return transmit(to_node,p);},[](Binding::Work){return true;});
    }
    void block(int16_t* pcm){const auto end=(samples+128)*1000000/24000;for(;tick<end;tick+=100)service(uint32_t(tick));host.pcm(pcm);samples+=128;}
};
}
EXPORT void* app_new(){return new(std::nothrow) App;}
EXPORT void app_delete(void* p){delete static_cast<App*>(p);}
EXPORT void app_mode(void* p,unsigned m){static_cast<App*>(p)->set_mode(m);}
EXPORT void app_contact(void* p,unsigned down,unsigned x,unsigned y){auto& a=*static_cast<App*>(p);a.host.contact(down!=0,x,y,a.now());}
EXPORT void app_cancel(void* p){static_cast<App*>(p)->host.cancel();}
EXPORT void app_block(void* p,int16_t* pcm){static_cast<App*>(p)->block(pcm);}
EXPORT void app_frame(void* p,uint16_t* rgb){auto v=static_cast<App*>(p)->host.snapshot();for(unsigned y=0;y<240;y+=8)Binding::Surface::raster(v,y,8,rgb+y*320);}
EXPORT void app_stats(void* p,uint32_t* out){auto& a=*static_cast<App*>(p);out[0]=a.host.local_count();out[1]=a.host.remote_count();out[2]=a.host.ready(a.now());out[3]=a.drops;out[4]=a.refused;out[5]=a.host.snapshot().active;out[6]=uint32_t(a.samples);out[7]=a.host.counters().rejected;}
