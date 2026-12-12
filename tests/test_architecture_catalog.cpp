#include "eleeveon/engine/ArchitectureCatalog.hpp"
#include <cassert>
#include <set>
int main(){using namespace eleeveon::architecture;auto r=registry();assert(r.size()==102);std::set<std::string> ids;std::set<Form> forms;for(auto a:catalog){assert(ids.insert(a.id).second);forms.insert(a.form);auto i=r.instantiate(a.id,a.id);auto v=volumes(a,i.properties.width,i.properties.depth,i.properties.height);assert(!v.empty());for(auto b:v)assert(b.width>0&&b.depth>0&&b.height>0&&std::isfinite(b.yaw));}assert(forms.size()==10);bool rejected=false;try{volumes(catalog[0],0,1,1);}catch(const std::invalid_argument&){rejected=true;}assert(rejected);}
