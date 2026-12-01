// Classic-CYD digital-only engineering profile: no DAC/I2S/amp setup, no install approval.
#include "../session.hpp"
#include <Arduino.h>
#include <SPI.h>
#include <esp_timer.h>
#include <LovyanGFX.hpp>
#include <XPT2046_Touchscreen.h>
namespace {
class Display final:public lgfx::LGFX_Device {
 lgfx::Bus_SPI bus_;lgfx::Panel_ILI9341_2 panel_;
public:
 Display(){
  auto bus=bus_.config();bus.spi_host=SPI2_HOST;bus.freq_write=40000000;bus.freq_read=8000000;bus.spi_3wire=false;
  bus.pin_sclk=14;bus.pin_mosi=13;bus.pin_miso=12;bus.pin_dc=2;bus_.config(bus);panel_.setBus(&bus_);
  auto panel=panel_.config();panel.pin_cs=15;panel.pin_rst=-1;panel.invert=true;panel.bus_shared=false;panel_.config(panel);setPanel(&panel_);
 }
};
Display lcd;SPIClass touchSPI(VSPI);XPT2046_Touchscreen touch(33);morphogen::Session session;
morphogen::Panel panel;morphogen::Snapshot snapshot;
std::array<lgfx::rgb565_t,320*4> strip{};std::array<uint16_t,320> row{};
std::atomic<uint32_t> pcmWitness{0},lateBlocks{0};
uint64_t lastTouch=0,frameAt=0;uint32_t serial=0;int scan=240;bool ready=false;
int axis(int raw,int span){return std::clamp((raw-200)*span/3700,0,span-1);}
void digital(void*){
 std::array<int16_t,128> pcm{};uint64_t due=esp_timer_get_time();unsigned fraction=0;
 for(;;){
  const uint64_t now=esp_timer_get_time();
  if(now<due){vTaskDelay(1);continue;}
  if(now-due>10667){session.panic();lateBlocks.fetch_add(1,std::memory_order_relaxed);due=now;fraction=0;}
  session.audio(pcm.data(),pcm.size());uint32_t hash=pcmWitness.load(std::memory_order_relaxed);
  for(auto x:pcm)hash=hash*33u+uint16_t(x);
  pcmWitness.store(hash,std::memory_order_relaxed);due+=5333;if(++fraction==3){++due;fraction=0;}
  vTaskDelay(1); // Yield even if digital synthesis exceeds its provisional budget.
 }
}
}
void setup(){
 pinMode(21,OUTPUT);digitalWrite(21,LOW);
 if(!lcd.init())return;
 lcd.setRotation(5);if(lcd.width()!=320||lcd.height()!=240)return;
 touchSPI.begin(25,39,32,33);if(!touch.begin(touchSPI))return;touch.setRotation(0);
 if(xTaskCreatePinnedToCore(digital,"morphogen-pcm",6144,nullptr,4,nullptr,0)!=pdPASS)return;
 lcd.fillScreen(uint16_t(0));digitalWrite(21,HIGH);ready=true;
}
void loop(){
 if(!ready){delay(100);return;}
 const uint64_t now=esp_timer_get_time();
 if(now-lastTouch>=12000){lastTouch=now;const auto p=touch.getPoint();const bool down=p.z>=400;
  const bool valid=!down||(p.x>=0&&p.x<=4095&&p.y>=0&&p.y<=4095);session.touch(valid,down,axis(p.y,320),axis(4100-int(p.x),240));}
 if(scan==240&&now-frameAt>=66667){session.snapshot(snapshot,serial);panel.capture(snapshot);scan=0;frameAt=now;}
 if(scan<240){
  for(int j=0;j<4;++j){if(!panel.row(scan+j,row.data())){session.panic();ready=false;return;}for(int x=0;x<320;++x)strip[j*320+x]=row[x];}
  lcd.pushImage(0,scan,320,4,strip.data());lcd.waitDMA();scan+=4;
  if(scan==240){lcd.setTextColor(0xffff,0x2104);lcd.setCursor(3,225);lcd.print("SEED       ERASE      PROBE      STOP");}
 }
 delay(1);
}
