#pragma once
#include <array>
#include <cstdint>
namespace phosphor {
struct PanelLabel { int x,y; const char* text; };
inline constexpr std::array<PanelLabel,9> panel_labels{{
 {2,5,"Ember"},{56,5,"Glacial"},{109,5,"Orchid"},
 {162,5,"Verdure"},{216,5,"Brass"},{269,5,"After"},
 {4,225,"Freeze"},{124,225,"Clear"},{244,225,"Panic"}
}};
// One display operation per service call, with all labels belonging to the
// same completed strip frame. No display work in the audio service.
class PanelWork {
 int scan_=240;
 unsigned label_=panel_labels.size();
 uint64_t frame_at_=0;
public:
 static constexpr int rows=4;
 template<class Capture,class Strip,class Label>
 bool step(uint64_t now,Capture capture,Strip strip,Label label){
  if(scan_==240&&label_<panel_labels.size()){
   label(panel_labels[label_++]);return true;
  }
  if(scan_==240){
   if(now<frame_at_||now-frame_at_<66667)return true;
   capture();scan_=0;frame_at_=now;label_=0;
  }
  if(!strip(scan_,rows))return false;
  scan_+=rows;return true;
 }
};
}
