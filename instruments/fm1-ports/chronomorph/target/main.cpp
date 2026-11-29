// Digital-only engineering profile. No audio peripheral activation.
// Board configuration facts reviewed from Diviner 7b1b37eec6ac126f334a0b008d91135071ea60fa.
#include "../target_gate.hpp"
#include <Arduino.h>
#include <SPI.h>
#include <LovyanGFX.hpp>
#include <XPT2046_Touchscreen.h>
using namespace chronocyd;
class Display:public lgfx::LGFX_Device {
 lgfx::Bus_SPI bus;lgfx::Panel_ILI9341_2 panel;
 public:Display(){
  auto b=bus.config();b.spi_host=SPI2_HOST;b.freq_write=40000000;b.freq_read=8000000;
  b.spi_3wire=false;b.pin_sclk=14;b.pin_mosi=13;b.pin_miso=12;b.pin_dc=2;
  bus.config(b);panel.setBus(&bus);
  auto c=panel.config();c.pin_cs=15;c.pin_rst=-1;c.invert=true;c.bus_shared=false;
  panel.config(c);setPanel(&panel);
 }
};
static Display lcd;static SPIClass touchBus(VSPI);static XPT2046_Touchscreen touch(33);
static DigitalSession session;static bool ready=false;
static int axis(int n,int extent){return (std::clamp(n,200,3900)-200)*(extent-1)/3700;}
void setup(){
 pinMode(0,INPUT_PULLUP);pinMode(21,OUTPUT);digitalWrite(21,LOW);
 if(!lcd.init())return;
 lcd.setRotation(5);if(lcd.width()!=320||lcd.height()!=240)return;
 touchBus.begin(25,39,32,33);if(!touch.begin(touchBus))return;touch.setRotation(0);
 lcd.fillScreen(uint16_t(0));digitalWrite(21,HIGH);
 session.begin(micros());ready=true;
}
void loop(){
 if(!ready){delay(100);return;}
 static uint32_t inputAt=0,frameAt=0;static unsigned scan=240;static Engine view;
 static uint16_t raw[320];static lgfx::rgb565_t line[320];
 uint32_t now=millis();
 if(now-inputAt>=12){
  auto p=touch.getPoint();now=millis();inputAt=now;const bool down=p.z>=400;
  if(down&&(p.x<0||p.x>4095||p.y<0||p.y>4095))session.latch(now);
  else session.poll(digitalRead(0)==LOW,down,axis(p.y,320),axis(4100-int(p.x),240),now);
 }
 session.service(micros(),now);
 if(scan==240&&now-frameAt>=50){
  view=session.runtime.engine;
  if(!session.gate.armed||session.fault)view.stop();
  scan=0;frameAt=now;
 }
 if(scan<240){
  lcd.startWrite();
  for(unsigned n=0;n<4&&scan<240;++n,++scan){
   row(view,int(scan),raw);for(unsigned x=0;x<320;++x)line[x]=raw[x];
   lcd.pushImage(0,int(scan),320,1,line);lcd.waitDMA();
  }
  lcd.endWrite();
  if(scan==240){
   lcd.setTextColor(0xffff);lcd.setCursor(2,2);
   lcd.print(session.fault?"DIGITAL FAULT - reboot":session.gate.armed?"DIGITAL ONLY / X tempo / Y warp":"DIGITAL ONLY / BOOT");
   const char* labels[]={"I","II","III","IV","Play","Reset","Var","Panic"};
   for(unsigned i=0;i<8;++i){lcd.setCursor(i*40+2,216);lcd.print(labels[i]);}
  }
 }
 delay(1);
}
