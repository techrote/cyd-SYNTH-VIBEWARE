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

template<class Voice,unsigned Rate,class Now>
void waveout_owner(std::atomic<uint32_t>& word,std::atomic<uint32_t>& stamp,
                   std::atomic<uint32_t>& epoch,std::atomic<bool>& stop,
                   std::atomic<bool>& ok,Now now){
    WAVEFORMATEX fmt{};fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=1;fmt.nSamplesPerSec=Rate;
    fmt.wBitsPerSample=16;fmt.nBlockAlign=2;fmt.nAvgBytesPerSec=Rate*2;
    HWAVEOUT device=nullptr;
    if(waveOutOpen(&device,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR)return;
    constexpr unsigned count=4,samples=256;
    std::array<std::array<int16_t,samples>,count> pcm{};
    std::array<WAVEHDR,count> headers{};
    unsigned prepared=0;
    for(;prepared<count;++prepared){
        auto& h=headers[prepared];h.lpData=reinterpret_cast<LPSTR>(pcm[prepared].data());
        h.dwBufferLength=DWORD(samples*sizeof(int16_t));
        if(waveOutPrepareHeader(device,&h,sizeof(h))!=MMSYSERR_NOERROR)break;
    }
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
                if(waveOutReset(device)!=MMSYSERR_NOERROR)break;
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
                if(waveOutWrite(device,&h,sizeof(h))!=MMSYSERR_NOERROR){healthy=false;break;}
                hard_muted=false;had_signal=had_signal||control!=0;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    }
    ok.store(false);
    // Retain existing teardown; a failed in-service reset never submits more PCM.
    waveOutReset(device);
    for(unsigned i=0;i<prepared;++i)waveOutUnprepareHeader(device,&headers[i],sizeof(WAVEHDR));
    waveOutClose(device);
}
}
