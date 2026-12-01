#include "wave_lifetime.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>
static void require(bool b){if(!b)std::abort();}
int main(){
    unsigned cases=0;
    for(unsigned prepared=0;prepared<=4;++prepared){
        for(unsigned fail=0;fail<(1u<<(prepared+2));++fail){
            std::vector<unsigned> order;
            auto r=tts_delivery::cleanup(prepared,[&]{order.push_back(0);return !(fail&1);},
                [&](std::size_t i){order.push_back(unsigned(i)+1);return !(fail&(2u<<i));},
                [&]{order.push_back(prepared+1);return !(fail&(2u<<prepared));});
            require(order.size()==prepared+2);
            for(unsigned i=0;i<order.size();++i)require(order[i]==i);
            require(r.reset_ok==!(fail&1));
            require(r.unprepare_ok==!(fail&((1u<<(prepared+1))-2u)));
            require(r.close_ok==!(fail&(2u<<prepared)));
            require(r.ok()==(fail==0));++cases;
        }
    }
    std::printf("cleanup callback model PASS cases=%u (not WinMM execution)\n",cases);
}
