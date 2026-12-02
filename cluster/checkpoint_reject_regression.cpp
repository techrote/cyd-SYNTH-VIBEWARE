#include "checkpoint.hpp"
#include <cassert>
#include <iostream>
using namespace cluster::spatial;
namespace c=checkpoint;
int main(){
    ReactionField source;assert(source.advance());ReactionField::Checkpoint state{};assert(source.export_checkpoint(state));c::Prepared prep(state);
    for(uint32_t now:{0u,UINT32_MAX-100u}){
        c::Receiver r(7);ReactionField restored;
        auto send=[&](uint32_t seq,size_t index){auto p=prep.packet(7,seq,index);return r.accept(p.data(),p.size(),now);};
        assert(send(2,0));assert(!send(2,0));assert(!send(1,1));
        auto bad=prep.packet(7,9,0);bad.back()^=1;assert(!r.accept(bad.data(),bad.size(),now));assert(r.sequence()==2);
        auto wrong=prep.packet(7,2,1);wrong[16]^=1;c::put(wrong.data()+20,c::hash(wrong.data()+c::prefix,c::payload,c::hash(wrong.data(),20)));
        assert(!r.accept(wrong.data(),wrong.size(),now));assert(r.sequence()==2);
        for(size_t i=1;i<c::parts;++i){assert(send(2,i));assert(!send(2,i));}
        assert(r.ready());assert(r.restore(restored,2));assert(!r.ready());assert(!send(2,0));ReactionField::Checkpoint result{};assert(restored.export_checkpoint(result)&&result==state);
        assert(send(3,0));now+=199;assert(!send(3,0));now+=1;assert(!send(3,1));assert(!r.ready());assert(send(4,0));r.suspend();assert(!send(4,1));assert(send(5,0));
        r.suspend();assert(!send(5,0));
        for(size_t i=0;i<c::parts;++i){auto p=c::encode_hashed(7,6,state,i,123);assert(r.accept(p.data(),p.size(),now)==(i+1<c::parts));}
        assert(!r.ready());assert(!send(6,0));assert(send(7,0));
    }
    std::cout<<"checkpoint early rejection, integrity, expiry and wrap PASS\n";
}
