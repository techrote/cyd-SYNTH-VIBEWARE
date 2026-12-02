// Opt-in serial-only radio spectral experiment; no audio, display or automatic radio start.
#include "../session.hpp"
#include "../../../../pairing.hpp"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <atomic>
#include <optional>
#include <cstring>
using namespace morph;
namespace {
constexpr uint8_t channel=6;
constexpr unsigned depth=4;
struct Frame {uint16_t size;uint8_t bytes[Reply{}.size()];};
StaticQueue_t storage;
alignas(Frame) uint8_t queue_bytes[depth*sizeof(Frame)];
QueueHandle_t queue=nullptr;
std::array<uint8_t,6> own{},peer{};
std::atomic<uint32_t> tx_busy{0},tx_failed{0},rx_dropped{0},rx_rejected{0};
bool paired=false,attempted=false;
#if MORPH_MASTER
std::optional<radio::Master> master{std::in_place,1u};
uint32_t sequence=0,remaining=0,index=0,last_job=0,remote_count=0,local_count=0,expired_count=0;
Request active{};
#else
std::optional<radio::Node> node;
#endif
char line[96]{};unsigned used=0;bool overflow=false;
void received(const uint8_t* mac,const uint8_t* bytes,int n){
    if(!mac||!bytes||std::memcmp(mac,peer.data(),peer.size())||(n!=int(H)&&n!=int(Request{}.size())&&n!=int(Reply{}.size()))){++rx_rejected;return;}
    Frame f{};f.size=uint16_t(n);std::memcpy(f.bytes,bytes,f.size);
    if(xQueueSend(queue,&f,0)!=pdTRUE)++rx_dropped;
}
void sent(const uint8_t* mac,esp_now_send_status_t status){
    if(!mac||std::memcmp(mac,peer.data(),peer.size()))return;
    if(status!=ESP_NOW_SEND_SUCCESS)++tx_failed;
    // MAC completion is not application admission. Never cancel a newer job on a delayed callback.
    tx_busy.store(0,std::memory_order_release);
}
struct Send {
    template<class Packet> bool operator()(const Packet& p) const {
        if(!paired)return false;
        uint32_t expected=0;
        if(!tx_busy.compare_exchange_strong(expected,1,std::memory_order_acq_rel))return false;
        if(esp_now_send(peer.data(),p.data(),p.size())!=ESP_OK){++tx_failed;tx_busy.store(0,std::memory_order_release);return false;}
        return true;
    }
};
bool provision(const cluster::Pairing& p){
    if(attempted||!queue||p.peer==own)return false;
#if MORPH_MASTER
    if(master->endpoint.scheduler.state!=State::idle||remaining)return false;
#endif
    attempted=true;peer=p.peer;
    WiFi.persistent(false);WiFi.setAutoReconnect(false);
    bool ok=WiFi.mode(WIFI_STA),initialized=false;
    if(ok){WiFi.disconnect(false,false);ok=esp_wifi_set_channel(channel,WIFI_SECOND_CHAN_NONE)==ESP_OK;}
    if(ok){initialized=esp_now_init()==ESP_OK;ok=initialized;}
    if(ok)ok=esp_now_set_pmk(p.pmk.data())==ESP_OK;
    if(ok){esp_now_peer_info_t info{};std::memcpy(info.peer_addr,p.peer.data(),6);std::memcpy(info.lmk,p.lmk.data(),16);info.channel=channel;info.ifidx=WIFI_IF_STA;info.encrypt=true;ok=esp_now_add_peer(&info)==ESP_OK;cluster::wipe(&info,sizeof(info));}
    if(ok)ok=esp_now_register_send_cb(sent)==ESP_OK;
    if(ok)ok=esp_now_register_recv_cb(received)==ESP_OK;
    if(!ok){if(initialized)esp_now_deinit();WiFi.mode(WIFI_OFF);return false;}
#if MORPH_MASTER
    master.emplace(p.epoch);sequence=0;
#else
    node.emplace(p.epoch);
#endif
    paired=true;return true;
}
void status(){
    Serial.printf("paired=%u tx_busy=%lu tx_fail=%lu rx_drop=%lu rx_reject=%lu heap=%u min_heap=%u\n",unsigned(paired),(unsigned long)tx_busy.load(),(unsigned long)tx_failed.load(),(unsigned long)rx_dropped.load(),(unsigned long)rx_rejected.load(),unsigned(ESP.getFreeHeap()),unsigned(ESP.getMinFreeHeap()));
#if MORPH_MASTER
    Serial.printf("ready=%u enabled=%u remaining=%lu remote=%lu local=%lu expired=%lu\n",unsigned(master->ready(micros())),unsigned(master->enabled),(unsigned long)remaining,(unsigned long)remote_count,(unsigned long)local_count,(unsigned long)expired_count);
#else
    Serial.printf("ready=%u last=%lu\n",unsigned(node&&node->ready(micros())),(unsigned long)(node?node->endpoint.last:0));
#endif
}
void command(){
    if(used>=5&&std::memcmp(line,"pair ",5)==0){cluster::Pairing p{};const bool ok=cluster::parse_pairing(line,used,p)&&provision(p);cluster::wipe(&p,sizeof(p));Serial.println(ok?"pair configured; master remains local until remote command":"pair rejected; reboot if initialization attempted");return;}
    if(!std::strcmp(line,"status")){status();return;}
#if MORPH_MASTER
    if(!std::strcmp(line,"local")){master->enable(false);return;}
    if(!std::strcmp(line,"remote")){master->enable(paired);Serial.println(paired?"remote requested; waiting for capability agreement":"pair first");return;}
    if(!std::strcmp(line,"stop")){remaining=0;return;}
    if(!std::strcmp(line,"run")&&!remaining&&master->endpoint.scheduler.state==State::idle&&sequence<=UINT32_MAX-120){remaining=120;index=0;last_job=micros()-50000u;remote_count=local_count=expired_count=0;return;}
#endif
    Serial.println("unknown or busy command");
}
void serial_poll(){for(unsigned i=0;i<64&&Serial.available()>0;++i){int c=Serial.read();if(c=='\n'){if(!overflow){line[used]=0;command();}else Serial.println("line too long");cluster::wipe(line,sizeof(line));used=0;overflow=false;}else if(c!='\r'){if(c<32||c>126||used>=sizeof(line)-1)overflow=true;else if(!overflow)line[used++]=char(c);}}}
#if MORPH_MASTER
void master_step(){
    auto& e=master->endpoint;const auto now=micros();
    e.step(now);const bool was_ready=e.scheduler.state==State::ready;Reply out{};
    if(e.take(out,now)){
        const auto elapsed=now-e.scheduler.began;const bool remote=e.scheduler.remote;
        const auto start=micros();Job oracle;oracle.start(active);while(!oracle.step()){}const auto compute=micros()-start;
        uint32_t digest=2166136261u;for(unsigned i=H;i<out.size();++i){digest^=out[i];digest*=16777619u;}
        if(remote)++remote_count;else ++local_count;
        Serial.printf("frame=%lu seq=%lu mode=%s elapsed_us=%lu verify_us=%lu match=%u spectrum=%08lx\n",(unsigned long)index,(unsigned long)sequence,remote?"remote":"local",(unsigned long)elapsed,(unsigned long)compute,unsigned(out==oracle.result),(unsigned long)digest);
        if(out!=oracle.result){remaining=0;master->enable(false);Serial.println("MISMATCH stopped");}
    }else if(e.scheduler.clear_expired()){++expired_count;Serial.println("expired frame");}
    else if(was_ready){++expired_count;Serial.println("stale ready frame");}
    master->poll(micros(),Send{});
    const auto tick=micros();
    if(remaining&&e.scheduler.state==State::idle&&uint32_t(tick-last_job)>=50000u){
        last_job=tick;++index;++sequence;--remaining;active={};head(active.data(),1,e.scheduler.epoch,sequence,20);
        for(unsigned i=0;i<4;++i){active[16+i]=uint8_t(index*(i+3));active[20+i*4]=uint8_t(4+i*3+index/40);active[21+i*4]=uint8_t(1+i);active[22+i*4]=uint8_t((index%40)*64/39);active[23+i*4]=uint8_t(240-i*30);}
        if(!master->begin(active,tick,Send{})){remaining=0;Serial.println("begin rejected");}
    }
}
#endif
} // namespace
void setup(){
    Serial.begin(115200);queue=xQueueCreateStatic(depth,sizeof(Frame),queue_bytes,&storage);
    if(esp_read_mac(own.data(),ESP_MAC_WIFI_STA)!=ESP_OK)attempted=true;
    Serial.printf("morph role=%s mac=%02x%02x%02x%02x%02x%02x channel=%u; application radio inactive\n",MORPH_MASTER?"master":"worker",unsigned(own[0]),unsigned(own[1]),unsigned(own[2]),unsigned(own[3]),unsigned(own[4]),unsigned(own[5]),unsigned(channel));
    Serial.println("pair <peer-mac12> <epoch8> <pmk32> <lmk32>; status; master: local remote run stop");
}
void loop(){
    serial_poll();
    for(unsigned i=0;i<depth;++i){Frame f{};if(!queue||xQueueReceive(queue,&f,0)!=pdTRUE)break;
#if MORPH_MASTER
        if(!master->receive(f.bytes,f.size,micros()))++rx_rejected;
#else
        if(!node||!node->receive(f.bytes,f.size,micros()))++rx_rejected;
#endif
    }
#if MORPH_MASTER
    master_step();if(master->endpoint.scheduler.state==State::idle)delay(1);else yield();
#else
    if(node)node->step(micros(),Send{});if(node&&node->endpoint.active)yield();else delay(1);
#endif
}
