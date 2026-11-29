#pragma once
// WinMM declarations are supplied by the application or the modeled driver test.
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <thread>

namespace cluster::desktop {
inline void emergency(std::atomic<uint32_t>& word,std::atomic<uint32_t>& epoch){
    word.store(0,std::memory_order_release);
    epoch.fetch_add(1,std::memory_order_release);
}

// Process disposition: 0 clean, 1 GUI error, 2 endpoint unavailable,
// 3 audio operation failure, 4 cleanup refusal / quarantined owner.
enum class AudioResult {not_started, clean, no_endpoint, driver_failed, cleanup_failed};
inline int audio_exit_status(bool smoke,int gui_rc,AudioResult result){
    if(!smoke&&result==AudioResult::cleanup_failed)return 4;
    if(gui_rc<0)return 1;
    if(smoke||result==AudioResult::clean)return 0;
    return result==AudioResult::no_endpoint?2:3;
}

template<class Voice,unsigned Rate,class Now>
AudioResult waveout_owner(std::atomic<uint32_t>& word,std::atomic<uint32_t>& stamp,
                   std::atomic<uint32_t>& epoch,std::atomic<bool>& stop,
                   std::atomic<bool>& ok,Now now){
    WAVEFORMATEX fmt{};fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=1;fmt.nSamplesPerSec=Rate;
    fmt.wBitsPerSample=16;fmt.nBlockAlign=2;fmt.nAvgBytesPerSec=Rate*2;
    constexpr unsigned count=4,samples=256;
    // One bounded process-lifetime slot per owner specialization. Never recycle
    // memory if WinMM has not acknowledged release of the prepared buffers.
    static std::atomic<bool> reserved{false};
    static std::array<std::array<int16_t,samples>,count> pcm{};
    static std::array<WAVEHDR,count> headers{};
    if(reserved.exchange(true,std::memory_order_acq_rel))return AudioResult::cleanup_failed;
    pcm={};headers={};
    HWAVEOUT device=nullptr;
    if(waveOutOpen(&device,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){
        reserved.store(false,std::memory_order_release);return AudioResult::no_endpoint;
    }
    unsigned prepared=0;
    for(;prepared<count;++prepared){
        auto& h=headers[prepared];h.lpData=reinterpret_cast<LPSTR>(pcm[prepared].data());
        h.dwBufferLength=DWORD(samples*sizeof(int16_t));
        if(waveOutPrepareHeader(device,&h,sizeof(h))!=MMSYSERR_NOERROR)break;
    }
    auto result=prepared==count?AudioResult::clean:AudioResult::driver_failed;
    Voice voice;
    if(prepared==count){
        ok.store(true);
        bool healthy=true,hard_muted=false,had_signal=false;
        uint32_t seen=0;
        auto stale=[&]{return uint32_t(now()-stamp.load(std::memory_order_acquire))>120u;};
        while(!stop.load()&&healthy){
            const auto requested=epoch.load(std::memory_order_acquire);
            if(requested!=seen||(had_signal&&stale())){
                // Service even when every buffer is owned by the driver.
                if(waveOutReset(device)!=MMSYSERR_NOERROR){result=AudioResult::driver_failed;break;}
                seen=requested;voice=Voice{};hard_muted=true;had_signal=false;
            }
            for(unsigned i=0;i<count;++i){
                if(stop.load()||epoch.load(std::memory_order_acquire)!=seen||(had_signal&&stale()))break;
                auto& h=headers[i];
                if(h.dwFlags&WHDR_INQUEUE)continue;
                const auto control=stale()?0u:word.load(std::memory_order_acquire);
                if(hard_muted&&!control)continue;
                voice.render(control,pcm[i].data(),samples);
                // A panic arriving during render wins before the next submission.
                if(stop.load()||epoch.load(std::memory_order_acquire)!=seen||(control&&stale()))break;
                if(waveOutWrite(device,&h,sizeof(h))!=MMSYSERR_NOERROR){result=AudioResult::driver_failed;healthy=false;break;}
                hard_muted=false;had_signal=had_signal||control!=0;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    }
    ok.store(false);
    // A failed in-service reset never submits more PCM. If cleanup cannot
    // establish ownership return, quarantine this slot until process exit.
    bool released=waveOutReset(device)==MMSYSERR_NOERROR;
    for(unsigned i=0;i<prepared;++i){
        if(waveOutUnprepareHeader(device,&headers[i],sizeof(WAVEHDR))!=MMSYSERR_NOERROR)released=false;
    }
    if(waveOutClose(device)!=MMSYSERR_NOERROR)released=false;
    if(released)reserved.store(false,std::memory_order_release);
    return released?result:AudioResult::cleanup_failed;
}
}
