// Digital-only engineering profile. No timer, DAC, DMA or I2S activation.
#include <Arduino.h>
#include <SPI.h>
#include <LovyanGFX.hpp>
#include <XPT2046_Touchscreen.h>
#include <clock_sink.hpp>
#include <typed_strip.hpp>
#include "../../core.hpp"
#include "../../../tts-articulation/platform_consumer.hpp"
namespace {
constexpr unsigned width=320,height=240,rows=4;
class Display final:public lgfx::LGFX_Device {
    lgfx::Bus_SPI bus_;
    lgfx::Panel_ILI9341_2 panel_;
public:
    Display(){
        auto bus=bus_.config();
        bus.spi_host=SPI2_HOST;bus.freq_write=40000000;bus.freq_read=8000000;
        bus.spi_3wire=false;bus.pin_sclk=14;bus.pin_mosi=13;bus.pin_miso=12;bus.pin_dc=2;
        bus_.config(bus);panel_.setBus(&bus_);
        auto panel=panel_.config();panel.pin_cs=15;panel.pin_rst=-1;panel.invert=true;panel.bus_shared=false;
        panel_.config(panel);setPanel(&panel_);
    }
};


Display lcd;SPIClass touchBus(VSPI);XPT2046_Touchscreen digitizer(33);
tts3::Panel panel;tts3::View frame;
cyd_platform::ClockSink sink;ttsart::ClockedBlockProducer<cyd_platform::ClockSink> producer(sink);
cyd::platform::TypedStrip<lgfx::rgb565_t,width,height,rows> strip{};
unsigned scan=height,fraction=0;uint32_t due=0,lastTouch=0,lastFrame=0,epoch=0,witness=0;
bool ready=false,bootWas=false;
int axis(int raw,int extent){return (std::clamp(raw,200,3900)-200)*(extent-1)/3700;}
void invalidate(){producer.invalidate();sink.tick();epoch=panel.epoch;}
void block(uint32_t now){
    if(uint32_t(now-due)>=0x80000000u)return;
    if(uint32_t(now-due)>10667u){panel.cancel();invalidate();due=now;fraction=0;}
    if(epoch!=panel.epoch)invalidate();
    if(sink.starved()){panel.cancel();invalidate();ready=false;return;}
    if(!producer.armed()&&!producer.arm()){ready=false;return;}
    while(sink.queued()<2*ttsart::kBlock){
        if(!producer.fill([](int16_t* out,size_t n){panel.render(out,n);})){panel.cancel();invalidate();ready=false;return;}
    }
    for(unsigned i=0;i<ttsart::kBlock;++i)witness=witness*33u+sink.tick();
    due+=5333u;if(++fraction==3){++due;fraction=0;}
}
}
void setup(){
    Serial.begin(115200);pinMode(0,INPUT_PULLUP);pinMode(21,OUTPUT);digitalWrite(21,LOW);
    if(!lcd.init())return;lcd.setRotation(5);if(lcd.width()!=320||lcd.height()!=240)return;
    touchBus.begin(25,39,32,33);if(!digitizer.begin(touchBus))return;digitizer.setRotation(0);
    digitalWrite(21,HIGH);invalidate();due=micros();ready=true;
    Serial.println("TTS003 digital-only front panel; no physical audio");
}
void loop(){
    if(!ready){delay(100);return;}
    const uint32_t now=millis();
    if(uint32_t(now-lastTouch)>=12u){lastTouch=now;
        bool boot=digitalRead(0)==LOW;
        if(boot&&!bootWas)panel.toggle();bootWas=boot;
        if(!boot){auto p=digitizer.getPoint();bool down=p.z>=400;
            if(down&&(p.x<0||p.x>4095||p.y<0||p.y>4095))panel.cancel();
            else panel.touch(down,axis(p.y,320),axis(4100-int(p.x),240));}
    }
    block(micros());
    if(!ready)return;
    if(scan==height&&uint32_t(now-lastFrame)>=50u){frame=tts3::snapshot(panel);scan=0;lastFrame=now;}
    if(scan<height){unsigned count=strip.submit(scan,rows,[&](unsigned y,uint16_t* line){tts3::row(frame,y,line);},lcd);
        if(!count){panel.cancel();invalidate();ready=false;}else scan+=count;}
    delay(1);
}
