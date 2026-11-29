// Digital-only engineering profiles; historical DMA/timer candidates remain at M4.
// Board facts reviewed at Diviner 7b1b37eec6ac126f334a0b008d91135071ea60fa.
#include "../target_gate.hpp"
#include <Arduino.h>
#include <SPI.h>
#include <LovyanGFX.hpp>
#include <XPT2046_Touchscreen.h>
using namespace ecophon;
namespace {
constexpr unsigned strip=4;
class Screen final : public lgfx::LGFX_Device {
    lgfx::Bus_SPI bus;
    lgfx::Panel_ILI9341_2 panel;
public:
    Screen(){
        auto b=bus.config();
        b.spi_host=SPI2_HOST; b.freq_write=40000000; b.freq_read=8000000;
        b.spi_3wire=false; b.pin_sclk=14; b.pin_mosi=13; b.pin_miso=12; b.pin_dc=2;
        bus.config(b);panel.setBus(&bus);
        auto p=panel.config();p.pin_cs=15;p.pin_rst=-1;p.invert=true;p.bus_shared=false;
        panel.config(p);setPanel(&panel);
    }
};
Screen lcd;
SPIClass touchBus(VSPI);
XPT2046_Touchscreen touch(33);
DigitalSession session;
bool ready=false;
void present(uint32_t now){
    static uint32_t frameAt=0;
    static unsigned scan=240;
    static Engine frame=[](){Engine e;e.reset(0,42);e.panic();return e;}();
    static std::array<uint16_t,320> raw{};
    static std::array<lgfx::rgb565_t,320*strip> transfer{};
    if(scan==240&&uint32_t(now-frameAt)>=50){
        frame=session.runtime.engine;
        if(!session.gate.armed||session.fault)frame.panic();
        scan=0;frameAt=now;
    }
    if(scan==240)return;
    unsigned count=std::min(strip,240-scan);
    for(unsigned i=0;i<count;++i){
        row(frame,scan+i,raw.data());
        for(unsigned x=0;x<320;++x)transfer[i*320+x]=raw[x];
    }
    lcd.pushImage(0,int(scan),320,int(count),transfer.data());
    lcd.waitDMA();
    scan+=count;
    if(scan==240){
        lcd.setTextColor(0xffff);
        const char* scenes[]={"Mutualism","Scarcity","Bloom","Frozen"};
        const char* memories[]={"Capture A","Capture B","Recall A","Recall B"};
        for(int i=0;i<4;++i){
            lcd.setCursor(i*80+2,8);lcd.print(scenes[i]);
            lcd.setCursor(i*80+2,199);lcd.print(memories[i]);
        }
        lcd.setCursor(4,88);lcd.print("Sharing");
        lcd.setCursor(4,114);lcd.print("Pressure up / Fertility right");
        lcd.setCursor(4,224);
        lcd.print(session.fault?"DIGITAL FAULT - reboot":!session.gate.armed?"DIGITAL ONLY / BOOT":frame.muted?"DIGITAL / select scene":frame.frozen?"DIGITAL / resume ecology":"DIGITAL / freeze ecology");
        lcd.setCursor(283,224);lcd.print("Panic");
    }
}
}
void setup(){
    pinMode(0,INPUT_PULLUP);
    pinMode(21,OUTPUT);digitalWrite(21,LOW);
    if(!lcd.init())return;
    lcd.setRotation(5);
    if(lcd.width()!=320||lcd.height()!=240)return;
    touchBus.begin(25,39,32,33);
    if(!touch.begin(touchBus))return;
    touch.setRotation(0);
    lcd.fillScreen(uint16_t(0));digitalWrite(21,HIGH);
    session.begin(micros());ready=true;
}
void loop(){
    if(!ready){delay(100);return;}
    static uint32_t touchAt=0;
    uint32_t now=millis();
    if(uint32_t(now-touchAt)>=12){
        auto p=touch.getPoint();now=millis();touchAt=now;
        const bool down=p.z>=400;
        if(down&&(p.x<0||p.x>4095||p.y<0||p.y>4095))session.latch(now);
        else session.poll(digitalRead(0)==LOW,down,touchAxis(p.y,320),touchAxis(4100-int(p.x),240),now);
    }
    session.service(micros(),now);
    present(now);
    delay(1);
}
