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

using namespace vocalis;
using namespace ttsart;

static Surface surface;
static Exchange<Control> controls;
static Exchange<Phrase> phrases;
static std::atomic<bool> stopFlag{false};
static std::atomic<int> audioStatus{0};
static std::atomic<unsigned> waveQueued{0};
static std::atomic<unsigned> waveNonzeroQueued{0};
static std::atomic<unsigned> waveResets{0};
static std::atomic<unsigned> waveCompletedNonzero{0};
static std::atomic<unsigned> phraseOutcome{unsigned(ParseOutcome::Empty)};
static std::atomic<std::uint32_t> audioEpoch{1};
static std::atomic<std::uint32_t> voiceSnapshot{0};
static std::array<std::uint32_t,kWidth*kHeight> pixels{};
static bool held=false,smoke=false,waveoutSmoke=false,painted=false,sounded=false;
static unsigned ticks=0;
static std::array<char,96> textbuf{};
static unsigned textlen=0;

static void publish(){controls.publish(surface.c);}
static void invalidate_audio(){audioEpoch.fetch_add(1u,std::memory_order_acq_rel);}
static void publish_phrase(){
    const auto parsed=parse_text_detailed(textbuf.data(),true);
    phraseOutcome.store(unsigned(parsed.outcome),std::memory_order_release);
    phrases.publish(parsed.phrase);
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
    static std::array<std::array<std::int16_t,kBlock>,4> pcm{};
    static std::array<WAVEHDR,4> hdr{};
    std::array<bool,4> pending_nonzero{};unsigned prepared=0;Engine e;Control c{};Phrase p{};
    for(unsigned i=0;i<hdr.size();++i){
        hdr[i].lpData=reinterpret_cast<LPSTR>(pcm[i].data());hdr[i].dwBufferLength=sizeof(pcm[i]);
        if(waveOutPrepareHeader(dev,&hdr[i],sizeof(WAVEHDR))!=MMSYSERR_NOERROR)break;
        ++prepared;
    }
    if(prepared!=hdr.size()){audioStatus=-1;}
    else audioStatus=1;
    std::uint32_t seen_epoch=audioEpoch.load(std::memory_order_acquire);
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
            e.reset();seen_epoch=epoch;
        }
        controls.read(c);phrases.read(p);
        for(unsigned i=0;i<hdr.size();++i)if(!(hdr[i].dwFlags&WHDR_INQUEUE)){
            e.render(c,p,pcm[i].data(),kBlock);voiceSnapshot.store(e.snapshot(),std::memory_order_release);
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

static void contact(HWND h,bool down,LPARAM l){
    RECT r{};GetClientRect(h,&r);
    int x=GET_X_LPARAM(l)*int(kWidth)/std::max(1L,r.right);
    int y=GET_Y_LPARAM(l)*int(kHeight)/std::max(1L,r.bottom);
    const bool was_panic=surface.c.panic;
    surface.touch(down,x,y);publish();
    if(surface.c.panic&&!was_panic)invalidate_audio();
}

static LRESULT CALLBACK wnd(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_LBUTTONDOWN: held=true;SetCapture(h);contact(h,true,l);return 0;
    case WM_MOUSEMOVE: if(held)contact(h,true,l);return 0;
    case WM_LBUTTONUP: held=false;contact(h,false,l);ReleaseCapture();return 0;
    case WM_CAPTURECHANGED: if(held)cancel();return 0;
    case WM_KILLFOCUS: cancel();return 0;
    case WM_CHAR:
        if(w==8&&textlen){textbuf[--textlen]=0;publish_phrase();}
        else if(w>=32&&w<127&&textlen+1<textbuf.size()){textbuf[textlen++]=char(w);textbuf[textlen]=0;publish_phrase();}
        return 0;
    case WM_KEYDOWN:
        if(w==VK_ESCAPE){cancel();ReleaseCapture();}
        else if(w==VK_SPACE){surface.c.autoplay=!surface.c.autoplay;surface.c.panic=false;surface.c.gate=surface.c.autoplay;publish();invalidate_audio();}
        return 0;
    case WM_TIMER:{
        ++ticks;surface.tick(GetTickCount());publish();
        if(smoke){
            if(ticks==2)SendMessageA(h,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(180,150));
            else if(ticks==3)SendMessageA(h,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(260,105));
            else if(ticks==4)SendMessageA(h,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(320,190));
            else if(ticks==5)SendMessageA(h,WM_LBUTTONUP,0,MAKELPARAM(320,190));
            else if(ticks==6)SendMessageA(h,WM_CHAR,'a',0);
            else if(ticks==7){surface.c.panic=false;surface.c.autoplay=true;surface.c.gate=true;publish();}
            else if(ticks==9)SendMessageA(h,WM_KILLFOCUS,0,0);
            else if(ticks==10){surface.c.panic=false;surface.c.autoplay=true;surface.c.gate=true;publish();}
        }
        if(smoke&&!waveoutSmoke){
            static Engine e;
            Control c=surface.c;Phrase p=parse_text("vocalis smoke");
            std::array<std::int16_t,kBlock> b{};e.render(c,p,b.data(),b.size());voiceSnapshot=e.snapshot();
            if(std::any_of(b.begin(),b.end(),[](auto v){return v!=0;}))sounded=true;
        }
        InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);
        if(ticks%20==0){
            const auto outcome=ParseOutcome(phraseOutcome.load(std::memory_order_acquire));
            const char* status=waveoutSmoke?"waveOut path probe":
                (smoke?"graphical smoke":(audioStatus==1?"audio active":(audioStatus==-77?"NO_ENDPOINT":(audioStatus<0?"audio FAILED":"audio opening"))));
            char title[256];
            std::snprintf(title,sizeof(title),"VOCALIS | text: %s | input=%s | %s",
                          textbuf.data(),parse_outcome_name(outcome),status);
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
        PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);RECT r{};GetClientRect(h,&r);
        std::array<std::uint16_t,kWidth> line{};const auto snap=voiceSnapshot.load(std::memory_order_acquire);
        for(unsigned y=0;y<kHeight;++y){row(surface.c,snap,y,line.data());for(unsigned x=0;x<kWidth;++x){
            auto v=line[x];pixels[y*kWidth+x]=(((v>>11)&31)*255/31<<16)|(((v>>5)&63)*255/63<<8)|((v&31)*255/31);
        }}
        BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=kWidth;bmi.bmiHeader.biHeight=-int(kHeight);
        bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
        int rc=StretchDIBits(dc,0,0,r.right,r.bottom,0,0,kWidth,kHeight,pixels.data(),&bmi,DIB_RGB_COLORS,SRCCOPY);
        if(rc!=GDI_ERROR&&rc>0)painted=true;EndPaint(h,&ps);return 0;}
    case WM_DESTROY: cancel();PostQuitMessage(0);return 0;
    } return DefWindowProcA(h,m,w,l);
}

int main(int argc,char** argv){
    if(argc>1&&std::strcmp(argv[1],"--smoke")==0)smoke=true;
    else if(argc>1&&std::strcmp(argv[1],"--waveout-smoke")==0){smoke=true;waveoutSmoke=true;}
    std::snprintf(textbuf.data(),textbuf.size(),"%s","hello cyber sand");textlen=static_cast<unsigned>(std::strlen(textbuf.data()));publish_phrase();publish();
    WNDCLASSA wc{};wc.lpfnWndProc=wnd;wc.hInstance=GetModuleHandleA(nullptr);wc.lpszClassName="VocalisWindow";wc.hCursor=LoadCursor(nullptr,IDC_CROSS);
    if(!RegisterClassA(&wc))return 1;
    HWND h=CreateWindowA(wc.lpszClassName,"VOCALIS",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,660,520,nullptr,nullptr,wc.hInstance,nullptr);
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
