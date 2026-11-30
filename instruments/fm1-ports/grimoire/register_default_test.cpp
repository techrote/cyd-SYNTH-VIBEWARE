#define grimoire baseline
#include "predecessor_core.hpp"
#undef grimoire
#include "core.hpp"
#include <cassert>
#include <iostream>
int main(){std::uint64_t n=0,p=0;for(int m=0;m<3;++m){baseline::Engine a;grimoire::Engine b;a.material(m);b.material(m);for(int t=0;t<800;++t){if(t==0){a.start_orbit();b.start_orbit();}if(t==100){a.speed(2);b.speed(2);}if(t==200){a.direction(-1);b.direction(-1);}if(t==300){a.down({16,100});b.down({16,100});}if(t>=301&&t<400){int x=(t-300)*127/100,y=115-(t-300);a.move({x,y});b.move({x,y});}if(t==400){a.up();b.up();}if(t==600){a.stop_orbit();b.stop_orbit();}if(t==650){a.down({88,90});b.down({88,90});}if(t==700){a.panic();b.panic();}for(int j=0;j<240;++j){assert(a.sample()==b.sample());++n;}if(t%50==0){std::array<std::uint16_t,320> ar{},br{};for(int y=0;y<240;++y){baseline::row(a.snapshot(),y,ar.data());grimoire::row(b.snapshot(),y,br.data());assert(ar==br);p+=320;}}}}std::cout<<"PASS default "<<n<<" exact PCM and "<<p<<" exact RGB565 pixels against pinned predecessor\n";}
