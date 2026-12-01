#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include "../../tts-collection/wave_lifetime.hpp"
#include "core.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <thread>
#include <chrono>

using namespace phonogrid;
using namespace ttsart;

static Surface surface;
static Exchange<Control> controls;
static Exchange<Grid> grids;
static std::atomic<bool> stopFlag{false};
static std::atomic<int> audioStatus{0};
static std::atomic<unsigned> waveQueued{0};
static std::atomic<unsigned> waveNonzeroQueued{0};
static std::atomic<unsigned> waveResets{0};
static std::atomic<unsigned> waveCompletedNonzero{0};
static std::atomic<std::uint32_t> voiceSnapshot{0};
static std::atomic<unsigned> playhead{0};
static std::atomic<unsigned> playbackState{unsigned(PlaybackState::Stopped)};
static std::atomic<unsigned> inputOutcome{unsigned(ParseOutcome::Empty)};
static std::atomic<unsigned> importedCount{0};
static std::atomic<unsigned> importedPages{1};
static std::atomic<std::uint32_t> audioEpoch{1};
static std::atomic<std::uint32_t> engineResetEpoch{1};
static std::array<std::uint32_t,kWidth*kHeight> pixels{};
static bool held=false,smoke=false,waveoutSmoke=false,painted=false,sounded=false;
static unsigned ticks=0;
static std::array<char,96> textbuf{};
static unsigned textlen=0;

static void publish(){controls.publish(surface.c);grids.publish(surface.grid);}
static void invalidate_audio(bool reset_engine=true){
    if(reset_engine)engineResetEpoch.fetch_add(1u,std::memory_order_release);
    audioEpoch.fetch_add(1u,std::memory_order_acq_rel);
}
static void import_text(){
    const auto parsed=parse_text_detailed(textbuf.data(),true);
    const auto imported=import_phrase(surface.grid,parsed);
    inputOutcome.store(unsigned(parsed.outcome),std::memory_order_release);
    importedCount.store(imported.accepted,std::memory_order_release);
    importedPages.store(imported.pages,std::memory_order_release);
    if(surface.c.play&&!surface.c.panic)++surface.c.restart_revision;
    publish();
    invalidate_audio();
}
static void cancel(){held=false;surface.cancel();publish();invalidate_audio();}

