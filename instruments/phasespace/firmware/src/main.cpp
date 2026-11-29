// Digital-only engineering adapter; board facts reviewed from Diviner and HYBRID.
#include "../../digital_session.hpp"
#include <Arduino.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include <LovyanGFX.hpp>
using namespace phase;
class Display:public lgfx::LGFX_Device{
    lgfx::Bus_SPI bus_;lgfx::Panel_ILI9341_2 panel_;
public:
    Display(){
        auto b=bus_.config();b.spi_host=SPI2_HOST;b.freq_write=40000000;b.freq_read=8000000;
        b.spi_3wire=false;b.pin_sclk=14;b.pin_mosi=13;b.pin_miso=12;b.pin_dc=2;
        bus_.config(b);panel_.setBus(&bus_);
        auto p=panel_.config();p.pin_cs=15;p.pin_rst=-1;p.invert=true;p.bus_shared=false;
        panel_.config(p);setPanel(&panel_);
    }
};
static Display display;static SPIClass touchBus(VSPI);static XPT2046_Touchscreen touch(33);
static DigitalSession session;static Trace frame;static Control frameControl;
static bool ready=false;static uint32_t inputAt=0,frameAt=0;static unsigned scan=height;
static std::array<uint16_t,width> row{};
static std::array<lgfx::rgb565_t,width> line{};
static int axis(int n,int extent){return (std::clamp(n,200,3900)-200)*(extent-1)/3700;}
void setup(){
    Serial.begin(115200);pinMode(0,INPUT_PULLUP);pinMode(21,OUTPUT);digitalWrite(21,LOW);
    if(!display.init())return;
    display.setRotation(5);if(display.width()!=320||display.height()!=240)return;
    touchBus.begin(25,39,32,33);if(!touch.begin(touchBus))return;touch.setRotation(0);
    display.fillScreen(uint16_t(0));digitalWrite(21,HIGH);
    session.begin(micros());ready=true;
    Serial.println("PHASESPACE DIGITAL ONLY; a=arm, m=mute, s=status. Physical HOLD.");
}
void loop(){
    if(!ready){delay(100);return;}
    session.service(micros());
    if(digitalRead(0)==LOW)session.disarm();
    if(Serial.available()){
        int c=Serial.read();
        if(c=='a'&&digitalRead(0)==HIGH)session.arm();
        if(c=='m')session.disarm();
        if(c=='s'&&Serial.availableForWrite()>=64)Serial.printf("digital peak=%u armed=%u fault=%u\n",session.peak,unsigned(session.armed),unsigned(session.fault));
    }
    uint32_t now=millis();
    if(uint32_t(now-inputAt)>=12){
        auto p=touch.getPoint();inputAt=millis();session.service(micros());
        const bool down=p.z>=400;
        if(down&&(p.x<0||p.x>4095||p.y<0||p.y>4095))session.latch();
        else session.poll(down,axis(p.y,320),axis(4100-int(p.x),240),inputAt);
    }
    if(scan==height&&uint32_t(now-frameAt)>=50){
        frame=session.trace;frameControl=session.surface.c;frameControl.panic|=!session.armed;
        scan=0;frameAt=now;
    }
    if(scan<height){
        display.startWrite();
        for(unsigned n=0;n<4&&scan<height;++n,++scan){
            frame.row(frameControl,scan,row.data());
            for(unsigned x=0;x<width;++x)line[x]=row[x];
            display.pushImage(0,int(scan),int(width),1,line.data());display.waitDMA();
        }
        display.endWrite();
        if(scan==height){
            display.setTextColor(0xffff);display.setCursor(2,232);
            display.print(session.fault?"DIGITAL FAULT":session.armed?"DIGITAL ONLY":"DIGITAL / ARM");display.waitDMA();
        }
    }
    session.service(micros());delay(1);
}
