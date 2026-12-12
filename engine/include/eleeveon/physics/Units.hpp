#pragma once
#include <cmath>
#include <stdexcept>
#include <string_view>
namespace eleeveon::physics {
enum class Dimension { Length, Mass, Time, Angle, Speed, Acceleration, Force, Pressure, Energy, Power, Voltage, Current, Resistance, Temperature, Ratio };
struct Unit {std::string_view symbol;Dimension dimension;double scale,offset=0;};
inline const Unit& unit(std::string_view symbol){
    using D=Dimension;
    static constexpr Unit table[]={{"m",D::Length,1},{"km",D::Length,1000},{"cm",D::Length,.01},{"mm",D::Length,.001},{"ft",D::Length,.3048},{"kg",D::Mass,1},{"g",D::Mass,.001},{"s",D::Time,1},{"ms",D::Time,.001},{"min",D::Time,60},{"h",D::Time,3600},{"rad",D::Angle,1},{"deg",D::Angle,0.017453292519943295},{"m/s",D::Speed,1},{"km/h",D::Speed,1.0/3.6},{"kt",D::Speed,1852.0/3600},{"m/s^2",D::Acceleration,1},{"N",D::Force,1},{"kN",D::Force,1000},{"Pa",D::Pressure,1},{"kPa",D::Pressure,1000},{"bar",D::Pressure,100000},{"J",D::Energy,1},{"kWh",D::Energy,3600000},{"W",D::Power,1},{"kW",D::Power,1000},{"V",D::Voltage,1},{"A",D::Current,1},{"ohm",D::Resistance,1},{"K",D::Temperature,1},{"degC",D::Temperature,1,273.15},{"degF",D::Temperature,5.0/9,273.15-32*5.0/9},{"1",D::Ratio,1},{"%",D::Ratio,.01}};
    for(const auto& u:table)if(u.symbol==symbol)return u;
    throw std::invalid_argument("unknown unit");
}
struct Quantity {Dimension dimension;double si;};
inline Quantity quantity(double value,std::string_view symbol){const auto& u=unit(symbol);double si=value*u.scale+u.offset;if(!std::isfinite(si)||(u.dimension==Dimension::Temperature&&si<0))throw std::domain_error("invalid quantity");return {u.dimension,si};}
inline double in(Quantity q,std::string_view symbol){const auto& u=unit(symbol);if(q.dimension!=u.dimension)throw std::invalid_argument("unit dimension mismatch");double n=(q.si-u.offset)/u.scale;if(!std::isfinite(n)||(q.dimension==Dimension::Temperature&&q.si<0))throw std::domain_error("invalid quantity");return n;}
inline double convert(double value,std::string_view from,std::string_view to){return in(quantity(value,from),to);}
}
