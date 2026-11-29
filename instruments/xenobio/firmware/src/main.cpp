// XENOBIO original local adapter. Pin/profile facts from reviewed Diviner
// 7b1b37e and in-repo CHRONOGRID c0a866a; no external app code adopted.
#include "../../digital_session.hpp"
#include "../../boot_arm.hpp"
#include "../../labeled.hpp"
#include <Arduino.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include <LovyanGFX.hpp>
using namespace xenobio;
namespace {
constexpr unsigned strip=4;
class LCD : public lgfx::LGFX_Device {
    lgfx::Bus_SPI spi_;
    lgfx::Panel_ILI9341_2 panel_;
public:
    LCD() {
        auto s=spi_.config();
        s.spi_host=SPI2_HOST; s.freq_write=40000000; s.freq_read=8000000;
        s.spi_3wire=false; s.pin_sclk=14; s.pin_mosi=13; s.pin_miso=12; s.pin_dc=2;
        spi_.config(s); panel_.setBus(&spi_);
        auto p=panel_.config(); p.pin_cs=15; p.pin_rst=-1; p.invert=true; p.bus_shared=false;
        panel_.config(p); setPanel(&panel_);
    }
};
LCD lcd;
SPIClass touchSpi(VSPI);
XPT2046_Touchscreen touch(33);
DigitalSession session;
BootArm bootArm;
bool lcdReady=false;
unsigned row=240;
uint32_t touchAt=0, frameAt=0;
Engine frame;
bool frameArmed=false, frameFault=false;
std::array<uint16_t,320> pixels{};
std::array<lgfx::rgb565_t,320*strip> transfer{};

void presentStrip(uint32_t now) {
    if(row==240 && uint32_t(now-frameAt)>=50) {
        frame=session.snapshot(); frameArmed=session.armed();
        frameFault=session.fault(); row=0; frameAt=now;
    }
    if(row==240) return;
    const unsigned count=std::min(strip,240-row);
    for(unsigned dy=0;dy<count;++dy) {
        const int y=int(row+dy);
        target_status_row(frame,frameArmed,frameFault,y,pixels.data());
        if(y>=210 && y<220){std::fill_n(pixels.data(),320,uint16_t(0));text_row(y,210,0,320,"DIGITAL ONLY",pixels.data());}
        for(unsigned x=0;x<320;++x) transfer[dy*320+x]=pixels[x];
    }
    lcd.pushImage(0,int(row),320,int(count),transfer.data());
    lcd.waitDMA(); // no buffer mutation before the driver finishes consuming it
    row+=count;
}
}
void setup() {
    Serial.begin(115200);
    pinMode(0,INPUT_PULLUP); pinMode(21,OUTPUT); digitalWrite(21,LOW);
    lcdReady=lcd.init();
    if(lcdReady) {
        lcd.setRotation(5); lcdReady=lcd.width()==320 && lcd.height()==240;
    }
    if(lcdReady) {
        touchSpi.begin(25,39,32,33); touch.begin(touchSpi); touch.setRotation(0);
        lcd.fillScreen(uint16_t(0)); digitalWrite(21,HIGH);
    }
    Serial.println("XENOBIO DIGITAL ONLY, physical HOLD. Hold BOOT 800ms then release to arm; BOOT disarms. a=arm, m=mute.");
    session.begin(micros());
}
void loop() {
    session.service(micros());
    uint32_t now=millis();
    const auto action=bootArm.poll(now,digitalRead(0)==LOW,session.armed(),
        lcdReady && !session.fault());
    if(action==BootAction::Disarm) session.disarm();
    auto arm=[&]{
        if(lcdReady && digitalRead(0)==HIGH && !session.fault()) session.arm();
    };
    if(action==BootAction::Arm) arm();
    if(Serial.available()) {
        int cmd=Serial.read();
        if(cmd=='m') { bootArm.reset(); session.disarm(); }
        if(cmd=='a') { bootArm.reset(); arm(); }
    }
    if(digitalRead(0)==LOW || session.fault()) session.disarm();
    now=millis();
    if(lcdReady && uint32_t(now-touchAt)>=12) {
        auto p=touch.getPoint();
        touchAt=millis();
        session.poll(p.z>=400,touch_axis(p.y,320),touch_axis(4100-int(p.x),240));
    }
    session.service(micros());
    if(lcdReady) presentStrip(now);
    session.service(micros());
    delay(1);
}
