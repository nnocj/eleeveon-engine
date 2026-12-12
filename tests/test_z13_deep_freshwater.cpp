#include "eleeveon/engine/MarineEcology.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::planet;
using namespace eleeveon::engine::planet::marine;
Geo chartPoint(double u,double v){auto f=continentalFrames()[0];auto g=geographic(Planet{},f.center+f.east*(u*f.eastScale)+f.north*(v*f.northScale));g.alt=0;return g;}
int main(){
 Vehicle sub;assert(sub.begin(deepStart,VehicleProfile::DeepSurvey));assert(sub.batteryKWh==480&&sub.oxygenHours==16&&profile(sub.kind).depth==1200);
 assert(sample(deepStart).depth>750);unsigned steps=0;
 for(int i=0;i<14000&&sub.depth<700;++i){sub.step(0,0,1,.05);++steps;assert(sub.depth<=sample(sub.location).depth-Vehicle::clearance+1e-8&&obstacleClear(sub.location));}
 assert(sub.depth>=700&&sub.depth<1200&&sub.batteryKWh<480&&sub.oxygenHours<16);auto reached=sub.depth;assert(sub.blowBallast());
 for(int i=0;i<18000&&sub.depth>.001;++i){sub.step(0,0,0,.05);++steps;assert(obstacleClear(sub.location));}
 assert(sub.depth<.001&&sub.blowAir==.75&&!sub.emergency);
 for(auto o:discoveries()){auto w=sample(o.where);assert(w.navigable()&&o.where.alt-o.radius>=w.bed-1e-8&&o.where.alt+o.radius<=w.surface);assert(!obstacleClear(o.where));auto outside=move(o.where,o.radius+6,0);assert(obstacleClear(outside));}
 // Controlled approach at wreck depth: actual stepping must stop before the solid envelope.
 auto wreck=discoveries()[0];assert(sub.begin(deepStart,VehicleProfile::DeepSurvey));sub.location=move(wreck.where,0,-25);sub.location.alt=wreck.where.alt;sub.depth=sub.targetDepth=-wreck.where.alt;sub.heading=0;
 auto echo=scan(sub);assert(echo.range[4]<40);bool blocked=false;for(int i=0;i<500;++i){if(!sub.step(1,0,0,.05))blocked=true;assert(obstacleClear(sub.location));}assert(blocked&&std::abs(sub.speed)<.1);
 unsigned river=0,branch=0;double last=-1;
 for(int i=0;i<1000;++i){double v=-.35+.00099*i,u=.09*std::sin(5*v)+.035*std::sin(13*v);auto a=geography(chartPoint(u,v));if(a.river||a.lake){assert(a.waterElevation>=last-1e-6);last=a.waterElevation;if(a.river){auto w=sample(chartPoint(u,v));assert(w.water==Water::River&&std::hypot(w.eastCurrent,w.northCurrent)>=.44);++river;}}}
 for(int i=1;i<300;++i){double v=-.42+.66*i/300.,u=.09*std::sin(5*v)+.035*std::sin(13*v)-.21*std::pow((v+.42)/.66,2);auto a=geography(chartPoint(u,v));if(a.river&&a.tributary)++branch;}assert(branch>200&&river>800);
 auto l=sample(lakeStart);assert(l.water==Water::Lake);for(int x=-3;x<=3;++x)for(int y=-3;y<=3;++y){auto w=sample(move(lakeStart,x*1000,y*1000));assert(w.water==Water::Lake&&std::abs(w.surface-l.surface)<1e-9&&std::hypot(w.eastCurrent,w.northCurrent)<1e-9);}
 auto rapid=riverCascade();auto r=sample(rapid);assert(r.water==Water::River&&r.rapids);auto up=sample(riverCascade(.32009)),down=sample(riverCascade(.31995));assert(up.surface-down.surface>18&&up.depth>=4);Vehicle boat;assert(!boat.begin(rapid,false)&&boat.begin(riverCascade(.32009),false));
 std::cout<<"Deep descent "<<reached<<" m and emergency ascent, "<<steps<<" steps; five solid discoveries; wreck collision/sonar; "<<river<<" river and "<<branch<<" tributary samples; 49 lake checks; cascade "<<up.surface-down.surface<<" m\n";
}
