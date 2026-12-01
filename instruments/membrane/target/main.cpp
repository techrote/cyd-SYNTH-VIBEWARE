// Classic CYD digital-only engineering profile; no analog audio, DAC, I2S or amp setup.
#include "../board.hpp"
#include <Arduino.h>
#include <SPI.h>
#include <esp_timer.h>
#include <LovyanGFX.hpp>
#include <XPT2046_Touchscreen.h>
namespace {
class MembraneDisplay final:public lgfx::LGFX_Device {
 lgfx::Bus_SPI bus;lgfx::Panel_ILI9341_2 panel;
public:
 MembraneDisplay(){
  auto b=bus.config();b.spi_host=SPI2_HOST;b.freq_write=40000000;b.freq_read=8000000;b.spi_3wire=false;
  b.pin_sclk=14;b.pin_mosi=13;b.pin_miso=12;b.pin_dc=2;bus.config(b);panel.setBus(&bus);
  auto p=panel.config();p.pin_cs=15;p.pin_rst=-1;p.invert=true;p.bus_shared=false;panel.config(p);setPanel(&panel);
 }
};
MembraneDisplay lcd;SPIClass touchSPI(VSPI);XPT2046_Touchscreen touch(33);membrane::Board board;
std::array<lgfx::rgb565_t,membrane::width*4> transfer{};
std::array<uint16_t,membrane::width> row{};
std::array<int16_t,128> pcm{};
volatile uint32_t witness=0;
uint64_t lastTouch=0;bool ready=false;
int axis(int raw,int span){return std::clamp((raw-200)*span/3700,0,span-1);}
void poll(uint64_t now){
 if(now-lastTouch<12000)return;
 lastTouch=now;const auto p=touch.getPoint();const bool down=p.z>=400;
 const bool valid=!down||(p.x>=0&&p.x<=4095&&p.y>=0&&p.y<=4095);
 board.poll(valid,down,axis(p.y,320),axis(4100-int(p.x),240),now);
}
}
void setup(){
 pinMode(21,OUTPUT);digitalWrite(21,LOW);
 if(!lcd.init())return;
 lcd.setRotation(5);if(lcd.width()!=320||lcd.height()!=240)return;
 touchSPI.begin(25,39,32,33);if(!touch.begin(touchSPI))return;
 touch.setRotation(0);lcd.fillScreen(uint16_t(0));digitalWrite(21,HIGH);ready=true;
}
void loop(){
 if(!ready){delay(100);return;}
 poll(esp_timer_get_time());
 if(board.digital(esp_timer_get_time(),pcm.data())){uint32_t h=witness;for(auto v:pcm)h=h*33u+uint16_t(v);witness=h;}
 if(!board.present(esp_timer_get_time(),[]{},[](const membrane::Panel& p,int y,int n){
  for(int j=0;j<n;++j){if(!p.row(y+j,row.data()))return false;for(int x=0;x<320;++x)transfer[j*320+x]=row[x];}
  lcd.pushImage(0,y,320,n,transfer.data());lcd.waitDMA();return true;
 },[](unsigned i){
  if(i<6){lcd.setTextColor(0xffff,0x2104);lcd.setCursor((i*320+5)/6+2,5);lcd.print(membrane::materials[i].name);}
  else {lcd.setTextColor(0xffff,0x7800);lcd.setCursor(4,225);lcd.print("PANIC | LEFT:stretch RIGHT:pin");}
 })){board.panic();ready=false;}
 delay(1);
}
