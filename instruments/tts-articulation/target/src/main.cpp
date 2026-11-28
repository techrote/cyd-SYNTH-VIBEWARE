// Compile-only target probe for the portable TTS cores.
// Deliberately owns no timer, DAC, I2S peripheral, display or touch bus.
// Target audio integration is pinned to the shared PLATFORM sample-clock work.
#include <Arduino.h>
#include "../../vocalis/core.hpp"
#include "../../phonogrid/core.hpp"

static vocalis::Engine vocal;
static phonogrid::Engine grid_engine;
static vocalis::Control vc;
static phonogrid::Control gc;
static phonogrid::Grid grid = phonogrid::factory_grid();
static ttsart::Phrase phrase = ttsart::parse_text("cyd speech probe");
static std::array<std::int16_t,ttsart::kBlock> block{};

void setup() {
    Serial.begin(115200);
    vc.panic=false;vc.autoplay=true;vc.gate=true;
    gc.panic=false;gc.play=true;
    std::int32_t checksum=0;
    vocal.render(vc,phrase,block.data(),block.size());
    for(auto v:block)checksum+=v;
    grid_engine.render(gc,grid,block.data(),block.size());
    for(auto v:block)checksum+=v;
    Serial.printf("TTS core compile probe; checksum=%ld vocal=%u grid=%u. No audio peripheral armed.\n",
                  long(checksum),unsigned(sizeof(vocal)),unsigned(sizeof(grid_engine)));
}

void loop() { delay(1000); }
