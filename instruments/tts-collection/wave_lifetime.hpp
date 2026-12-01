#pragma once
#include <cstddef>
namespace tts_delivery {
// All callbacks run once. Never short-circuit later cleanup after a failure.
// The caller must keep PCM/headers alive for the process and deny reentry.
struct CleanupResult {
    bool reset_ok=true, unprepare_ok=true, close_ok=true;
    bool ok() const {return reset_ok&&unprepare_ok&&close_ok;}
};
template<class Reset,class Unprepare,class Close>
CleanupResult cleanup(std::size_t prepared,Reset reset,Unprepare unprepare,Close close){
    CleanupResult r;
    r.reset_ok=reset();
    for(std::size_t i=0;i<prepared;++i) if(!unprepare(i))r.unprepare_ok=false;
    r.close_ok=close();
    return r;
}
}
