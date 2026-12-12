#pragma once
#include "AirportOperations.hpp"
#include "AircraftPhysics.hpp"
namespace eleeveon::engine {
struct FlightInstruments { double heading, pitch, bank, indicatedKnots, altitudeFeet, verticalFeetPerMinute; };
inline FlightInstruments flightInstruments(const AircraftPhysics& a){constexpr double deg=180./3.141592653589793;return {std::fmod(a.yaw()*deg+360.,360.),a.pitch()*deg,a.roll()*deg,a.telemetry.airspeed*std::sqrt(std::max(0.,a.telemetry.density)/1.225)*1.943844,a.position.y*3.28084,a.telemetry.verticalSpeed*196.8504};}
struct AirportBoard { const char* status; const char* announcement; double nextDeparture; };
inline AirportBoard airportBoard(double seconds,int aircraft){double t=std::fmod(seconds-aircraft*450.,900.);if(t<0)t+=900.; const char* status="Scheduled";const char* call="";
 if(t>=570&&t<850){status="Check-in";}else if(t>=850){status="Boarding";if(t>=890)call="Final boarding call";}else if(t<10){status="Gate closed";call="Departure imminent";}else if(t<90)status="Taxi / hold";else if(t<118)status="Departing";else if(t<222)status="Airborne";else if(t<246)status="Approaching";else if(t<276){status="Landed";if(t<256)call="Flight has arrived";}else if(t<346)status="Arrival taxi";else status="At stand";
 if(t>=850&&t<860)call="Boarding now";return {status,call,t<118?118-t:1018-t};}
}
