// Offline-only bounded page render. Legacy fixed-window specimens are unchanged.
#include "../tts-articulation/common/corpus.hpp"
#include "../tts-articulation/vocalis/core.hpp"
#include "../tts-articulation/phonogrid/core.hpp"
#include "../tts-articulation-003/core.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using namespace ttsart;
using PCM=std::vector<std::int16_t>;
static void require(bool ok,const char* why){if(!ok){std::cerr<<why<<'\n';std::exit(2);}}
static ParseResult parse(const std::string& s,CorpusMode mode){
    return mode==CorpusMode::Text?parse_text_detailed(s.c_str(),false):parse_phonetic_detailed(s.c_str(),false);
}
static bool valid(const ParseResult& p){return p.outcome==ParseOutcome::Valid&&p.phrase.count;}
static std::vector<std::string> pages(const CorpusItem& item){
    const std::string text=item.payload;
    require(text.size()<=512,"offline input bound");
    const auto original=parse(text,item.mode);
    if(valid(original))return {text};
    require(original.outcome==ParseOutcome::Truncated,"unsupported full input");
    std::istringstream input(text);std::string word,current;std::vector<std::string> result;
    while(input>>word){
        const std::string candidate=current.empty()?word:current+" "+word;
        const auto p=parse(candidate,item.mode);
        if(valid(p))current=candidate;
        else{
            require(p.outcome==ParseOutcome::Truncated&&!current.empty(),"page split rejected");
            result.push_back(current);current=word;
            require(valid(parse(current,item.mode)),"word exceeds page or unsupported");
        }
        require(result.size()<16,"offline page bound");
    }
    if(!current.empty())result.push_back(current);
    require(!result.empty()&&result.size()<=16,"empty/excess page plan");
    std::istringstream original_words(text),reconstructed;
    std::string combined;for(const auto& page:result){if(!combined.empty())combined+=" ";combined+=page;}
    reconstructed.str(combined);std::string a,b;
    while(original_words>>a){require(bool(reconstructed>>b)&&a==b,"lost/reordered source word");}
    require(!(reconstructed>>b),"extra source word");
    return result;
}
static bool active(const PCM& x){return std::any_of(x.begin(),x.end(),[](auto s){return s!=0;});}
template<class Render>
static PCM render(std::size_t n,Render fn){
    require(n>0&&n<=48u*600u*24u,"bounded render length");
    PCM out(n+kBlock);
    for(std::size_t i=0;i<out.size();i+=kBlock)fn(out.data()+i,std::min<std::size_t>(kBlock,out.size()-i));
    require(std::all_of(out.begin()+n,out.end(),[](auto s){return s==0;}),"nonzero after full plan");
    out.resize(n);require(active(out),"silent accepted plan");return out;
}
static void append(PCM& to,const PCM& from){to.insert(to.end(),from.begin(),from.end());}
static void wav(const char* name,const PCM& pcm){
    require(pcm.size()<30000000u,"offline total bound");
    std::ofstream f(name,std::ios::binary);std::array<std::uint8_t,44> h{};
    write_wav_header(h.data(),std::uint32_t(pcm.size()));
    f.write(reinterpret_cast<const char*>(h.data()),h.size());
    f.write(reinterpret_cast<const char*>(pcm.data()),std::streamsize(pcm.size()*2));
    f.close();require(bool(f),"wav write");
}
int main(){
    PCM vocals,grids,spectra;std::ofstream report("complete-corpus.tsv");
    report<<"id\tlegacy_outcome\tpages\tphones\tvocal_samples\tgrid_samples\tspectral_samples\n";
    require(bool(report),"report open");
    unsigned truncated=0;
    for(const auto& item:kCommonFirstWaveCorpus){
        const auto legacy=parse(item.payload,item.mode);
        truncated+=legacy.outcome==ParseOutcome::Truncated;
        const auto plan=pages(item);unsigned tokens=0;PCM v,g,s;
        const unsigned pitch=std::string(item.id)=="pitched-vowels-high"?220:std::string(item.id)=="pitched-vowels-low"?95:145;
        for(const auto& page:plan){
            const auto p=parse(page,item.mode);require(valid(p),"nonvalid page");
            tokens+=p.phrase.count;
            std::size_t vn=0;
            for(unsigned i=0;i<p.phrase.count;++i)vn+=std::max(1u,unsigned(p.phrase.token[i].ms)*kRate/1000u);
            vocalis::Engine ve;vocalis::Control vc{};vc.autoplay=true;vc.gate=true;vc.panic=false;vc.phrase_loop=false;vc.pitch_hz=std::uint16_t(pitch);
            append(v,render(vn,[&](auto* out,std::size_t n){ve.render(vc,p.phrase,out,n);}));
            phonogrid::Grid grid{};auto admission=phonogrid::import_phrase(grid,p);
            require(!admission.truncated&&admission.accepted==p.phrase.count,"grid admission");
            phonogrid::Control gc{};gc.play=true;gc.loop=false;gc.panic=false;gc.restart_revision=1;gc.base_pitch_hz=std::uint16_t(pitch);
            std::size_t gn=0;for(unsigned i=0;i<grid.used_steps;++i)gn+=(60u+unsigned(grid.step[i].duration)*400u/255u)*kRate/1000u;
            phonogrid::Engine ge;append(g,render(gn,[&](auto* out,std::size_t n){ge.render(gc,grid,out,n);}));
            require(ge.playback_state()==phonogrid::PlaybackState::Completed,"grid completion");
            tts3::Spectral se;require(se.import(page.c_str(),item.mode==CorpusMode::Phonemes)&&se.outcome==ParseOutcome::Valid&&se.requested.count==p.phrase.count,"spectral admission");
            std::size_t sn=0;for(unsigned i=0;i<se.requested.count;++i){if(pitch!=145)se.pitch(i,pitch);sn+=unsigned(se.requested.cells[i].ms)*24u;}
            se.start();append(s,render(sn,[&](auto* out,std::size_t n){se.render(out,n);}));
            require(se.state==tts3::State::Completed,"spectral completion");
            // Explicit page-boundary pause and voice reset: not continuous unbounded prosody.
            v.insert(v.end(),kRate*70/1000,0);g.insert(g.end(),kRate*70/1000,0);s.insert(s.end(),kRate*70/1000,0);
        }
        report<<item.id<<'\t'<<parse_outcome_name(legacy.outcome)<<'\t'<<plan.size()<<'\t'<<tokens<<'\t'<<v.size()<<'\t'<<g.size()<<'\t'<<s.size()<<'\n';
        append(vocals,v);append(grids,g);append(spectra,s);
        vocals.insert(vocals.end(),kRate/10,0);grids.insert(grids.end(),kRate/10,0);spectra.insert(spectra.end(),kRate/10,0);
    }
    require(truncated==4,"legacy truncation count changed");
    for(const char* input:{"","123","\xc3\xa9"}){
        const auto p=parse_text_detailed(input,false);
        require(!p.phrase.count&&p.outcome!=ParseOutcome::Valid,"unsupported accepted");
        std::array<std::int16_t,kBlock> a{};a.fill(123);
        vocalis::Engine ve;vocalis::Control vc{};vc.panic=false;vc.autoplay=true;vc.gate=true;ve.render(vc,p.phrase,a.data(),a.size());
        require(std::all_of(a.begin(),a.end(),[](auto x){return x==0;}),"vocal unsupported not silent");
        phonogrid::Grid grid{};phonogrid::import_phrase(grid,p);phonogrid::Engine ge;phonogrid::Control gc{};gc.panic=false;gc.play=true;ge.render(gc,grid,a.data(),a.size());
        require(std::all_of(a.begin(),a.end(),[](auto x){return x==0;}),"grid unsupported not silent");
        tts3::Spectral se;require(!se.import(input,false),"spectral unsupported accepted");se.render(a.data(),a.size());
        require(std::all_of(a.begin(),a.end(),[](auto x){return x==0;}),"spectral unsupported not silent");
    }
    report.close();require(bool(report),"receipt write");
    wav("vocalis-complete-paged.wav",vocals);wav("phonogrid-complete-paged.wav",grids);wav("spectral-complete-paged.wav",spectra);
    std::cout<<"17 bounded source-complete page plans; legacy truncated="<<truncated<<"; no intelligibility or continuous-prosody claim; XENOLALIA symbolic ecology N/A\n";
}
