#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace WorkspaceSwipe {
struct Contact{unsigned id;double x,y;};
enum class Phase{None=0,Begin=1,Update=2,Finish=3,Cancel=4};
struct Event{Phase phase=Phase::None;double progress=0;};
class Engine{
 unsigned minimum,maximum;double distance,threshold,last=-1,dx=0,dy=0;
 std::vector<Contact> prior;bool horizontal=false,blocked=false,claimed=false;
public:
 Engine(unsigned low,unsigned high,double full,double start):minimum(low),maximum(high),distance(full),threshold(start){}
 bool Active()const{return horizontal;}
 bool Blocked()const{return blocked;}
 bool Claimed()const{return claimed;}
 double Progress()const{return dx/distance;}
 void Reset(){prior.clear();last=-1;dx=dy=0;horizontal=blocked=claimed=false;}
 Event Cancel(){const bool was=horizontal,owned=claimed;double p=Progress();Reset();blocked=true;claimed=owned;return {was?Phase::Cancel:Phase::None,p};}
 Event Frame(const std::vector<Contact>& points,double time){
  if(!std::isfinite(time))return Cancel();
  if(points.empty()){const bool was=horizontal;double p=Progress();Reset();return {was?Phase::Finish:Phase::None,p};}
  if(blocked)return {};
  if(points.size()<minimum){
   if(horizontal){
    double x=0,y=0;unsigned matching=0;for(auto p:points)for(auto old:prior)if(old.id==p.id){x+=p.x-old.x;y+=p.y-old.y;matching++;break;}
    if(matching){dx+=x/matching;dy+=y/matching;}
    horizontal=false;blocked=true;return {Phase::Finish,std::clamp(Progress(),-1.2,1.2)};
   }
   prior.clear();dx=dy=0;last=time;return {};
  }
  if(points.size()>maximum){if(horizontal)return Cancel();prior.clear();dx=dy=0;last=time;return {};}
  for(size_t i=0;i<points.size();i++){
   if(!std::isfinite(points[i].x)||!std::isfinite(points[i].y))return Cancel();
   for(size_t j=0;j<i;j++)if(points[i].id==points[j].id)return Cancel();
  }
  if(last>=0&&(time<last||time-last>2.5)){if(horizontal)return Cancel();prior.clear();dx=dy=0;}
  if(!horizontal&&!prior.empty()&&prior.size()!=points.size()){prior.clear();dx=dy=0;}
  double x=0,y=0;unsigned matching=0;
  for(auto p:points)for(auto old:prior)if(old.id==p.id){x+=p.x-old.x;y+=p.y-old.y;matching++;break;}
  if(!prior.empty()&&matching!=points.size()&&!(horizontal&&matching>=minimum-1)){if(horizontal)return Cancel();dx=dy=0;}
  else if(matching){dx+=x/matching;dy+=y/matching;}
  prior=points;last=time;
  if(horizontal)return {Phase::Update,std::clamp(Progress(),-1.2,1.2)};
  if(std::abs(dy)>threshold&&std::abs(dy)>std::abs(dx)*1.25){blocked=true;return {};}
  if(std::abs(dx)>=threshold&&std::abs(dx)>std::abs(dy)*1.35){horizontal=claimed=true;return {Phase::Begin,std::clamp(Progress(),-1.2,1.2)};}
  return {};
 }
};
}
