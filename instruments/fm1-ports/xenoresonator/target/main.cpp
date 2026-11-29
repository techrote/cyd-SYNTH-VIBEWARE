// Digital-only engineering profile: no audio peripheral or amplifier activation.
#include "../exchange.hpp"
#include <Arduino.h>
#include <SPI.h>
#include <LovyanGFX.hpp>
#include <XPT2046_Touchscreen.h>
using namespace portx;
class Display:public lgfx::LGFX_Device{
 lgfx::Bus_SPI bus;lgfx::Panel_ILI9341_2 panel;
 public:Display(){auto b=bus.config();b.spi_host=SPI2_HOST;b.freq_write=40000000;b.freq_read=8000000;b.spi_3wire=false;b.pin_sclk=14;b.pin_mosi=13;b.pin_miso=12;b.pin_dc=2;bus.config(b);panel.setBus(&bus);auto c=panel.config();c.pin_cs=15;c.pin_rst=-1;c.invert=true;c.bus_shared=false;panel.config(c);setPanel(&panel);}
};
static Display lcd;static SPIClass touchSpi(VSPI);static XPT2046_Touchscreen touch(33);
static DigitalSession session;
static bool screen=false;
static std::array<lgfx::rgb565_t,320*4> transfer{};
void setup(){
 Serial.begin(115200);pinMode(21,OUTPUT);digitalWrite(21,LOW);pinMode(0,INPUT_PULLUP);
 if(!lcd.init())return;
 lcd.setRotation(5);if(lcd.width()!=320||lcd.height()!=240)return;
 touchSpi.begin(25,39,32,33);if(!touch.begin(touchSpi))return;
 touch.setRotation(0);lcd.fillScreen(uint16_t(0));digitalWrite(21,HIGH);
 session.begin(micros());screen=true;
}
void loop(){
 if(!screen){delay(100);return;}
 static int row=0;static View v;static uint32_t scanned=0;
 const uint32_t now=millis();
 if(now-scanned>=12){
  scanned=now;auto p=touch.getPoint();const bool d=p.z>=400;
  const bool valid=!d||(p.x>=0&&p.x<=4095&&p.y>=0&&p.y<=4095);
  const int x=std::clamp(int(p.y)-200,0,3700)*319/3700,y=std::clamp(3900-int(p.x),0,3700)*239/3700;
  // Invalid held samples cannot become new musical contacts.
  if(!valid){session.fault=true;session.poll(false,false,0,0);}
  else session.poll(digitalRead(0)==LOW,d,x,y);
 }
 session.service(micros());
 if(row==0)v=session.bus.read();
 for(int j=0;j<4;++j)for(int x=0;x<320;++x)transfer[j*320+x]=pixel(v,x,row+j);
 lcd.pushImage(0,row,320,4,transfer.data());lcd.waitDMA();
 row=(row+4)%240;
 if(row==0){
  lcd.setTextColor(0xffff);lcd.setCursor(2,2);
  lcd.print(session.fault?"DIGITAL FAULT - reboot":session.armed.load()?"DIGITAL ONLY / strike":"DIGITAL ONLY / BOOT");
  const char* labels[]={"Cer","Wood","Alien","Mem","Couple","Panic"};
  for(int i=0;i<6;++i){lcd.setCursor(i*53+2,210);lcd.print(labels[i]);}
  lcd.setCursor(4,226);lcd.print("Strike");lcd.setCursor(137,226);lcd.print("Rake");
 }
 delay(1);
}
