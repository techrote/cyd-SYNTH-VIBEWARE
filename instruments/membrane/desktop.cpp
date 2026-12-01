#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "core.hpp"
#include <array>
#include <iostream>
#include <string>
#include <vector>
using namespace membrane;
static bool pushButton(Uint32 type,int x,int y){
 SDL_Event e{};e.type=type;e.button.button=SDL_BUTTON_LEFT;e.button.state=type==SDL_MOUSEBUTTONDOWN?SDL_PRESSED:SDL_RELEASED;e.button.x=x;e.button.y=y;return SDL_PushEvent(&e)==1;
}
static bool pushMotion(int x,int y){SDL_Event e{};e.type=SDL_MOUSEMOTION;e.motion.state=SDL_BUTTON_LMASK;e.motion.x=x;e.motion.y=y;return SDL_PushEvent(&e)==1;}
int main(int argc,char** argv){
 const bool prepareSmoke=argc==2&&std::string(argv[1])=="--prepare-smoke";
 const unsigned activeLoop=prepareSmoke?35u:10u;
 const bool rubSmoke=argc==2&&std::string(argv[1])=="--rub-smoke";
 const bool smoke=prepareSmoke||rubSmoke||(argc==2&&std::string(argv[1])=="--smoke");
 SDL_SetMainReady();if(smoke)SDL_setenv("SDL_AUDIODRIVER","dummy",1);
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_TIMER)!=0){std::cerr<<SDL_GetError()<<'\n';return 1;}
 SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
 SDL_Window* window=SDL_CreateWindow("MEMBRANE",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,width*2,height*2,0);
 SDL_Renderer* renderer=window?SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE):nullptr;
 SDL_Texture* texture=renderer?SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,width,height):nullptr;
 SDL_AudioSpec want{},have{};want.freq=rate;want.format=AUDIO_S16SYS;want.channels=1;want.samples=128;
 const SDL_AudioDeviceID audio=SDL_OpenAudioDevice(nullptr,0,&want,&have,0);
 auto finish=[&](int code){if(audio){SDL_PauseAudioDevice(audio,1);SDL_ClearQueuedAudio(audio);SDL_CloseAudioDevice(audio);}if(texture)SDL_DestroyTexture(texture);if(renderer)SDL_DestroyRenderer(renderer);if(window)SDL_DestroyWindow(window);SDL_Quit();return code;};
 if(!window||!renderer||!texture||!audio||have.freq!=rate||have.channels!=1||have.format!=AUDIO_S16SYS){std::cerr<<SDL_GetError()<<'\n';return finish(2);}
 Engine engine;Panel panel;std::array<int16_t,128> pcm{};std::vector<uint16_t> frame(width*height),readback(smoke?width*height*4:0);
 bool running=true,down=false,focused=true,started=false,panicPhase=false,failed=false;
 unsigned loops=0,frames=0,nonzero=0,afterPanic=0,empty=0;uint64_t activeHash=0,quietHash=0;int shown=-1;Uint32 lastFrame=SDL_GetTicks();
 auto clear=[&](){engine.panic();SDL_ClearQueuedAudio(audio);};
 auto point=[&](int x,int y){const int px=x/2,py=y/2;if(x<0||y<0){engine.touch(false,true,0,0);return;}engine.touch(true,true,px,py);if(py<20||py>=height-20)SDL_ClearQueuedAudio(audio);};
 while(running){
  if(smoke){if(loops==0){failed|=!pushButton(SDL_MOUSEBUTTONUP,160,140);if(rubSmoke)failed|=!pushButton(SDL_MOUSEBUTTONDOWN,52,20)||!pushButton(SDL_MOUSEBUTTONUP,52,20);failed|=!pushButton(SDL_MOUSEBUTTONDOWN,160,140);}if(loops==25){if(prepareSmoke){failed|=!pushButton(SDL_MOUSEBUTTONUP,160,140)||!pushButton(SDL_MOUSEBUTTONDOWN,10,240)||!pushMotion(540,84)||!pushButton(SDL_MOUSEBUTTONUP,540,84)||!pushButton(SDL_MOUSEBUTTONDOWN,630,240)||!pushMotion(186,166)||!pushButton(SDL_MOUSEBUTTONUP,186,166)||!pushButton(SDL_MOUSEBUTTONDOWN,194,182);}else failed|=!pushMotion(400,220);}if(loops==45)failed|=!pushButton(SDL_MOUSEBUTTONUP,400,220);if(loops==65)failed|=!pushButton(SDL_MOUSEBUTTONDOWN,400,460);if(loops==66)failed|=!pushButton(SDL_MOUSEBUTTONUP,400,460);if(loops==100)running=false;}
  SDL_Event e{};while(SDL_PollEvent(&e)){
   if(e.type==SDL_QUIT)running=false;
   if(e.type==SDL_KEYDOWN){if(e.key.keysym.sym==SDLK_q)running=false;if(e.key.keysym.sym==SDLK_ESCAPE){clear();down=false;}}
   if(e.type==SDL_WINDOWEVENT&&!smoke){if(e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){clear();down=false;focused=false;}if(e.window.event==SDL_WINDOWEVENT_FOCUS_GAINED){focused=true;if(!(SDL_GetMouseState(nullptr,nullptr)&SDL_BUTTON_LMASK))engine.touch(true,false,0,0);}}
   if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT&&focused){down=true;point(e.button.x,e.button.y);}
   if(e.type==SDL_MOUSEBUTTONUP&&e.button.button==SDL_BUTTON_LEFT&&focused){down=false;engine.touch(true,false,0,0);}
   if(e.type==SDL_MOUSEMOTION&&down&&focused)point(e.motion.x,e.motion.y);
  }
  if(!smoke&&focused){int x=0,y=0;const bool pressed=(SDL_GetMouseState(&x,&y)&SDL_BUTTON_LMASK)!=0;if(!pressed){down=false;engine.touch(true,false,0,0);}else if(down&&engine.snapshot().contact)point(x,y);}
  if(smoke&&down&&engine.snapshot().contact){const auto s=engine.snapshot();engine.touch(true,true,s.px,s.py);}
  if(smoke&&loops>=65)panicPhase=true;
  Uint32 queued=SDL_GetQueuedAudioSize(audio);if(started&&queued==0)++empty;
  // At most four 128-sample blocks queued; SDL owns a copy, single engine owner.
  while(queued+sizeof(pcm)<=1024){engine.render(pcm.data(),pcm.size());for(auto s:pcm)if(s){++nonzero;if(panicPhase)++afterPanic;}if(SDL_QueueAudio(audio,pcm.data(),sizeof(pcm))!=0){failed=true;running=false;break;}queued+=sizeof(pcm);}
  if(!started){SDL_PauseAudioDevice(audio,0);started=true;}
  const Uint32 now=SDL_GetTicks();const bool witness=smoke&&(loops==activeLoop||loops==90);
  if(now-lastFrame>=16||witness){lastFrame=now;const auto s=engine.snapshot();panel.capture(s);for(int y=0;y<height;++y)if(!panel.row(y,frame.data()+y*width))failed=true;
   if(s.scene*2+int(s.rub)!=shown){shown=s.scene*2+int(s.rub);const std::string title=std::string("MEMBRANE | ")+materials[s.scene].name+(s.rub?" RUB":" STRIKE")+" | tap material: strike/rub | left grip: stretch | right grip: pin | red / Esc: panic | Q: quit";SDL_SetWindowTitle(window,title.c_str());}
   if(SDL_UpdateTexture(texture,nullptr,frame.data(),width*2)!=0||SDL_RenderClear(renderer)!=0||SDL_RenderCopy(renderer,texture,nullptr,nullptr)!=0){failed=true;running=false;}
   if(witness){if(s.rub!=rubSmoke)failed=true;if(SDL_RenderReadPixels(renderer,nullptr,SDL_PIXELFORMAT_RGB565,readback.data(),width*4)!=0)failed=true;uint64_t h=1469598103934665603ull;for(auto c:readback){h^=c;h*=1099511628211ull;}if(prepareSmoke&&loops==activeLoop&&(s.stretchX==128||s.stretchY==128||!s.pins[0].active))failed=true;if(loops==activeLoop)activeHash=h;else quietHash=h;}
   SDL_RenderPresent(renderer);++frames;
  }
  if(failed)running=false;
  ++loops;SDL_Delay(2);
 }
 clear();engine.render(pcm.data(),pcm.size());for(auto s:pcm)if(s)failed=true;
 if(smoke){std::cout<<"graphical prepared="<<prepareSmoke<<" rub="<<rubSmoke<<" frames="<<frames<<" nonzero_pcm="<<nonzero<<" post_panic_nonzero="<<afterPanic<<" active_hash="<<activeHash<<" quiet_hash="<<quietHash<<" empty_queue_observations="<<empty<<'\n';if(frames<2||nonzero<100||afterPanic||!activeHash||!quietHash||activeHash==quietHash)failed=true;}
 return finish(failed?3:0);
}
