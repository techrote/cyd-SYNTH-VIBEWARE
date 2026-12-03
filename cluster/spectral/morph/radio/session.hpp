#pragma once
#include "../transport/endpoint.hpp"
namespace morph::radio {
// Kind 3/4, exact protocol v1 + 64-bin capability. Separate monotonic challenge space.
using Hello=std::array<uint8_t,H>;
constexpr uint32_t period=250000, freshness=1000000;
inline Hello hello(unsigned kind,uint32_t epoch,uint32_t challenge) {
    Hello h{}; head(h.data(),kind,epoch,challenge,0); return h;
}
inline bool is_hello(const uint8_t* p,std::size_t n,unsigned kind,uint32_t epoch) {
    return p&&n==H&&header(p,kind,0)&&u32(p+4)==epoch;
}
// Lease-only handshake: no job, reply buffer or scheduler ownership.
struct MasterLease {
    explicit MasterLease(uint32_t e): epoch(e) {}
    const uint32_t epoch;
    uint32_t challenge=0, sent=0, confirmed=0;
    bool enabled=false, pending=false, admitted=false;
    bool ready(uint32_t now) const {return enabled&&admitted&&uint32_t(now-confirmed)<freshness;}
    void expire(uint32_t now) {
        if(admitted&&uint32_t(now-confirmed)>=freshness)admitted=false;
        if(pending&&uint32_t(now-sent)>=period)pending=false;
    }
    void enable(bool on) {
        if(enabled==on)return;
        enabled=on; pending=false; admitted=false;
    }
    template<class Send> void poll(uint32_t now,bool idle,Send&& send) {
        expire(now);
        if(!enabled||!idle||challenge==UINT32_MAX)return;
        if(challenge&&uint32_t(now-sent)<period)return;
        ++challenge; sent=now;
        pending=send(hello(3,epoch,challenge));
    }
    bool receive(const uint8_t* p,std::size_t n,uint32_t now) {
        expire(now);
        if(!enabled||!is_hello(p,n,4,epoch))return false;
        if(!pending||u32(p+8)!=challenge||uint32_t(now-sent)>=period)return false;
        pending=false; admitted=true; confirmed=now;return true;
    }
};
struct Master : MasterLease {
    explicit Master(uint32_t e): MasterLease(e), endpoint(e) {}
    transport::Controller endpoint;
    void enable(bool on) {
        if(enabled==on)return;
        MasterLease::enable(on);
        if(!on) endpoint.lost();
    }
    template<class Send> void poll(uint32_t now,Send&& send) {
        MasterLease::poll(now,endpoint.scheduler.state==State::idle,send);
    }
    bool receive(const uint8_t* p,std::size_t n,uint32_t now) {
        expire(now);
        if(!enabled)return false;
        if(is_hello(p,n,4,epoch))return MasterLease::receive(p,n,now);
        return endpoint.receive(p,n,now);
    }
    template<class Send> bool begin(const Request& q,uint32_t now,Send&& send) {
        expire(now);
        return endpoint.begin(q,now,ready(now),send);
    }
};
struct Node {
    explicit Node(uint32_t e): endpoint(e) {}
    transport::Worker endpoint;
    uint32_t challenge=0, heard=0;
    bool ack=false,admitted=false;
    bool ready(uint32_t now) const {return admitted&&uint32_t(now-heard)<freshness;}
    void expire(uint32_t now) {if(admitted&&uint32_t(now-heard)>=freshness){admitted=false;ack=false;}}
    bool receive(const uint8_t* p,std::size_t n,uint32_t now) {
        expire(now);
        if(is_hello(p,n,3,endpoint.epoch)) {
            const auto c=u32(p+8);
            if(c<challenge)return false;
            if(c>challenge){challenge=c;heard=now;admitted=true;}
            if(!ready(now))return false;
            ack=true;return true;
        }
        if(!ready(now))return false;
        const auto a=endpoint.receive(p,n,now);
        return a!=transport::Admission::rejected&&a!=transport::Admission::busy;
    }
    template<class Send> void step(uint32_t now,Send&& send) {
        expire(now);
        if(!ready(now)){ack=false;endpoint.expire(now);return;}
        if(ack&&send(hello(4,endpoint.epoch,challenge)))ack=false;
        endpoint.step(now,send);
    }
};
} // namespace morph::radio
