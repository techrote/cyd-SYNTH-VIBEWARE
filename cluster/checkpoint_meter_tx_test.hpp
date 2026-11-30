#pragma once
#include "checkpoint_meter_tx.hpp"
#include <string>

// Fake capacity-limited UART: no timing or physical serial claims.
template<class Check> void checkpoint_meter_tx_test(Check check){
    using cluster::spatial::MeterTx;
    struct Port {
        int capacity=0;
        std::size_t limit=0,calls=0,largest=0;
        std::string bytes;
        int availableForWrite()const{return capacity;}
        std::size_t write(const uint8_t* p,std::size_t n){
            ++calls;largest=std::max(largest,n);
            const auto k=std::min(n,limit);
            bytes.append(reinterpret_cast<const char*>(p),k);return k;
        }
    } port;
    MeterTx tx;
    const std::string row(300,'x');
    const std::string expected=row+"\n"+row+"\n"+row+"\n";
    check(tx.begin(),"meter begin");
    for(unsigned i=0;i<3;++i)tx.append("%s\n",row.c_str());
    check(!tx.pending()&&tx.pump(port)==0,"meter not visible before commit");
    check(tx.commit()&&tx.pending()&&!tx.begin(),"meter immutable while pending");
    check(tx.pump(port)==0&&port.calls==0,"meter zero capacity");
    port.capacity=-1;
    check(tx.pump(port)==0&&port.calls==0,"meter negative capacity");
    port.capacity=7;port.limit=0;
    check(tx.pump(port)==0&&port.largest==7,"meter zero accepted write");
    port.limit=3;
    check(tx.pump(port)==3&&port.bytes==expected.substr(0,3),"meter short write");
    port.capacity=200;port.limit=64;
    for(unsigned i=0;i<20&&tx.pending();++i)tx.pump(port);
    check(!tx.pending()&&port.bytes==expected&&port.largest==64,"meter exact bounded drain");
    check(tx.begin(),"meter reuse");
    tx.append("%s",std::string(1152,'z').c_str());
    check(!tx.commit()&&!tx.pending()&&tx.pump(port)==0,"meter rejects truncation");
    check(tx.begin(),"meter reuse after truncation");
    tx.append("%u\n",42u);
    check(tx.commit()&&tx.pump(port)==3&&port.bytes==expected+"42\n","meter clean next snapshot");
}
