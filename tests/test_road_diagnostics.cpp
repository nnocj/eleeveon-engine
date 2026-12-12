#include "eleeveon/engine/RoadDiagnostics.hpp"
#include <cassert>
using namespace eleeveon::engine;
RoadSurface make(std::vector<Point2> p,float h){RoadSurface r;r.sections=roadSections(p);r.width=40;r.heights.assign(r.sections.size(),h);return r;}
int main(){auto a=make({{0,-300},{0,300}},0),b=make({{-300,0},{300,0}},2);auto d=inspectRoadProfiles({a,b},{0,1},{.08f,.08f});assert(d.lowClearance>0);assert(d.disconnectedEnds==4);std::vector<RoadSurface> r{a,b};assert(solveRoadProfiles(r,{0,1},{.08f,.08f}));d=inspectRoadProfiles(r,{0,1},{.08f,.08f});assert(d.lowClearance==0&&d.steep==0);a.heights.back()+=100;assert(inspectRoadProfiles({a},{0},{.08f}).steep>0);assert(inspectRoadProfiles({a},{},{.08f}).invalid==1);}
