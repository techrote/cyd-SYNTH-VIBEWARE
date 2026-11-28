#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include "core.hpp"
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
static std::atomic<std::uint32_t> voiceSnapshot{0};
static std::atomic<unsigned> playhead{0};
static std::array<std::uint32_t,kWidth*kHeight> pixels{};
static bool held=false,smoke=false,painted=false,sounded=false;
static unsigned ticks=0;
static std::array<char,96> textbuf{};
static unsigned textlen=0;

static void publish(){controls.publish(surface.c);grids.publish(surface.grid);}
static void import_text(){auto p=parse_text(textbuf.data());import_phrase(surface.grid,p);publish();}
static void cancel(){held=false;surface.cancel();publish();}

static void audio_thread(){
    WAVEFORMATEX fmt{};fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=1;fmt.nSamplesPerSec=kRate;fmt.wBitsPerSample=16;fmt.nBlockAlign=2;fmt.nAvgBytesPerSec=kRate*2;
    HWAVEOUT dev=nullptr;if(waveOutOpen(&dev,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){audioStatus=-1;return;}
    std::array<std::array<std::int16_t,kBlock>,4> pcm{};std::array<WAVEHDR,4> hdr{};unsigned prepared=0;Engine e;Control c{};Grid g=factory_grid();
    for(unsigned i=0;i<hdr.size();++i){hdr[i].lpData=reinterpret_cast<LPSTR>(pcm[i].data());hdr[i].dwBufferLength=sizeof(pcm[i]);
        if(waveOutPrepareHeader(dev,&hdr[i],sizeof(WAVEHDR))!=MMSYSERR_NOERROR)break;++prepared;}
    audioStatus=prepared==hdr.size()?1:-1;
    while(!stopFlag&&audioStatus==1){bool queued=false;controls.read(c);grids.read(g);
        for(unsigned i=0;i<hdr.size();++i)if(!(hdr[i].dwFlags&WHDR_INQUEUE)){
            e.render(c,g,pcm[i].data(),kBlock);voiceSnapshot=e.snapshot();playhead=e.playhead();
            if(waveOutWrite(dev,&hdr[i],sizeof(WAVEHDR))!=MMSYSERR_NOERROR){audioStatus=-1;break;}queued=true;}
        if(!queued)std::this_thread::sleep_for(std::chrono::milliseconds(1));}
    waveOutReset(dev);for(unsigned i=0;i<prepared;++i)waveOutUnprepareHeader(dev,&hdr[i],sizeof(WAVEHDR));waveOutClose(dev);
}
static void contact(HWND h,bool down,LPARAM l){RECT r{};GetClientRect(h,&r);int x=GET_X_LPARAM(l)*int(kWidth)/std::max(1L,r.right);
    int y=GET_Y_LPARAM(l)*int(kHeight)/std::max(1L,r.bottom);surface.touch(down,x,y);publish();}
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
        else if(w==VK_SPACE){surface.c.panic=false;surface.c.play=!surface.c.play;publish();}
        return 0;
    case WM_TIMER:{
        ++ticks;
        if(smoke){
            static Engine e;if(ticks==2){surface.c.panic=false;surface.c.play=true;surface.touch(true,25,25);surface.touch(false,0,0);publish();}
            std::array<std::int16_t,kBlock> b{};e.render(surface.c,surface.grid,b.data(),b.size());voiceSnapshot=e.snapshot();playhead=e.playhead();
            if(std::any_of(b.begin(),b.end(),[](auto v){return v!=0;}))sounded=true;
        }
        InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);
        if(ticks%20==0){char title[200];std::snprintf(title,sizeof(title),"PHONOGRID | enter imports text: %s | %s",textbuf.data(),
          smoke?"graphical smoke":(audioStatus==1?"audio active":(audioStatus<0?"audio unavailable":"audio opening")));SetWindowTextA(h,title);}
        if(smoke&&ticks>25){KillTimer(h,1);PostQuitMessage(painted&&sounded?0:2);}return 0;}
    case WM_PAINT:{
        PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);RECT r{};GetClientRect(h,&r);std::array<std::uint16_t,kWidth> line{};
        auto snap=voiceSnapshot.load(std::memory_order_acquire);auto ph=playhead.load(std::memory_order_acquire);
        for(unsigned y=0;y<kHeight;++y){row(surface.c,surface.grid,ph,snap,y,line.data());for(unsigned x=0;x<kWidth;++x){auto v=line[x];
            pixels[y*kWidth+x]=(((v>>11)&31)*255/31<<16)|(((v>>5)&63)*255/63<<8)|((v&31)*255/31);}}
        BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=kWidth;bmi.bmiHeader.biHeight=-int(kHeight);
        bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
        int rc=StretchDIBits(dc,0,0,r.right,r.bottom,0,0,kWidth,kHeight,pixels.data(),&bmi,DIB_RGB_COLORS,SRCCOPY);if(rc!=GDI_ERROR&&rc>0)painted=true;
        EndPaint(h,&ps);return 0;}
    case WM_DESTROY:cancel();PostQuitMessage(0);return 0;
    }return DefWindowProcA(h,m,w,l);
}
int main(int argc,char** argv){
    smoke=argc>1&&std::strcmp(argv[1],"--smoke")==0;std::strcpy(textbuf.data(),"painted phonetic rhythm");textlen=std::strlen(textbuf.data());publish();
    WNDCLASSA wc{};wc.lpfnWndProc=wnd;wc.hInstance=GetModuleHandleA(nullptr);wc.lpszClassName="PhonoGridWindow";wc.hCursor=LoadCursor(nullptr,IDC_CROSS);
    if(!RegisterClassA(&wc))return 1;HWND h=CreateWindowA(wc.lpszClassName,"PHONOGRID",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,660,520,nullptr,nullptr,wc.hInstance,nullptr);
    if(!h)return 1;ShowWindow(h,SW_SHOW);if(!SetTimer(h,1,smoke?30:12,nullptr))return 1;std::thread worker;if(!smoke)worker=std::thread(audio_thread);
    MSG msg{};int ret=0;while((ret=GetMessageA(&msg,nullptr,0,0))>0){TranslateMessage(&msg);DispatchMessageA(&msg);}stopFlag=true;if(worker.joinable())worker.join();
    return ret<0?1:int(msg.wParam);
}
