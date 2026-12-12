#include "../src/WorkspaceSwipe.h"
#include <cassert>
#include <cstdio>
using namespace WorkspaceSwipe;
std::vector<Contact> points(int n,double x=0,double y=0){std::vector<Contact> r;for(int i=0;i<n;i++)r.push_back({unsigned(i),10.+i*8+x,20.+y});return r;}
int main(){
 for(int n:{3,4}){Engine e(3,4,45,3);assert(e.Frame(points(n),0).phase==Phase::None);auto start=e.Frame(points(n,-4),.02);assert(start.phase==Phase::Begin&&start.progress<0);auto update=e.Frame(points(n,-20),.04);assert(update.phase==Phase::Update&&update.progress<start.progress);auto end=e.Frame({},.06);assert(end.phase==Phase::Finish&&end.progress==update.progress);assert(!e.Active());}
 Engine e(3,4,45,3);e.Frame(points(3),0);assert(e.Frame(points(3,0,-12),.02).phase==Phase::None);assert(e.Frame(points(3,20,-12),.04).phase==Phase::None);e.Frame({},.06);
 e.Frame(points(3),1);e.Frame(points(3,5),1.02);assert(e.Frame(points(4,8),1.04).phase==Phase::Update);assert(e.Frame(points(3,10),1.06).phase==Phase::Update);assert(e.Frame(points(2,10),1.08).phase==Phase::Finish);assert(e.Blocked()&&e.Claimed());assert(e.Frame(points(1,10),1.1).phase==Phase::None);assert(e.Frame({},1.12).phase==Phase::None);assert(!e.Blocked());
 e.Frame(points(3),2);e.Frame(points(3,5),2.02);assert(e.Frame(points(3,5),2.4).phase==Phase::Update);assert(e.Frame(points(3,9),5.0).phase==Phase::Cancel);e.Reset();
 e.Frame(points(3),3);e.Frame(points(3,5),3.02);auto bad=points(3,10);bad[1].id=bad[0].id;assert(e.Frame(bad,3.04).phase==Phase::Cancel);e.Reset();
 e.Frame(points(3),4);e.Frame(points(3,10),4.02);assert(e.Frame(points(3,2),4.04).progress<.1);assert(e.Frame({},4.06).phase==Phase::Finish);
 Engine mouse(2,2,650,24);mouse.Frame(points(2),0);assert(mouse.Frame(points(2,60),.02).phase==Phase::Begin);assert(mouse.Frame(points(2,300),.04).progress>.4);assert(mouse.Frame(points(1,300),.06).phase==Phase::Finish);assert(mouse.Frame({},.08).phase==Phase::None);
 Engine one(2,2,650,24);one.Frame(points(1),0);assert(one.Frame(points(1,500),.02).phase==Phase::None);
 puts("PASS: continuous 3/4-finger and Magic Mouse motion, progress/reversal/release, vertical exclusion, contact changes, stale input, invalid IDs, one-finger preservation");
}
