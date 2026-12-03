#pragma once
// Lane-local single-owner CYD consumer. Coordinates already calibrated; no GPIO/ISR.
#include "../performance.hpp"
namespace morph::performance::cyd {
struct View {
    std::array<int16_t,128> wave{};
    unsigned x=0,y=0,pitch=94,level=160;
    bool active=false;
};
class Surface {
public:
    static constexpr unsigned width=320,height=240,block=128,strip=8;
    static constexpr uint32_t contact_lease=30000;
    explicit Surface(uint32_t epoch):panel(epoch){}
    void contact(bool down,unsigned x,unsigned y,uint32_t now){
        expire(now);
        if(!down){panel.release();view.active=false;zone=Zone::none;return;}
        if(x>=width||y>=height){cancel();return;}
        last=now;
        if(zone==Zone::none){
            if(y>=208)cancel();
            else if(y>=176)zone=Zone::mute;
            else if(x<240)zone=Zone::pad;
            else zone=y<88?Zone::pitch:Zone::level;
        }
        switch(zone){
        case Zone::pad:
            if(x>=240||y>=176){panel.release();view.active=false;zone=Zone::mute;break;}
            view.x=x;view.y=y;view.active=true;
            panel.touch({x*255/239,255-y*255/175,view.pitch,view.level});break;
        case Zone::pitch: if(x>=240&&y<88)view.pitch=45+(87-y)*135/87;break;
        case Zone::level: if(x>=240&&y>=88&&y<176)view.level=(175-y)*256/87;break;
        default:break;
        }
    }
    void cancel(){panel.release();view.active=false;zone=Zone::mute;}
    void service(uint32_t now){service(now,[](const Request&){return false;});}
    template<class Send> void service(uint32_t now,Send&& send){expire(now);panel.tick(now,send);}
    void remote(bool on){panel.remote(on);}
    bool receive(const Reply& r,uint32_t now){return panel.receive(r,now);}
    State state()const{return panel.state();}
    uint32_t remote_spectra()const{return panel.remote_count;}
    void pcm(int16_t* out){panel.render(out,block);for(unsigned i=0;i<block;++i)view.wave[i]=out[i];}
    View snapshot()const{return view;}
    uint32_t spectra()const{return panel.local_count;}
    uint32_t expired()const{return panel.expired;}
    static bool raster(const View& v,unsigned top,unsigned rows,uint16_t* out){
        if(!out||!rows||rows>strip||top>=height||rows>height-top)return false;
        for(unsigned j=0;j<rows;++j){const unsigned y=top+j;
            for(unsigned x=0;x<width;++x){uint16_t c=0x1105;
                if(y<176&&x<240){c=(x%40==0||y%35==0)?0x3a69:0x2168;
                    if(v.active&&int(x)-int(v.x)>=-3&&int(x)-int(v.x)<=3&&int(y)-int(v.y)>=-3&&int(y)-int(v.y)<=3)c=0x07ff;}
                else if(y<176){const bool pitch=y<88;const unsigned p=pitch?(87-y):(175-y);const unsigned threshold=pitch?(v.pitch-45)*87/135:v.level*87/256;
                    c=x<248?0x1105:(p<=threshold?0x05e0:0x31a6);}
                else if(y<208){const unsigned k=x*127/319;const int wy=192-int(v.wave[k])*15/32768;c=int(y)==wy?0x07ff:y==192?0x39e7:0x0842;}
                else c=(x<4||x>=316||y<212||y>=236)?0x39e7:(v.active?0xa000:0x2104);
                out[j*width+x]=c;
            }
        }return true;
    }
private:
    enum class Zone {none,pad,pitch,level,mute};
    Panel panel;View view{};Zone zone=Zone::none;uint32_t last=0;
    void expire(uint32_t now){if(zone!=Zone::none&&uint32_t(now-last)>=contact_lease)cancel();}
};
}
