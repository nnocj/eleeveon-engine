#include "eleeveon/math/Math.hpp"
#include "eleeveon/math/Frames.hpp"
#include "eleeveon/physics/Units.hpp"
#include "eleeveon/physics/PointMass.hpp"
#include "eleeveon/components/Assembly.hpp"
#include "eleeveon/simulation/Scheduler.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace eleeveon;
void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
void near(double a,double b){check(std::abs(a-b)<1e-9,"numeric mismatch");}
void nearVec(math::Vec3 a,math::Vec3 b){near(a.x,b.x);near(a.y,b.y);near(a.z,b.z);}
template<class F>void reject(F f){bool caught=false;try{f();}catch(const std::exception&){caught=true;}check(caught,"expected rejection");}
int main(int argc,char** argv){try{
 using namespace math;using namespace physics;
 check(argc==2,"assembly directory argument");
 near(Vec3{3,4,0}.norm(),5);nearVec(Vec3{1,0,0}.cross({0,1,0}),{0,0,1});near(Vec3{1,2,3}.dot({4,5,6}),32);near(Vec3{3,4,0}.normalized().norm(),1);reject([]{Vec3{}.normalized();});reject([]{Quaternion{0,0,0,0}.normalized();});
 auto q=Quaternion::axisAngle({0,0,1},pi/2);nearVec(q.rotate({1,0,0}),{0,1,0});auto t=Transform{{10,20,30},q};auto u=Transform{{2,3,4},Quaternion::axisAngle({1,0,0},pi/3)};Vec3 p{1,2,3};nearVec((t*u).point(p),t.point(u.point(p)));nearVec(t.inverse().point(t.point(p)),p);nearVec(Mat4::rigid(t).point(p),t.point(p));
 Frames f;f.addRoot("world");f.add("building","world",t);f.add("room","building",u);f.addRoot("other");nearVec(f.between("room","world").point(p),(t*u).point(p));nearVec(f.between("world","room").point((t*u).point(p)),p);nearVec(f.between("building","room").point(u.point(p)),p);reject([&]{f.between("room","other");});reject([&]{f.add("world","room",{});});reject([&]{f.add("missing","unknown",{});});
 near(convert(1,"km","m"),1000);near(convert(36,"km/h","m/s"),10);near(convert(1,"ft","m"),.3048);near(convert(32,"degF","degC"),0);near(convert(100,"degC","K"),373.15);near(convert(180,"deg","rad"),pi);near(convert(1,"kWh","J"),3600000);reject([]{convert(1,"m","s");});reject([]{quantity(-1,"K");});reject([]{quantity(1,"bad");});reject([]{quantity(std::numeric_limits<double>::infinity(),"N");});
 auto a=components::loadAssembly(argv[1],"demo",components::mechanicalRegistry());check(a.entities().size()==2&&a.components().size()==2&&a.connections().size()==1,"assembly size");near(a.component("body").properties.at("mass").si,2);check(a.entities().at("cart").parent=="bench","entity parent");reject([&]{a.addEntity({"bench","cart"});});reject([&]{a.addEntity({"bad","missing"});});reject([&]{a.connect({"motor","force"},{"body","force"});});reject([&]{a.connect({"body","force"},{"motor","force"});});reject([&]{a.addComponent({"invalid","cart","point-mass",{{"mass",quantity(-2,"kg")},{"position",quantity(0,"m")},{"velocity",quantity(0,"m/s")}}});});reject([&]{a.addComponent({"invalid","cart","point-mass",{{"mass",quantity(2,"m")},{"position",quantity(0,"m")},{"velocity",quantity(0,"m/s")}}});});reject([&]{components::loadAssembly(argv[1],"missing",components::mechanicalRegistry());});
 auto heavy=components::loadAssembly(argv[1],"heavy-demo",components::mechanicalRegistry());near(heavy.component("heavy-body").properties.at("mass").si,4);
 components::Assembly graph;graph.registerType("src",{{},{{"out",{components::Direction::Output,Dimension::Voltage}}}});graph.registerType("sink",{{},{{"in",{components::Direction::Input,Dimension::Current}}}});graph.addEntity({"root",""});graph.addComponent({"src","root","src",{}});graph.addComponent({"sink","root","sink",{}});reject([&]{graph.connect({"src","out"},{"sink","in"});});
 simulation::Scheduler s(60);PointMass mass{2,0,0};unsigned count=0;double elapsed=0;s.add("body",1,[&](double dt){mass.step(10,dt);});s.add("sample",6,[&](double dt){++count;elapsed+=dt;});for(int i=0;i<120;++i)s.step();near(s.seconds(),2);near(mass.positionM,10);near(mass.velocityMps,10);near(elapsed,2);check(count==20,"multirate count");reject([&]{s.add("later",1,[](double){});});reject([]{simulation::Scheduler bad(0);});simulation::Scheduler bad(60);bad.add("fail",1,[](double){throw std::runtime_error("fault");});reject([&]{bad.step();});check(bad.faulted()&&bad.ticks()==0,"scheduler fault");reject([&]{bad.step();});
 PointMass negative{0,0,0};reject([&]{negative.step(10,1);});PointMass reverse{2,5,3};reverse.step(-4,2);near(reverse.positionM,7);near(reverse.velocityMps,-1);
 std::cout<<"PASS: native math, transforms, frames, SI units, typed component graph, multirate scheduling and analytic point mass\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
