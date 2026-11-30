#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace cluster::spatial {
// Single-owner snapshot formatter and cooperative UART drain. No allocation,
// no flush, no writes beyond the reported TX capacity. A short write retries
// only the unsent suffix. A truncated snapshot is never published.
class MeterTx {
    std::array<char,1152> data_{};
    std::size_t used_=0,sent_=0;
    bool building_=false,valid_=false;
public:
    bool pending()const{return !building_&&sent_<used_;}
    bool begin(){
        if(building_||pending())return false;
        used_=sent_=0;building_=valid_=true;return true;
    }
    template<class... Args> void append(const char* fmt,Args... args){
        if(!building_||!valid_)return;
        const int n=std::snprintf(data_.data()+used_,data_.size()-used_,fmt,args...);
        if(n<0||std::size_t(n)>=data_.size()-used_){valid_=false;return;}
        used_+=std::size_t(n);
    }
    bool commit(){
        if(!building_)return false;
        building_=false;
        if(!valid_)used_=0;
        return pending();
    }
    template<class Port> std::size_t pump(Port& port){
        if(!pending())return 0;
        const int available=port.availableForWrite();
        if(available<=0)return 0;
        const auto n=std::min({used_-sent_,std::size_t(available),std::size_t(64)});
        const auto written=port.write(reinterpret_cast<const uint8_t*>(data_.data()+sent_),n);
        const auto accepted=std::min(n,std::size_t(written));
        sent_+=accepted;return accepted;
    }
};
}
