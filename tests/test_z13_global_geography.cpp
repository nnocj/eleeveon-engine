#include "eleeveon/engine/PlanetaryGeography.hpp"
#include "eleeveon/engine/RecoveryWorldAppearance.hpp"
#include "eleeveon/engine/PlanetaryClimate.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::planet;
int main(){
 Planet p;std::array<unsigned,7> counts{};unsigned ice=0,land=0,ocean=0,rivers=0,lakes=0;
 constexpr int rows=240,cols=480;constexpr double total=rows*cols;
 for(int i=0;i<rows;++i)for(int j=0;j<cols;++j){Geo g{std::asin(-1+2*(i+.5)/rows),-pi+2*pi*(j+.5)/cols,0};auto a=geography(g);auto again=geography(g);auto c=surfaceClimate(g);assert(a.continent>=0&&a.continent<=6);assert(a.elevation>=0&&std::isfinite(a.temperature));assert(a.elevation==again.elevation&&a.continent==again.continent);assert(a.land==(a.continent!=0));assert(a.land==c.land&&a.ice==c.ice&&a.elevation==c.elevation);assert(!(a.river||a.lake)||a.land);assert(a.waterElevation>=0);counts[a.continent]++;ice+=a.ice;land+=a.land&&!a.ice;ocean+=!a.land&&!a.ice;rivers+=a.river;lakes+=a.lake;}
 assert(ice+land+ocean==total);assert(std::abs(ice/total-.25)<.01);assert(std::abs(land/total-.30)<.01);assert(std::abs(ocean/total-.45)<.01);for(auto n:counts)assert(n>1000);assert(rivers>0&&lakes>0);
 unsigned inhabited=0;for(auto c:continents){auto a=geography({c.latitude,c.longitude,0});assert(a.continent==c.id);inhabited+=c.inhabited;}assert(inhabited==3);
 for(int i=-89;i<=89;++i){auto a=geography({i*deg,-pi,0}),b=geography({i*deg,pi,0});assert(a.land==b.land&&a.ice==b.ice&&a.continent==b.continent);assert(std::abs(a.elevation-b.elevation)<1e-8);}
 for(double lat:{-pi/2,pi/2}){auto a=geography({lat,0,0});for(int i=-180;i<=180;i+=10){auto b=geography({lat,i*deg,0});assert(a.continent==b.continent&&a.ice==b.ice);assert(std::abs(a.elevation-b.elevation)<1e-8);}}
 // Authoring precision is preserved; compare the exact existing recovery terrain.
 unsigned local=0;for(int x=25;x<region::sideMetres();x+=100)for(int z=25;z<region::sideMetres();z+=100){auto g=atlasToGeo(p,x,z);auto a=geography(g);assert(a.authored&&!a.ice);assert(std::abs(a.elevation-space::recoveryGround(x,z))<.002);auto rgb=geographyColour(a);auto b=space::zevotuSurfaceColour(x,z);auto m=space::planetMaterial(space::homeBody,g.lat,g.lon,1);assert(std::abs(rgb.r-b.r)<1e-8&&std::abs(rgb.g-b.g)<1e-8&&std::abs(rgb.b-b.b)<1e-8);assert(std::abs(m.r-rgb.r)<1e-8&&std::abs(m.g-rgb.g)<1e-8&&std::abs(m.b-rgb.b)<1e-8);++local;}
 for(int x=-12000;x<0;x+=200){auto a=geography(atlasToGeo(p,x,2000));assert(!a.land&&a.elevation==0&&!a.ice);}
 std::cout<<"Equal-area samples "<<total<<" ocean "<<100*ocean/total<<"% land "<<100*land/total<<"% ice "<<100*ice/total<<"%\n"<<"Authored terrain and cross-renderer matches "<<local<<"; rivers "<<rivers<<" lakes "<<lakes<<"\n";
}