static void audio_thread(){
    WAVEFORMATEX fmt{};fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=1;fmt.nSamplesPerSec=kRate;
    fmt.wBitsPerSample=16;fmt.nBlockAlign=2;fmt.nAvgBytesPerSec=kRate*2;
    HWAVEOUT dev=nullptr;
    if(!waveOutGetNumDevs()){audioStatus=-77;return;}
    if(waveOutOpen(&dev,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){audioStatus=-1;return;}
    // Single worker, once per process. WinMM may retain headers after failed cleanup.
    static std::array<std::array<std::int16_t,kBlock>,4> pcm{};static std::array<WAVEHDR,4> hdr{};
    std::array<bool,4> pending_nonzero{};
    unsigned prepared=0;Engine e;Control c{};Grid g=factory_grid();
    for(unsigned i=0;i<hdr.size();++i){
        hdr[i].lpData=reinterpret_cast<LPSTR>(pcm[i].data());hdr[i].dwBufferLength=sizeof(pcm[i]);
        if(waveOutPrepareHeader(dev,&hdr[i],sizeof(WAVEHDR))!=MMSYSERR_NOERROR)break;
        ++prepared;
    }
    audioStatus=prepared==hdr.size()?1:-1;
    std::uint32_t seen_epoch=audioEpoch.load(std::memory_order_acquire);
    std::uint32_t seen_reset=engineResetEpoch.load(std::memory_order_acquire);
    while(!stopFlag&&audioStatus==1){
        bool queued=false;
        for(unsigned i=0;i<prepared;++i){
            if(pending_nonzero[i]&&(hdr[i].dwFlags&WHDR_DONE)&&!(hdr[i].dwFlags&WHDR_INQUEUE)){
                ++waveCompletedNonzero;pending_nonzero[i]=false;
            }
        }
        const auto epoch=audioEpoch.load(std::memory_order_acquire);
        if(epoch!=seen_epoch){
            if(waveOutReset(dev)!=MMSYSERR_NOERROR){audioStatus=-1;break;}
            pending_nonzero.fill(false); // reset-returned buffers are not completion evidence
            waveResets.fetch_add(1,std::memory_order_release);
            const auto reset_epoch=engineResetEpoch.load(std::memory_order_acquire);
            if(reset_epoch!=seen_reset){e.reset();seen_reset=reset_epoch;}
            seen_epoch=epoch;
        }
        controls.read(c);grids.read(g);
        for(unsigned i=0;i<hdr.size();++i)if(!(hdr[i].dwFlags&WHDR_INQUEUE)){
            e.render(c,g,pcm[i].data(),kBlock);
            voiceSnapshot=e.snapshot();playhead=e.playhead();playbackState=unsigned(e.playback_state());
            if(audioEpoch.load(std::memory_order_acquire)!=seen_epoch)continue;
            const bool has_voice=std::any_of(pcm[i].begin(),pcm[i].end(),[](auto v){return v!=0;});
            if(waveOutWrite(dev,&hdr[i],sizeof(WAVEHDR))!=MMSYSERR_NOERROR){audioStatus=-1;break;}
            waveQueued.fetch_add(1,std::memory_order_release);
            pending_nonzero[i]=has_voice;
            if(has_voice)waveNonzeroQueued.fetch_add(1,std::memory_order_release);
            queued=true;
        }
        if(!queued)std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    const auto cleanup=tts_delivery::cleanup(prepared,
        [&]{return waveOutReset(dev)==MMSYSERR_NOERROR;},
        [&](std::size_t j){return waveOutUnprepareHeader(dev,&hdr[j],sizeof(WAVEHDR))==MMSYSERR_NOERROR;},
        [&]{return waveOutClose(dev)==MMSYSERR_NOERROR;});
    std::fprintf(stderr,"WinMM cleanup reset=%d unprepare=%d close=%d\n",int(cleanup.reset_ok),int(cleanup.unprepare_ok),int(cleanup.close_ok));
    if(!cleanup.ok())audioStatus=-1;
}

static const char* playback_name(PlaybackState state){
    switch(state){
        case PlaybackState::Stopped:return "stopped";
        case PlaybackState::Playing:return "playing";
        case PlaybackState::Paused:return "paused";
        case PlaybackState::Completed:return "completed";
        case PlaybackState::Looping:return "looping";
        case PlaybackState::Cancelled:return "cancelled";
        case PlaybackState::Restarted:return "restarted";
    }
    return "unknown";
}

static void contact(HWND h,bool down,LPARAM l){
    RECT r{};GetClientRect(h,&r);
    int x=GET_X_LPARAM(l)*int(kWidth)/std::max(1L,r.right);
    int y=GET_Y_LPARAM(l)*int(kHeight)/std::max(1L,r.bottom);
    const bool was_panic=surface.c.panic;
    const bool was_play=surface.c.play;
    const auto was_restart=surface.c.restart_revision;
    surface.touch(down,x,y);publish();
    if((surface.c.panic&&!was_panic)||surface.c.restart_revision!=was_restart)invalidate_audio();
    else if(was_play&&!surface.c.play)invalidate_audio(false);
}

static LRESULT CALLBACK wnd(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_LBUTTONDOWN:held=true;SetCapture(h);contact(h,true,l);return 0;
    case WM_MOUSEMOVE:if(held)contact(h,true,l);return 0;
    case WM_LBUTTONUP:held=false;contact(h,false,l);ReleaseCapture();return 0;
    case WM_CAPTURECHANGED:if(held)cancel();return 0;
    case WM_KILLFOCUS:cancel();return 0;
    case WM_CHAR:
        if(w==13){import_text();}
        else if(w==8&&textlen){textbuf[--textlen]=0;}
        else if(w>=32&&w<127&&textlen+1<textbuf.size()){textbuf[textlen++]=char(w);textbuf[textlen]=0;}
        return 0;
    case WM_KEYDOWN:
        if(w==VK_ESCAPE){cancel();ReleaseCapture();}
        else if(w==VK_SPACE){surface.c.panic=false;surface.c.play=!surface.c.play;publish();invalidate_audio(false);}
        else if(w==VK_F5){surface.c.panic=false;surface.c.play=true;++surface.c.restart_revision;publish();invalidate_audio();}
        else if(w==VK_NEXT){surface.next_page();publish();}
        return 0;
    case WM_TIMER:{
        ++ticks;
        if(smoke){
            if(ticks==2)SendMessageA(h,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(40,50));
            else if(ticks==3)SendMessageA(h,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(180,95));
            else if(ticks==4)SendMessageA(h,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(300,135));
            else if(ticks==5)SendMessageA(h,WM_LBUTTONUP,0,MAKELPARAM(300,135));
            else if(ticks==6)SendMessageA(h,WM_CHAR,'z',0);
            else if(ticks==7)SendMessageA(h,WM_CHAR,13,0);
            else if(ticks==8)SendMessageA(h,WM_KEYDOWN,VK_F5,0);
            else if(ticks==9)SendMessageA(h,WM_KILLFOCUS,0,0);
            else if(ticks==10)SendMessageA(h,WM_KEYDOWN,VK_F5,0);
        }
        if(smoke&&!waveoutSmoke){
            static Engine e;std::array<std::int16_t,kBlock> b{};
            e.render(surface.c,surface.grid,b.data(),b.size());
            voiceSnapshot=e.snapshot();playhead=e.playhead();playbackState=unsigned(e.playback_state());
            if(std::any_of(b.begin(),b.end(),[](auto v){return v!=0;}))sounded=true;
        }
        InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);
        if(ticks%20==0){
            const auto outcome=ParseOutcome(inputOutcome.load(std::memory_order_acquire));
            const auto state=PlaybackState(playbackState.load(std::memory_order_acquire));
            const char* status=waveoutSmoke?"waveOut path probe":
                (smoke?"graphical smoke":(audioStatus==1?"audio active":(audioStatus==-77?"NO_ENDPOINT":(audioStatus<0?"audio FAILED":"audio opening"))));
            char title[320];
            std::snprintf(title,sizeof(title),
                "PHONOGRID | Enter imports: %s | input=%s %u tokens/%u imported pages | edit page %u/3 used=%u | %s | %s",
                textbuf.data(),parse_outcome_name(outcome),
                importedCount.load(std::memory_order_acquire),importedPages.load(std::memory_order_acquire),
                unsigned(surface.grid.edit_page)+1u,unsigned(surface.grid.page_count),
                playback_name(state),status);
            SetWindowTextA(h,title);
        }
        if(smoke&&ticks>25){
            KillTimer(h,1);
            if(waveoutSmoke){
                const int audio=audioStatus.load(std::memory_order_acquire);
                if(audio==-77)PostQuitMessage(77);
                else if(audio!=1)PostQuitMessage(2);
                else PostQuitMessage(painted&&waveQueued.load(std::memory_order_acquire)>0&&waveNonzeroQueued.load(std::memory_order_acquire)>0&&waveCompletedNonzero.load(std::memory_order_acquire)>0&&waveResets.load(std::memory_order_acquire)>0?0:2);
            }else PostQuitMessage(painted&&sounded?0:2);
        }
        return 0;}
    case WM_PAINT:{
        PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);RECT r{};GetClientRect(h,&r);std::array<std::uint16_t,kWidth> line{};
        const auto snap=voiceSnapshot.load(std::memory_order_acquire);const auto ph=playhead.load(std::memory_order_acquire);
        for(unsigned y=0;y<kHeight;++y){row(surface.c,surface.grid,ph,snap,y,line.data());for(unsigned x=0;x<kWidth;++x){auto v=line[x];
            pixels[y*kWidth+x]=(((v>>11)&31)*255/31<<16)|(((v>>5)&63)*255/63<<8)|((v&31)*255/31);}}
        BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=kWidth;bmi.bmiHeader.biHeight=-int(kHeight);
        bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
        int rc=StretchDIBits(dc,0,0,r.right,r.bottom,0,0,kWidth,kHeight,pixels.data(),&bmi,DIB_RGB_COLORS,SRCCOPY);
        if(rc!=GDI_ERROR&&rc>0)painted=true;EndPaint(h,&ps);return 0;}
    case WM_DESTROY:cancel();PostQuitMessage(0);return 0;
    }return DefWindowProcA(h,m,w,l);
}

