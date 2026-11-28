#include "common/corpus.hpp"
#include "vocalis/core.hpp"
#include "phonogrid/core.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace ttsart;

static void require(bool ok,const char* what){
    if(!ok){std::cerr<<"CORPUS FAIL: "<<what<<"\n";std::exit(2);}
}
static void write_wav(const char* path,const std::vector<std::int16_t>& pcm){
    std::ofstream f(path,std::ios::binary);std::array<std::uint8_t,44> h{};
    write_wav_header(h.data(),std::uint32_t(pcm.size()));
    f.write(reinterpret_cast<const char*>(h.data()),h.size());
    f.write(reinterpret_cast<const char*>(pcm.data()),std::streamsize(pcm.size()*sizeof(std::int16_t)));
}
static bool nonzero(const std::vector<std::int16_t>& pcm,std::size_t first,std::size_t count){
    const auto end=std::min(pcm.size(),first+count);
    return std::any_of(pcm.begin()+std::ptrdiff_t(first),pcm.begin()+std::ptrdiff_t(end),[](auto v){return v!=0;});
}

int main(){
    constexpr std::size_t item_samples=kRate*2u;
    constexpr std::size_t gap_samples=kRate/10u;
    std::vector<std::int16_t> vocal_pcm,grid_pcm;
    vocal_pcm.reserve(kCommonFirstWaveCorpus.size()*(item_samples+gap_samples));
    grid_pcm.reserve(kCommonFirstWaveCorpus.size()*(item_samples+gap_samples));

    unsigned valid=0,truncated=0,partial=0;
    for(const auto& item:kCommonFirstWaveCorpus){
        const ParseResult parsed=item.mode==CorpusMode::Text?
            parse_text_detailed(item.payload,true):parse_phonetic_detailed(item.payload,false);
        require(parsed.phrase.count>0,"common corpus item produced no phones");
        require(parsed.outcome==ParseOutcome::Valid||parsed.outcome==ParseOutcome::Truncated||
                parsed.outcome==ParseOutcome::AcceptedPartial,"common corpus item rejected");
        if(parsed.outcome==ParseOutcome::Valid)++valid;
        else if(parsed.outcome==ParseOutcome::Truncated)++truncated;
        else ++partial;

        vocalis::Engine vocal;
        vocalis::Control vc{};
        vc.panic=false;vc.autoplay=true;vc.gate=true;vc.phrase_loop=false;
        vc.pitch_hz=(std::string(item.id)=="pitched-vowels-high")?220:
                    (std::string(item.id)=="pitched-vowels-low")?95:145;
        std::vector<std::int16_t> v(item_samples);
        for(std::size_t p=0;p<v.size();p+=kBlock)
            vocal.render(vc,parsed.phrase,v.data()+p,std::min<std::size_t>(kBlock,v.size()-p));
        require(nonzero(v,0,v.size()),"VOCALIS common corpus item silent");
        vocal_pcm.insert(vocal_pcm.end(),v.begin(),v.end());
        vocal_pcm.insert(vocal_pcm.end(),gap_samples,0);

        phonogrid::Grid g=phonogrid::factory_grid();
        const auto imported=phonogrid::import_phrase(g,parsed);
        require(imported.accepted>0&&g.used_steps>0,"PHONOGRID common corpus import empty");
        phonogrid::Engine grid;
        phonogrid::Control gc{};
        gc.panic=false;gc.play=true;gc.loop=false;gc.restart_revision=1;
        gc.base_pitch_hz=(std::string(item.id)=="pitched-vowels-high")?220:
                         (std::string(item.id)=="pitched-vowels-low")?95:145;
        std::vector<std::int16_t> q(item_samples);
        for(std::size_t p=0;p<q.size();p+=kBlock)
            grid.render(gc,g,q.data()+p,std::min<std::size_t>(kBlock,q.size()-p));
        require(nonzero(q,0,q.size()),"PHONOGRID common corpus item silent");
        grid_pcm.insert(grid_pcm.end(),q.begin(),q.end());
        grid_pcm.insert(grid_pcm.end(),gap_samples,0);
    }

    write_wav("vocalis-common-corpus.wav",vocal_pcm);
    write_wav("phonogrid-common-corpus.wav",grid_pcm);
    std::cout<<"COMMON CORPUS PASS items="<<kCommonFirstWaveCorpus.size()
             <<" valid="<<valid<<" truncated="<<truncated<<" partial="<<partial
             <<" vocal_samples="<<vocal_pcm.size()<<" grid_samples="<<grid_pcm.size()<<"\n";
    return 0;
}
