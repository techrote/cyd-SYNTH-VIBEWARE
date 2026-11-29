// TTS-ARTICULATION-002 CYD front-panel engineering profile.
//
// Display, touch and actual portable speech cores are active. The shared
// PLATFORM ClockSink consumer contract is exercised at boot, but no physical
// DAC/timer backend is started here: PLATFORM P26 retains the physical/ISR
// qualification HOLD. No competing timer, DAC, DMA or I2S owner is introduced.
#include <Arduino.h>
#include <SPI.h>
#include <LovyanGFX.hpp>
#include <XPT2046_Touchscreen.h>
#include <clock_sink.hpp>
#include <typed_strip.hpp>
#include "../../platform_consumer.hpp"
#include "../../vocalis/core.hpp"
#include "../../phonogrid/core.hpp"

namespace {
constexpr unsigned width=ttsart::kWidth,height=ttsart::kHeight,rows=4;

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

enum class Mode:std::uint8_t { Vocalis, Phonogrid };

Display lcd;
SPIClass touchBus(VSPI);
XPT2046_Touchscreen digitizer(33);
vocalis::Surface vocal_surface;
phonogrid::Surface grid_surface;
vocalis::Engine vocal_engine;
phonogrid::Engine grid_engine;
ttsart::Phrase phrase=ttsart::parse_text("hello cyd speech");
cyd_platform::ClockSink clock_sink;
ttsart::ClockedBlockProducer<cyd_platform::ClockSink> contract_producer(clock_sink);

Mode mode=Mode::Vocalis;
cyd::platform::TypedStrip<lgfx::rgb565_t,width,height,rows> display_strip{};
std::uint32_t voice_snapshot=0,digital_witness=0;
unsigned playhead=0,scan=height;
std::uint32_t due=0,touch_at=0,frame_at=0;
unsigned fraction=0,button_history=7;
bool button_ready=false,ready=false,contact=false,blocked_contact=false;

vocalis::Control vocal_frame{};
phonogrid::Control grid_control_frame{};
phonogrid::Grid grid_frame{};
std::uint32_t snapshot_frame=0;
unsigned playhead_frame=0;

int raw_axis(int raw,int extent) {
    return (std::clamp(raw,200,3900)-200)*(extent-1)/3700;
}

void cancel_all(){
    vocal_surface.cancel();
    grid_surface.cancel();
    contact=false;blocked_contact=true;
    vocal_engine.reset();grid_engine.reset();
    contract_producer.invalidate();(void)clock_sink.tick();
}

void toggle_mode(){
    cancel_all();
    mode=mode==Mode::Vocalis?Mode::Phonogrid:Mode::Vocalis;
    scan=height;
}

void poll_touch(std::uint32_t now){
    const bool boot=digitalRead(0)==LOW;
    button_history=((button_history<<1)|unsigned(boot))&7u;
    if(button_history==0)button_ready=true;
    if(button_history==7&&button_ready){button_ready=false;toggle_mode();return;}
    if(boot||button_history!=0)return;

    const auto p=digitizer.getPoint();
    const bool down=p.z>=400;
    const bool valid=!down||(p.x>=0&&p.x<=4095&&p.y>=0&&p.y<=4095);
    if(!valid){cancel_all();return;}
    const int x=raw_axis(p.y,width);
    const int y=raw_axis(4100-int(p.x),height);
    if(!down)blocked_contact=false;
    if(down&&blocked_contact)return;
    const bool vp=vocal_surface.c.panic,gp=grid_surface.c.panic,gplay=grid_surface.c.play;
    const auto restart=grid_surface.c.restart_revision;
    if(mode==Mode::Vocalis)vocal_surface.touch(down,x,y);
    else grid_surface.touch(down,x,y);
    if((!vp&&vocal_surface.c.panic)||(!gp&&grid_surface.c.panic)||
       (gplay&&!grid_surface.c.play)||restart!=grid_surface.c.restart_revision){
        contract_producer.invalidate();(void)clock_sink.tick();
    }
    contact=down;
    if(mode==Mode::Vocalis)vocal_surface.tick(now);
}

void digital_block(std::uint32_t now_us){
    const auto late=std::uint32_t(now_us-due);
    if(late>=0x80000000u)return;
    if(late>10667u){cancel_all();due=now_us;fraction=0;}

    if(clock_sink.starved()||(!contract_producer.armed()&&!contract_producer.arm())){
        cancel_all();ready=false;return;
    }
    while(clock_sink.queued()<2*ttsart::kBlock){
        if(!contract_producer.fill([](std::int16_t* out,std::size_t n){
            if(mode==Mode::Vocalis){
                vocal_engine.render(vocal_surface.c,phrase,out,n);
                voice_snapshot=vocal_engine.snapshot();
            }else{
                grid_engine.render(grid_surface.c,grid_surface.grid,out,n);
                voice_snapshot=grid_engine.snapshot();playhead=grid_engine.playhead();
            }
        })){cancel_all();ready=false;return;}
    }
    for(unsigned i=0;i<ttsart::kBlock;++i)digital_witness=digital_witness*33u+clock_sink.tick();
    if(clock_sink.starved()){cancel_all();ready=false;return;}
    due+=5333u;if(++fraction==3){++due;fraction=0;}
}

void begin_frame(std::uint32_t now){
    if(mode==Mode::Vocalis)vocal_frame=vocal_surface.c;
    else {grid_control_frame=grid_surface.c;grid_frame=grid_surface.grid;}
    snapshot_frame=voice_snapshot;playhead_frame=playhead;
    scan=0;frame_at=now;
}

void present(std::uint32_t now){
    if(scan>=height){
        if(std::uint32_t(now-frame_at)<50u)return;
        begin_frame(now);
    }
    const unsigned count=display_strip.submit(scan,rows,[&](unsigned y,std::uint16_t* line){
        if(mode==Mode::Vocalis)vocalis::row(vocal_frame,snapshot_frame,y,line);
        else phonogrid::row(grid_control_frame,grid_frame,playhead_frame,snapshot_frame,y,line);
    },lcd);
    if(!count){cancel_all();ready=false;return;}
    scan+=count;
}

bool contract_probe(){
    if(clock_sink.acknowledged())return false;
    if(clock_sink.tick()!=cyd_platform::ClockSink::midpoint||!clock_sink.acknowledged())return false;
    if(!contract_producer.arm())return false;
    vocalis::Control c{};c.panic=false;c.autoplay=true;c.gate=true;
    vocalis::Engine e;const auto p=ttsart::parse_text("clock sink probe");
    if(!contract_producer.fill([&](std::int16_t* out,std::size_t n){e.render(c,p,out,n);}))return false;
    if(!contract_producer.fill([&](std::int16_t* out,std::size_t n){e.render(c,p,out,n);}))return false;
    unsigned active=0;
    for(unsigned i=0;i<2*ttsart::kBlock;++i)
        if(clock_sink.tick()!=cyd_platform::ClockSink::midpoint)++active;
    contract_producer.invalidate();
    if(clock_sink.tick()!=cyd_platform::ClockSink::midpoint)return false;
    return active>0&&clock_sink.acknowledged();
}
}

void setup(){
    Serial.begin(115200);
    pinMode(0,INPUT_PULLUP);pinMode(21,OUTPUT);digitalWrite(21,LOW);
    if(!lcd.init())return;
    lcd.setRotation(5);if(lcd.width()!=int(width)||lcd.height()!=int(height))return;
    touchBus.begin(25,39,32,33);if(!digitizer.begin(touchBus))return;
    digitizer.setRotation(0);lcd.fillScreen(std::uint16_t(0));digitalWrite(21,HIGH);
    const bool contract_ok=contract_probe();
    vocal_engine.reset();grid_engine.reset();
    due=micros();frame_at=millis()-50u;ready=contract_ok;
    Serial.printf("TTS front-panel ready; PLATFORM ClockSink contract=%s; physical audio backend HOLD; witness=%lu\n",
                  contract_ok?"PASS":"FAIL",static_cast<unsigned long>(digital_witness));
}

void loop(){
    if(!ready){delay(100);return;}
    const auto now=millis();
    if(std::uint32_t(now-touch_at)>=12u){touch_at=now;poll_touch(now);}
    if(mode==Mode::Vocalis)vocal_surface.tick(now);
    digital_block(micros());
    present(now);
    delay(1);
}