int main(int argc,char** argv){
    if(argc>1&&std::strcmp(argv[1],"--smoke")==0)smoke=true;
    else if(argc>1&&std::strcmp(argv[1],"--waveout-smoke")==0){smoke=true;waveoutSmoke=true;}
    std::snprintf(textbuf.data(),textbuf.size(),"%s","painted phonetic rhythm");textlen=static_cast<unsigned>(std::strlen(textbuf.data()));
    import_text();
    WNDCLASSA wc{};wc.lpfnWndProc=wnd;wc.hInstance=GetModuleHandleA(nullptr);wc.lpszClassName="PhonoGridWindow";wc.hCursor=LoadCursor(nullptr,IDC_CROSS);
    if(!RegisterClassA(&wc))return 1;
    HWND h=CreateWindowA(wc.lpszClassName,"PHONOGRID",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,760,540,nullptr,nullptr,wc.hInstance,nullptr);
    if(!h)return 1;ShowWindow(h,SW_SHOW);if(!SetTimer(h,1,smoke?30:12,nullptr))return 1;
    std::thread worker;if(!smoke||waveoutSmoke)worker=std::thread(audio_thread);
    MSG msg{};int ret=0;while((ret=GetMessageA(&msg,nullptr,0,0))>0){TranslateMessage(&msg);DispatchMessageA(&msg);}
    stopFlag=true;if(worker.joinable())worker.join();
    const int status=audioStatus.load();
    std::printf("audio status=%d submitted=%u nonzero=%u completed_nonzero=%u resets=%u\n",status,waveQueued.load(),waveNonzeroQueued.load(),waveCompletedNonzero.load(),waveResets.load());
    if(ret<0)return 1;
    if(status==-77)return 77;
    if(status<0)return 2;
    return int(msg.wParam);
}
