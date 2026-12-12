#include "eleeveon/engine/ArchitectureCollision.hpp"
#include "eleeveon/engine/ArchitectureDetail.hpp"
#include <cassert>
using namespace eleeveon::architecture;
int main(){auto a=catalog.front();a.form=Form::Courtyard;auto v=volumes(a,20,20,10);assert(!containsSolid(v,0,1,0));assert(containsSolid(v,-8,1,0));assert(!containsSolid(v,-8,20,0));assert(containsSolid(v,-10.1f,1,0,.2f));a.form=Form::Rectangular;a.balcony=true;eleeveon::modular::Properties p;p.width=20;p.depth=20;p.height=8;p.floors=2;auto mesh=detailMesh(a,p);bool rail=false;for(auto t:mesh)rail|=t.kind==PartKind::Railing;assert(rail);DetailStyle s;s.railings=false;for(auto t:detailMesh(a,p,s))assert(t.kind!=PartKind::Railing);}
