#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "session.hpp"
#include <array>
#include <atomic>
#include <iostream>
#include <string>
#include <vector>
namespace {
struct Audio {
 morphogen::Session session;
 std::atomic<uint32_t> nonzero{0},lateNonzero{0},callbacks{0};std::atomic<bool> quiet{false};
 static void callback(void* user,Uint8* bytes,int count){
  auto& self=*static_cast<Audio*>(user);if(count<0||count%2){return;}
  auto* pcm=reinterpret_cast<int16_t*>(bytes);self.session.audio(pcm,size_t(count/2));
  uint32_t active=0;for(int i=0;i<count/2;++i)active+=pcm[i]!=0;
  self.nonzero.fetch_add(active,std::memory_order_relaxed);if(self.quiet.load(std::memory_order_acquire))self.lateNonzero.fetch_add(active,std::memory_order_relaxed);
  self.callbacks.fetch_add(1,std::memory_order_relaxed);
 }
};
void button(Uint32 kind,int x,int y){SDL_Event e{};e.type=kind;e.button.button=SDL_BUTTON_LEFT;e.button.x=x*2;e.button.y=y*2;SDL_PushEvent(&e);}
}
int main(int argc,char** argv){
 const bool smoke=argc==2&&std::string(argv[1])=="--smoke";
 SDL_SetMainReady();if(smoke)SDL_setenv("SDL_AUDIODRIVER","dummy",1);
 if(SDL_Init(SDL_INIT_AUDIO|SDL_INIT_VIDEO|SDL_INIT_TIMER)!=0){std::cerr<<SDL_GetError()<<'\n';return 1;}
 SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
 auto* window=SDL_CreateWindow("MORPHOGEN",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,640,480,0);
 auto* renderer=window?SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE):nullptr;
 auto* texture=renderer?SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,320,240):nullptr;
 Audio state;SDL_AudioSpec wanted{},actual{};wanted.freq=24000;wanted.channels=1;wanted.format=AUDIO_S16SYS;wanted.samples=128;wanted.callback=Audio::callback;wanted.userdata=&state;
 const auto audio=SDL_OpenAudioDevice(nullptr,0,&wanted,&actual,0);
 auto finish=[&](int code){if(audio){SDL_PauseAudioDevice(audio,1);SDL_CloseAudioDevice(audio);}if(texture)SDL_DestroyTexture(texture);if(renderer)SDL_DestroyRenderer(renderer);if(window)SDL_DestroyWindow(window);SDL_Quit();return code;};
 if(!window||!renderer||!texture||!audio||actual.freq!=24000||actual.channels!=1||actual.format!=AUDIO_S16SYS){std::cerr<<SDL_GetError()<<'\n';return finish(2);}
 morphogen::Snapshot snapshot;uint32_t serial=0;morphogen::Panel panel;std::vector<uint16_t> frame(320*240),readback(smoke?640*480:0);
 bool running=true,down=false,focused=true,failed=false;unsigned frames=0;uint64_t activeHash=0,quietHash=0;int shown=-1;Uint32 lastDraw=0,loops=0;
 SDL_PauseAudioDevice(audio,0);
 while(running){
  if(smoke){if(loops==0){button(SDL_MOUSEBUTTONUP,100,100);button(SDL_MOUSEBUTTONDOWN,100,100);}if(loops==35)button(SDL_MOUSEBUTTONUP,100,100);if(loops==80)button(SDL_MOUSEBUTTONDOWN,280,230);if(loops==81)button(SDL_MOUSEBUTTONUP,280,230);if(loops==110)state.quiet.store(true,std::memory_order_release);if(loops>=180)running=false;}
  SDL_Event event{};while(SDL_PollEvent(&event)){
   if(event.type==SDL_QUIT)running=false;
   if(event.type==SDL_KEYDOWN){if(event.key.keysym.sym==SDLK_q)running=false;if(event.key.keysym.sym==SDLK_ESCAPE){state.session.panic();down=false;}}
   if(event.type==SDL_WINDOWEVENT&&!smoke){if(event.window.event==SDL_WINDOWEVENT_FOCUS_LOST){state.session.panic();focused=false;down=false;}if(event.window.event==SDL_WINDOWEVENT_FOCUS_GAINED)focused=true;}
   if(event.type==SDL_MOUSEBUTTONDOWN&&event.button.button==SDL_BUTTON_LEFT&&focused){down=true;state.session.touch(event.button.x>=0&&event.button.x<640&&event.button.y>=0&&event.button.y<480,true,event.button.x/2,event.button.y/2);}
   if(event.type==SDL_MOUSEBUTTONUP&&event.button.button==SDL_BUTTON_LEFT&&focused){down=false;state.session.touch(true,false,0,0);}
   if(event.type==SDL_MOUSEMOTION&&down&&focused)state.session.touch(event.motion.x>=0&&event.motion.x<640&&event.motion.y>=0&&event.motion.y<480,true,event.motion.x/2,event.motion.y/2);
  }
  if(smoke&&down&&loops<35)state.session.touch(true,true,100+int(loops)*2,100);
  if(!smoke&&focused){int x=0,y=0;const bool held=SDL_GetMouseState(&x,&y)&SDL_BUTTON_LMASK;if(!held){down=false;state.session.touch(true,false,0,0);}else if(down)state.session.touch(x>=0&&x<640&&y>=0&&y<480,true,x/2,y/2);}
  const auto now=SDL_GetTicks();
  if(now-lastDraw>=20){
   lastDraw=now;state.session.snapshot(snapshot,serial);panel.capture(snapshot);
   for(int y=0;y<240;++y)if(!panel.row(y,frame.data()+y*320))failed=true;
   const int mode=int(snapshot.scene)*4+int(snapshot.tool);if(mode!=shown){shown=mode;const std::string title=std::string("MORPHOGEN | ")+morphogen::scenes[snapshot.scene].name+" | bottom: SEED / INHIBIT / PROBES / PANIC | Esc: panic | Q: quit";SDL_SetWindowTitle(window,title.c_str());}
   if(SDL_UpdateTexture(texture,nullptr,frame.data(),640)!=0||SDL_RenderClear(renderer)!=0||SDL_RenderCopy(renderer,texture,nullptr,nullptr)!=0)failed=true;
   if(smoke&&((loops>=20&&loops<35&&!activeHash)||(loops>=140&&!quietHash))){
    if(SDL_RenderReadPixels(renderer,nullptr,SDL_PIXELFORMAT_RGB565,readback.data(),1280)!=0)failed=true;
    uint64_t hash=1469598103934665603ull;for(auto x:readback){hash^=x;hash*=1099511628211ull;}if(loops<35)activeHash=hash;else quietHash=hash;
   }
   SDL_RenderPresent(renderer);++frames;
  }
  if(failed)running=false;
  ++loops;SDL_Delay(5);
 }
 state.session.panic();SDL_PauseAudioDevice(audio,1);
 if(smoke){std::cout<<"MORPHOGEN graphical smoke frames="<<frames<<" callbacks="<<state.callbacks<<" nonzero="<<state.nonzero<<" post_panic_nonzero="<<state.lateNonzero<<" active_hash="<<activeHash<<" quiet_hash="<<quietHash<<'\n';if(frames<8||state.nonzero<100||state.lateNonzero||!activeHash||!quietHash||activeHash==quietHash)failed=true;}
 return finish(failed?3:0);
}
