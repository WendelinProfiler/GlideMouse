#pragma once
#include <array>
#include <cmath>
#include <vector>
namespace TouchpadGestures {
struct Contact { unsigned id; double x,y; }; // millimetres, from the HID descriptor
enum class Action {None,Overview,Previous,Next,CloseOverview};
class Engine {
 std::array<Contact,16> previous{};
 std::array<bool,16> seen{};
 double last=0,dx=0,dy=0;
 size_t count=0;
 bool fired=false;
public:
 Action Frame(const std::vector<Contact>& points,double time){
  if(!std::isfinite(time))return Action::None;
  if(points.size()<3||points.size()>4){Reset();last=time;return Action::None;}
  std::array<bool,16> now{};for(auto p:points){if(p.id>=16||now[p.id]||!std::isfinite(p.x)||!std::isfinite(p.y)){Reset();return Action::None;}now[p.id]=true;}
  if(time<last||time-last>150){Reset();}
  double x=0,y=0;unsigned matching=0;
  for(auto p:points)if(seen[p.id]){x+=p.x-previous[p.id].x;y+=p.y-previous[p.id].y;matching++;}
  if(count==points.size()&&matching==points.size()){dx+=x/matching;dy+=y/matching;}else{dx=dy=0;}
  seen=now;for(auto p:points)previous[p.id]=p;count=points.size();last=time;
  if(fired)return Action::None;
  if(std::abs(dx)>=8&&std::abs(dx)>std::abs(dy)*1.35){fired=true;return dx>0?Action::Previous:Action::Next;}
  if(std::abs(dy)>=6&&std::abs(dy)>std::abs(dx)*1.35){fired=true;return dy<0?Action::Overview:Action::CloseOverview;}
  return Action::None;
 }
 void Reset(){seen={};count=0;dx=dy=0;fired=false;}
};
}
