#include "eleeveon/engine/EnvironmentalObjects.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){for(int i=0;i<int(StreetKind::Count);++i){auto boxes=streetGeometry(StreetKind(i));assert(!boxes.empty());for(auto b:boxes){assert(b.w>0&&b.h>0&&b.d>0&&b.material<6);assert(b.y-b.h/2>=-.001f);}}for(unsigned seed=0;seed<100;++seed)assert(!streetGeometry(roadsideKind(seed)).empty());auto p=roadsidePoint({0,0},{100,0},.5f,20);assert(p.x==50&&p.z==20);auto q=roadsidePoint({0,0},{0,100},.5f,-20);assert(q.x==20&&q.z==50);}
