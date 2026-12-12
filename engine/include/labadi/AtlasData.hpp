#pragma once
#include "labadi/Types.hpp"
#include "eleeveon/engine/RegionalPlan.hpp"
#include "eleeveon/engine/RoadRouting.hpp"
#include "eleeveon/engine/BuildingChunks.hpp"
#include <string>
#include <vector>

namespace labadi {
// Point must expose x and y in atlas units. Native callers use Vec2; the
// reference renderer instantiates the same data model with Raylib Vector2.
template<class Point> struct BasicAtlasRoad {
 std::string id,kind;
 int forward=1,backward=1,level=0;
 std::vector<Point> path;
};
template<class Point> struct BasicAtlasPlace {
 std::string name,kind;
 Point position{};
};
template<class Point> struct BasicAtlasBuilding {
 std::string id,visual,kind;
 Point position{};
 float width=0,depth=0,heightMeters=0;
 int floors=1;
};
template<class Point=Vec2> class AtlasData {
public:
 using Road=BasicAtlasRoad<Point>;
 using Place=BasicAtlasPlace<Point>;
 using Building=BasicAtlasBuilding<Point>;
 static constexpr float Width=float(eleeveon::engine::region::sideAtlasUnits()),Height=Width;
 AtlasData();
 bool load(const std::string& folder="assets/world/atlas");
 bool onLandOrBridge(Point pos) const;
 bool walkable(Point pos,float radius=11.f) const;
 const std::vector<Building>& buildings()const{return buildings_;}
 std::vector<std::size_t> nearbyBuildings(Point p,float radius)const{return buildingChunks_.nearby(p.x,p.y,radius);}
 const std::vector<std::vector<Point>>& islands()const{return islands_;}
 const std::vector<Road>& roads()const{return roads_;}
 const std::vector<Place>& places()const{return places_;}
protected:
 std::vector<Road> roads_;
 mutable std::vector<eleeveon::engine::RoutePoint> cachedRoute_;
 mutable eleeveon::engine::RoutePoint routeStart_{},routeEnd_{};
 mutable bool routeValid_=false;
 const std::vector<eleeveon::engine::RoutePoint>& navigationRoute(Point start,Point end) const;
 std::vector<Place> places_;
 std::vector<std::vector<Point>> islands_;
 std::vector<Building> buildings_;
 eleeveon::engine::BuildingChunks buildingChunks_;
};
extern template class AtlasData<Vec2>;
}
