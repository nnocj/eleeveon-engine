#include "eleeveon/engine/ArchitectureDetail.hpp"
#include <cassert>
int main(){using namespace eleeveon::architecture;auto r=registry();for(auto a:catalog){auto p=r.instantiate(a.id,a.id).properties;auto mesh=detailMesh(a,p);assert(!mesh.empty());bool roof=false,door=false;for(auto t:mesh){roof|=t.kind==PartKind::Roof;door|=t.kind==PartKind::Door;for(auto v:{t.a,t.b,t.c})assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z));}assert(roof&&door);DetailStyle s;s.wall={1,2,3,255};auto changed=detailMesh(a,p,s);assert(changed.size()==mesh.size());assert(changed.front().color.r==1);}}
