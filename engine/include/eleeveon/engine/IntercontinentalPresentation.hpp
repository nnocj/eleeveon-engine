#pragma once
#include "IntercontinentalDeparture.hpp"
#include "IntercontinentalRamp.hpp"
#include <array>
namespace eleeveon::engine::planet::aviation_global {
// Presentation is read-only: never changes the flight controller or its fuel.
struct FlightPose {double pitch=0,bank=0,vertical=0;bool gear=true,ground=true;};
inline bool groundPhase(const Flight& f,const RunwayDeparture& d,const RunwayArrival& a){return (f.state==State::Departure&&(d.phase==RunwayDeparture::Phase::Taxi||d.phase==RunwayDeparture::Phase::Roll))||(f.state==State::ArrivalHold&&(a.phase==RunwayArrival::Phase::Rollout||a.phase==RunwayArrival::Phase::Taxi||a.phase==RunwayArrival::Phase::Parked||a.phase==RunwayArrival::Phase::EmergencyStopped));}
inline FlightPose pose(const Flight& old,const Flight& f,const RunwayDeparture& d,const RunwayArrival& a){FlightPose p;p.ground=groundPhase(f,d,a);p.gear=p.ground||(f.state==State::Departure&&f.location.alt<d.ground+300)||(f.state==State::ArrivalHold&&a.phase==RunwayArrival::Phase::Final&&f.location.alt<a.touch.alt+900);double dt=f.elapsed-old.elapsed;if(dt>1e-8&&!p.ground&&old.state!=State::Idle){p.vertical=(f.location.alt-old.location.alt)/dt;p.pitch=std::clamp(std::atan2(p.vertical,std::max(1.,f.speed)),-.25,.25);p.bank=std::clamp(std::atan(f.speed*wrap(f.heading-old.heading)/(dt*Planet{}.surfaceGravity)),-.45,.45);}return p;}
// A bounded render-only mesh. All vertices are body-fixed double precision.
// Nonuniform sampling gives local detail and a broad curved horizon in one
// mesh; no cracks between detail bands and no collision authority.
inline constexpr std::array<double,35> viewOffsets{{-102400,-51200,-25600,-12800,-6400,-3200,-1600,-800,-400,-200,-100,-75,-50,-35,-20,-10,-5,0,5,10,20,35,50,75,100,200,400,800,1600,3200,6400,12800,25600,51200,102400}};
inline constexpr size_t viewSide=viewOffsets.size();
struct ViewVertex{Vec world;GeographyRGB color;};
inline double renderHeight(Geo g,const Geography& a){auto q=geoToAtlas(Planet{},g);if(a.authored&&aerospacePavement(float(q.x),float(q.z)))return aerospaceRunwayElevation;return std::max(a.elevation,a.waterElevation);}
struct FlightLandscape {Geo anchor{};bool ready=false;std::array<ViewVertex,viewSide*viewSide> vertices{};
 void clear(){ready=false;}
 bool update(Geo g){double clearance=g.alt-renderHeight(g,geography(g));double threshold=std::clamp(clearance*.45,20.,4000.);if(ready&&global::distance(anchor,g)<threshold)return false;anchor={g.lat,g.lon,0};auto f=frame(Planet{},anchor);for(size_t j=0;j<viewSide;++j)for(size_t i=0;i<viewSide;++i){auto q=geographic(Planet{},f.global({viewOffsets[i],0,viewOffsets[j]}));auto a=geography(q);q.alt=renderHeight(q,a);auto world=position(Planet{},q);auto color=geographyColour(a);
 // Stable, render-only surface contrast gives low-flying pilots depth cues.
 // It never changes the elevation or the collision model.
 if(a.land&&!a.river&&!a.lake){double tone=1.+.075*std::sin(world.x*.031+world.z*.017)*std::cos(world.y*.019-world.z*.023);color={std::clamp(color.r*tone,0.,255.),std::clamp(color.g*tone,0.,255.),std::clamp(color.b*tone,0.,255.)};}
 vertices[j*viewSide+i]={world,color};}ready=true;return true;}
};
}
