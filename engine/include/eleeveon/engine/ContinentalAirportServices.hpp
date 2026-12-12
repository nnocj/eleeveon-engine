#pragma once
#include "ContinentalInfrastructure.hpp"
#include "AircraftDesign.hpp"
namespace eleeveon::engine::planet::infrastructure {
struct Stand {double x,z;aviation::Model model;};
inline constexpr std::array<Stand,4> stands{{{-480,-100,aviation::Model::RegionalJet},{-480,100,aviation::Model::CargoJet},{-480,-240,aviation::Model::RegionalJet},{-480,240,aviation::Model::CargoJet}}};
enum class RampPhase { Inspection, Boarding, Ready };
inline RampPhase rampPhase(double seconds,int stand){double t=std::fmod(seconds+stand*80.,240.);if(t<0)t+=240.;return t<65?RampPhase::Inspection:t<180?RampPhase::Boarding:RampPhase::Ready;}
inline const char* rampLabel(RampPhase p, bool cargo){return p==RampPhase::Inspection?"Inspection":p==RampPhase::Ready?"Ready / parked":cargo?"Cargo loading":"Boarding preparation";}
inline bool aircraftBlocked(Geo g,double margin=.45){auto s=nearby(g);if(!s)return false;auto p=local(*s,g);for(auto st:stands){auto d=aviation::design(st.model);double x=std::abs(p.x-st.x),z=std::abs(p.z-st.z);if(x<d.radius+margin&&z<d.length*.5+margin)return true;if(x<d.span*.5+margin&&z<d.wingChord+margin)return true;}return false;}
inline bool onApron(const Site& s,XY p,double margin=0){for(auto r:surfaces(s))if(r.kind==Kind::Apron&&r.contains(p,-margin))return true;return false;}
}
