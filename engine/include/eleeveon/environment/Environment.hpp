#pragma once
#include "eleeveon/config/Configuration.hpp"
#include "eleeveon/math/Math.hpp"
#include <optional>
namespace eleeveon::environment {
using math::Vec3;
struct Geo { double latitude=0,longitude=0,altitude=0; }; // radians, metres; Y north, longitude toward +Z
struct Body { double radius=0,mass=0,rotationSeconds=0,tilt=0; bool solid=true; };
struct Orbit { double semiMajor=0,phase=0,inclination=0,eccentricity=0; }; // phase is mean anomaly at t=0
struct Conditions { std::optional<double> gravity,pressure,temperature; };
struct Node {
 std::string id,name,kind,parent,code; std::optional<long long> legacyId;
 std::optional<Body> body; std::optional<Orbit> orbit; std::optional<Geo> geo;
 std::optional<Vec3> offset,size; std::optional<double> eastRadius,northRadius,runwayLength,runwayWidth;
 std::optional<bool> inhabited; Conditions conditions;
};
struct Placement { std::string frame; math::Transform transform; };
class Catalog {
 std::map<std::string,Node> nodes_; double gravitationalConstant_=6.67430e-11;
public:
 static Catalog load(const std::filesystem::path& directory,const std::string& manifest="catalog");
 const Node& at(const std::string& id) const {return nodes_.at(id);}
 const auto& nodes() const {return nodes_;}
 double gravitationalConstant() const {return gravitationalConstant_;}
 std::vector<std::string> children(const std::string& id) const;
 const Node* containingBody(const std::string& id) const;
 std::optional<Geo> geographicAnchor(const std::string& id) const;
 Placement placement(const std::string& id) const; // body-fixed or standalone-root frame
 Conditions conditions(const std::string& id) const;
 Vec3 orbitalPosition(const std::string& id,double seconds) const; // relative to system origin; star fixed, test-particle orbit
 double orbitalPeriod(const std::string& id) const;
 std::optional<std::string> continentAt(const std::string& body,Geo geo) const; // approximate ellipse, not detailed terrain
};
Vec3 cartesian(const Body& body,Geo geo);
Geo geographic(const Body& body,Vec3 position);
double surfaceDistance(const Body& body,Geo a,Geo b);
math::Transform localFrame(const Body& body,Geo geo); // local east, up, north (right-handed)
Vec3 toInertial(const Body& body,Vec3 p,double seconds); // rotation only, zero epoch
}
