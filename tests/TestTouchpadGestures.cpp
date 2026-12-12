#include "../src/TouchpadGestureEngine.h"
#include <cassert>
#include <cstdio>
using namespace TouchpadGestures;
std::vector<Contact> points(int n,double x=0,double y=0){std::vector<Contact> p;for(int i=0;i<n;i++)p.push_back({unsigned(i),30.+i*8+x,25.+y});return p;}
int main(){for(int n:{3,4}){
 Engine e;assert(e.Frame(points(n),0)==Action::None);assert(e.Frame(points(n,0,-7),20)==Action::Overview);assert(e.Frame(points(n,0,-15),40)==Action::None);
 e.Frame({},50);e.Frame(points(n),60);assert(e.Frame(points(n,-9),80)==Action::Next);
 e.Frame({},90);e.Frame(points(n),100);assert(e.Frame(points(n,9),120)==Action::Previous);
 e.Frame({},130);e.Frame(points(n),140);assert(e.Frame(points(n,0,7),160)==Action::CloseOverview);
 }
 Engine e;assert(e.Frame(points(2),0)==Action::None);assert(e.Frame(points(2,-40),20)==Action::None);
 e.Frame(points(3),30);assert(e.Frame(points(4,20),40)==Action::None);assert(e.Frame(points(4,20,-7),60)==Action::Overview);
 e.Frame({},70);e.Frame(points(3),80);assert(e.Frame(points(3,0,-30),300)==Action::None); // stale frame must not trigger
 e.Reset();e.Frame(points(3),0);assert(e.Frame(points(3,7,7),20)==Action::None); // diagonal noise
 auto bad=points(3);bad[1].id=bad[0].id;assert(e.Frame(bad,30)==Action::None);
 puts("PASS: three/four contacts, all directions, single action, release, count change, timeout, diagonal, invalid ID");
}
