#include "session.hpp"
#include <cassert>
#include <cstdio>
using namespace morph;
using namespace morph::radio;
int main(){
    Master m(77);Node w(77);Hello h{},a{};unsigned sends=0;
    auto request=[&](uint32_t seq){Request q{};head(q.data(),1,77,seq,20);for(unsigned i=0;i<4;++i){q[20+4*i]=uint8_t(i+1);q[21+4*i]=1;q[23+4*i]=200;}return q;};
    const uint32_t t=0xffffff00u;
    auto q=request(1);assert(!w.receive(q.data(),q.size(),t));
    m.poll(t,[&](const Hello&){++sends;return true;});assert(!sends);
    m.enable(true);m.poll(t,[&](const Hello& v){h=v;return true;});
    assert(!m.ready(t));assert(w.receive(h.data(),h.size(),t));
    w.step(t,[&](const auto& v){if(v.size()==H)std::copy_n(v.begin(),H,a.begin());return true;});
    auto bad=a;put32(bad.data()+4,78);assert(!m.receive(bad.data(),bad.size(),t+10));
    assert(m.receive(a.data(),a.size(),t+20));assert(!m.receive(a.data(),a.size(),t+21));assert(m.ready(t+22));
    assert(m.begin(q,t+30,[&](const Request& v){return w.receive(v.data(),v.size(),t+30);}));
    Reply out{};for(unsigned i=0;i<24;++i)w.step(t+40+i*10,[&](const auto& v){return m.receive(v.data(),v.size(),t+40+i*10);});
    assert(m.endpoint.take(out,t+300)&&m.endpoint.scheduler.remote);
    Job j;assert(j.start(q));while(!j.step()){}assert(out==j.result);
    assert(!m.ready(t+freshness+20));assert(!w.receive(h.data(),h.size(),t+freshness));
    assert(!w.receive(q.data(),q.size(),t+freshness));
    m.poll(t+freshness+30,[&](const Hello& v){h=v;return true;});assert(w.receive(h.data(),h.size(),t+freshness+31));
    w.step(t+freshness+32,[&](const auto& v){return m.receive(v.data(),v.size(),t+freshness+32);});assert(m.ready(t+freshness+33));
    q=request(2);assert(m.begin(q,t+freshness+40,[](const Request&){return false;}));assert(m.endpoint.scheduler.state==State::local);
    for(unsigned i=0;i<24;++i)m.endpoint.step(t+freshness+50+i*10);
    assert(m.endpoint.take(out,t+freshness+400)&&!m.endpoint.scheduler.remote);assert(j.start(q));while(!j.step()){}assert(out==j.result);
    q=request(3);assert(m.begin(q,t+freshness+500,[](const Request&){return true;}));m.enable(false);assert(m.endpoint.scheduler.state==State::local);
    for(unsigned i=0;i<24;++i)m.endpoint.step(t+freshness+510+i*10);
    assert(m.endpoint.take(out,t+freshness+800));assert(j.start(q));while(!j.step()){}assert(out==j.result);
    std::printf("PASS capability, epoch, duplicate, expiry, wrap, rejoin, refused-send, local-mode exact; master=%zu node=%zu\n",sizeof(m),sizeof(w));
}
