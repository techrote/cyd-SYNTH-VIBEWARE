#define main original_grimoire_main
#include "windows.cpp"
#undef main
#include <cstdlib>
static void need(bool v,const char* m){if(!v){std::cerr<<m<<'\n';std::exit(1);}}
static int audible(){int n=0;for(int i=0;i<1024;++i)n+=engine.sample()!=0;return n;}
int main(){
 smoke=true;
 WNDCLASSA wc{};wc.lpfnWndProc=wnd;wc.hInstance=GetModuleHandleA(nullptr);wc.lpszClassName="QA049Grimoire";
 need(RegisterClassA(&wc)!=0,"register");
 HWND h=CreateWindowA(wc.lpszClassName,"QA049 exact production window",WS_OVERLAPPEDWINDOW,0,0,660,530,nullptr,nullptr,wc.hInstance,nullptr);
 need(h!=nullptr,"window");ShowWindow(h,SW_SHOW);UpdateWindow(h);
 RECT r{};GetClientRect(h,&r);
 auto msg=[&](UINT m,int x,int y){SendMessage(h,m,m==WM_LBUTTONUP?0:MK_LBUTTON,MAKELPARAM((x*r.right+width-1)/width,(y*r.bottom+height-1)/height));};
 auto tap=[&](int x,int y){msg(WM_LBUTTONDOWN,x,y);msg(WM_LBUTTONUP,x,y);};
 for(bool toolbar:{false,true}){
  touch.cancel();msg(WM_LBUTTONDOWN,210,10);
  if(toolbar){msg(WM_LBUTTONUP,210,10);msg(WM_LBUTTONDOWN,240,220);}
  need(audible()>0,"precondition sound");
  msg(WM_MOUSEMOVE,300,10);need(engine.snapshot().muted&&audible()==0,"held panic");
  msg(WM_MOUSEMOVE,160,100);msg(WM_LBUTTONDOWN,160,100);need(audible()==0,"held inhibition");
  msg(WM_LBUTTONUP,160,100);msg(WM_LBUTTONDOWN,160,100);need(audible()>0,"fresh restart");
  msg(WM_LBUTTONUP,160,100);InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);
  std::cout<<(toolbar?"toolbar":"orbit")<<" graphical held panic PASS\n";
 }
 touch.cancel();bool initial=engine.snapshot().reference;tap(20,10);tap(20,10);need(engine.snapshot().reference!=initial,"register toggles");tap(20,10);tap(20,10);need(engine.snapshot().reference==initial,"register restores");need(paints>=3&&!failed,"real paints");DestroyWindow(h);return 0;
}
