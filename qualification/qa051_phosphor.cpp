#define main original_phosphor_main
#include "desktop.cpp"
#undef main
#include <cstdlib>
static void need(bool x,const char* what){if(!x){std::cerr<<what<<'\n';std::exit(1);}}
int main(){
 SDL_SetMainReady();need(SDL_Init(SDL_INIT_VIDEO)==0,"SDL init");
 const char* driver=SDL_GetCurrentVideoDriver();need(driver&&std::strcmp(driver,"dummy")&&std::strcmp(driver,"offscreen"),"real video driver");
 SDL_Window* w=SDL_CreateWindow("QA051 PHOSPHOR",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,640,480,0);
 need(w!=nullptr,"window");auto* r=SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE);need(r!=nullptr,"renderer");
 auto* t=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,320,240);need(t!=nullptr,"texture");
 bool running=true;uint64_t now=0;session.advance(now);std::array<int16_t,800> pcm{};
 auto ptr=[&](Uint32 kind,int x,int y){SDL_Event e{};e.type=kind;if(kind==SDL_MOUSEMOTION){e.motion.state=SDL_BUTTON_LMASK;e.motion.x=x*2;e.motion.y=y*2;}else{e.button.button=SDL_BUTTON_LEFT;e.button.x=x*2;e.button.y=y*2;}event(w,e,running);};
 auto tap=[&](int x,int y){ptr(SDL_MOUSEBUTTONDOWN,x,y);ptr(SDL_MOUSEBUTTONUP,x,y);};
 auto block=[&](){now+=33334;session.advance(now);audio(nullptr,reinterpret_cast<Uint8*>(pcm.data()),int(sizeof(pcm)));return std::count_if(pcm.begin(),pcm.end(),[](auto v){return v!=0;});};
 for(int start=0;start<3;++start){
  tap(10,10);ptr(SDL_MOUSEBUTTONDOWN,120,100);
  int sound=0;for(int i=0;i<4;++i)sound+=block();need(sound>0,"audible precondition");
  if(start==0)ptr(SDL_MOUSEMOTION,160,230);
  else{ptr(SDL_MOUSEBUTTONUP,120,100);ptr(SDL_MOUSEBUTTONDOWN,start==1?10:100,start==1?230:10);}
  need(!session.visual().muted(),"pre-panic state");auto reset=session.visual().audio_control().reset;
  ptr(SDL_MOUSEMOTION,280,230);need(session.visual().muted(),"held motion panic");need(session.visual().audio_control().reset==reset+1,"one reset");
  for(int i=0;i<4;++i){ptr(SDL_MOUSEMOTION,280,230);need(block()==0,"held panic silence");}
  ptr(SDL_MOUSEMOTION,10,10);ptr(SDL_MOUSEMOTION,120,100);need(block()==0&&session.visual().muted(),"held inhibition");
  need(session.visual().audio_control().reset==reset+1,"no repeated reset");
  ptr(SDL_MOUSEBUTTONUP,120,100);tap(10,10);ptr(SDL_MOUSEBUTTONDOWN,120,100);
  sound=0;for(int i=0;i<4;++i)sound+=block();need(sound>0&&!session.visual().muted(),"fresh restart");
  ptr(SDL_MOUSEBUTTONUP,120,100);need(render(r,t),"actual render");SDL_RenderPresent(r);
  std::cout<<"QA051 graphical path "<<start<<" PASS\n";
 }
 session.panic();SDL_DestroyTexture(t);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return 0;
}
