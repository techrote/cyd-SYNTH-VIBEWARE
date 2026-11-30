#pragma once
#include <cstddef>
#include <cstring>

namespace cluster::spatial {
// Single-owner policy: never replay an ordinary command that overlaps a
// staged meter. Continue consuming RX so a later mute is not trapped behind it.
class MeterCommandGate {
    bool overlap_=false,notice_=false;
public:
    enum class Action { normal, mute, reject };
    void observe(bool pending){overlap_=overlap_||pending;}
    Action finish(const char* line,std::size_t size,bool overflow,bool pending){
        observe(pending);
        const bool blocked=overlap_;overlap_=false;
        if(!overflow&&size==12&&std::memcmp(line,"digital mute",12)==0)return Action::mute;
        if(!blocked)return Action::normal;
        notice_=true;return Action::reject;
    }
    bool take_notice(bool pending){
        if(pending||!notice_)return false;
        notice_=false;return true;
    }
};
}
