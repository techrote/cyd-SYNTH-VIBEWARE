#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include "../tts-collection/wave_lifetime.hpp"
#include "core.hpp"
#include <cstdio>
#include <cstring>
using namespace tts3;
// One serialized window-thread owner. No cross-thread mutable core state.
static Panel panel;
static bool smoke=false,wave=false,painted=false,sounded=false,held=false;
static unsigned ticks=0,submitted=0,nonzero=0,completed_nonzero=0,resets=0;
static std::array<bool,4> pending_nonzero{};
static bool smokeGesture=false;
static uint32_t epoch=0;
static HWAVEOUT dev=nullptr;
static std::array<std::array<int16_t,kBlock>,4> pcm{};
static std::array<WAVEHDR,4> headers{};
static unsigned prepared=0;
static int audio=0;
static bool shutting_down=false;
static std::array<uint32_t,320*240> pixels{};
static std::array<char,96> textbuf{};
static unsigned textlen=0;
static bool open_audio(){
    WAVEFORMATEX f{};f.wFormatTag=WAVE_FORMAT_PCM;f.nChannels=1;f.nSamplesPerSec=kRate;f.wBitsPerSample=16;f.nBlockAlign=2;f.nAvgBytesPerSec=2*kRate;
    if(!waveOutGetNumDevs()){audio=77;return false;}
    if(waveOutOpen(&dev,WAVE_MAPPER,&f,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){audio=2;return false;}
    for(unsigned i=0;i<headers.size();++i){headers[i].lpData=reinterpret_cast<LPSTR>(pcm[i].data());headers[i].dwBufferLength=sizeof(pcm[i]);
        if(waveOutPrepareHeader(dev,&headers[i],sizeof(WAVEHDR))!=MMSYSERR_NOERROR){audio=2;return false;}++prepared;}
    audio=1;return true;
}
static void pump(){
    if(audio!=1||shutting_down)return;
    for(unsigned i=0;i<prepared;++i){
        if(pending_nonzero[i]&&(headers[i].dwFlags&WHDR_DONE)&&!(headers[i].dwFlags&WHDR_INQUEUE)){
            ++completed_nonzero;pending_nonzero[i]=false;
        }
    }
    if(epoch!=panel.epoch){if(waveOutReset(dev)!=MMSYSERR_NOERROR){audio=2;return;}pending_nonzero.fill(false);++resets;epoch=panel.epoch;}
    for(unsigned i=0;i<prepared;++i)if(!(headers[i].dwFlags&WHDR_INQUEUE)){
        panel.render(pcm[i].data(),kBlock);
        bool active=std::any_of(pcm[i].begin(),pcm[i].end(),[](int16_t s){return s!=0;});
        if(waveOutWrite(dev,&headers[i],sizeof(WAVEHDR))!=MMSYSERR_NOERROR){audio=2;return;}++submitted;nonzero+=active;pending_nonzero[i]=active;
    }
}
static bool close_audio(){
    shutting_down=true;panel.cancel();
    if(!dev)return true;
    const auto result=tts_delivery::cleanup(prepared,
        []{return waveOutReset(dev)==MMSYSERR_NOERROR;},
        [](std::size_t i){return waveOutUnprepareHeader(dev,&headers[i],sizeof(WAVEHDR))==MMSYSERR_NOERROR;},
        []{return waveOutClose(dev)==MMSYSERR_NOERROR;});
    std::fprintf(stderr,"WinMM cleanup reset=%d unprepare=%d close=%d\n",int(result.reset_ok),int(result.unprepare_ok),int(result.close_ok));
    if(result.ok())dev=nullptr;else audio=2;
    return result.ok();
}
static void contact(HWND h,bool d,LPARAM l){RECT r{};GetClientRect(h,&r);panel.touch(d,GET_X_LPARAM(l)*320/std::max(1L,r.right),GET_Y_LPARAM(l)*240/std::max(1L,r.bottom));pump();}
static void cancel(){panel.cancel();held=false;pump();}
static void click(HWND h,int x,int y){RECT r{};GetClientRect(h,&r);const auto l=MAKELPARAM(x*r.right/320,y*r.bottom/240);SendMessageA(h,WM_LBUTTONDOWN,MK_LBUTTON,l);SendMessageA(h,WM_LBUTTONUP,0,l);}
static LRESULT CALLBACK wnd(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_LBUTTONDOWN:held=true;SetCapture(h);contact(h,true,l);return 0;
    case WM_MOUSEMOVE:if(held)contact(h,true,l);return 0;
    case WM_LBUTTONUP:held=false;contact(h,false,l);ReleaseCapture();return 0;
    case WM_CAPTURECHANGED:if(held)cancel();return 0;
    case WM_KILLFOCUS:cancel();return 0;
    case WM_KEYDOWN:
        if(w==VK_ESCAPE)cancel();
        else if(w==VK_F2){panel.toggle();panel.release();}
        else if(w==VK_F3&&panel.spectral){panel.spec.loop=!panel.spec.loop;panel.spec.start();++panel.epoch;}
        pump();return 0;
    case WM_CHAR:
        if(panel.spectral){if(w==8&&textlen)textbuf[--textlen]=0;else if(w>=32&&w<127&&textlen+1<textbuf.size())textbuf[textlen++]=char(w);
            else return 0;panel.stop_gestures();panel.spec.import(textbuf.data(),false);++panel.epoch;pump();}return 0;
    case WM_TIMER:{
        ++ticks;
        if(smoke){
            if(ticks==2)click(h,100,10);
            if(ticks==10)click(h,20,10);
            if(ticks==12)click(h,100,10);
            if(ticks==14)click(h,110,65);
            if(ticks==18)SendMessageA(h,WM_KILLFOCUS,0,0);
            if(ticks==19)click(h,100,10);
            if(ticks==22){if(!panel.spectral)SendMessageA(h,WM_KEYDOWN,VK_F2,0);click(h,220,220);}
            if(ticks==23)click(h,110,65);
            if(ticks==24)click(h,220,220);
            if(ticks==25){smokeGesture=panel.gestureCount>0;click(h,260,220);}
            if(ticks==27)SendMessageA(h,WM_KILLFOCUS,0,0);
            if(ticks==28)click(h,100,10);
            if(ticks==29)click(h,100,10);
        }
        if(audio==1)pump();
        else if(!wave){int16_t buf[kBlock];panel.render(buf,kBlock);sounded|=std::any_of(buf,buf+kBlock,[](auto s){return s!=0;});}
        InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);
        if(ticks%20==0){char title[256];std::snprintf(title,sizeof(title),"%s | digital state %u | events %u rejects %u | phrase %s | audio %d",
            panel.spectral?"SPECTRAL MOUTH":"XENOLALIA",unsigned(panel.spectral?panel.spec.state:panel.eco.state),panel.eco.events,panel.eco.rejected,parse_outcome_name(panel.spec.outcome),audio);SetWindowTextA(h,title);}
        if(smoke&&ticks>90){KillTimer(h,1);PostQuitMessage(wave?(audio==77?77:(audio==1&&painted&&submitted&&nonzero&&completed_nonzero&&resets&&smokeGesture?0:2)):(painted&&sounded&&smokeGesture?0:2));}return 0;}
    case WM_PAINT:{PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);RECT r{};GetClientRect(h,&r);auto v=snapshot(panel);uint16_t line[320];
        for(unsigned y=0;y<240;++y){row(v,y,line);for(unsigned x=0;x<320;++x){auto c=line[x];pixels[y*320+x]=(((c>>11)&31)*255/31<<16)|(((c>>5)&63)*255/63<<8)|((c&31)*255/31);}}
        BITMAPINFO b{};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);b.bmiHeader.biWidth=320;b.bmiHeader.biHeight=-240;b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;b.bmiHeader.biCompression=BI_RGB;
        int rc=StretchDIBits(dc,0,0,r.right,r.bottom,0,0,320,240,pixels.data(),&b,DIB_RGB_COLORS,SRCCOPY);painted|=rc>0;EndPaint(h,&ps);return 0;}
    case WM_DESTROY:shutting_down=true;KillTimer(h,1);panel.cancel();held=false;PostQuitMessage(0);return 0;
    }return DefWindowProcA(h,m,w,l);
}
int main(int argc,char** argv){
#if defined(TTS3_START_SPECTRAL) && TTS3_START_SPECTRAL
    panel.spectral=true;
#endif
    smoke=argc>1&&(!std::strcmp(argv[1],"--smoke")||!std::strcmp(argv[1],"--waveout-smoke"));wave=argc>1&&!std::strcmp(argv[1],"--waveout-smoke");
    WNDCLASSA wc{};wc.lpfnWndProc=wnd;wc.hInstance=GetModuleHandleA(nullptr);wc.lpszClassName="TTS003";wc.hCursor=LoadCursor(nullptr,IDC_CROSS);
    if(!RegisterClassA(&wc))return 1;
    HWND h=CreateWindowA(wc.lpszClassName,panel.spectral?"SPECTRAL MOUTH":"XENOLALIA",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,660,520,nullptr,nullptr,wc.hInstance,nullptr);
    if(!h)return 1;ShowWindow(h,SW_SHOW);if(!smoke||wave)open_audio();
    if(!SetTimer(h,1,5,nullptr)){close_audio();return 2;}
    MSG msg{};int ret;while((ret=GetMessageA(&msg,nullptr,0,0))>0){TranslateMessage(&msg);DispatchMessageA(&msg);}
    const bool closed=close_audio();
    std::printf("audio status=%d submitted=%u nonzero=%u completed_nonzero=%u resets=%u gesture=%d\n",audio,submitted,nonzero,completed_nonzero,resets,int(smokeGesture));
    if(ret<0||!closed||audio==2)return 2;
    if(audio==77)return 77;
    return int(msg.wParam);
}
