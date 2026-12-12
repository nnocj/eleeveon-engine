#pragma once
#include "raylib.h"
#include "labadi/AtlasData.hpp"
#include "eleeveon/engine/FlightNavigation.hpp"
#include "eleeveon/engine/MapViewport.hpp"
#include "SpriteLibrary.hpp"

namespace labadi {
using AtlasRoad=BasicAtlasRoad<Vector2>;
using AtlasPlace=BasicAtlasPlace<Vector2>;
using AtlasBuilding=BasicAtlasBuilding<Vector2>;
// Raylib-specific presentation adapter. All atlas data and collision rules
// live in the backend-neutral AtlasData template.
class Atlas : public AtlasData<Vector2> {
 const SpriteLibrary* sprites_=nullptr;
public:
 void setSprites(const SpriteLibrary* lib){sprites_=lib;}
 void draw(Rectangle visible, bool detailed, bool placeIcons=true)const;
 void drawMap(Rectangle panel,Vector2 player,const eleeveon::engine::MapViewport& view,const eleeveon::engine::FlightNavigation* flight=nullptr)const;
 void drawMinimap(Rectangle panel,Vector2 player,float rotation,float arrow,float coverage,const eleeveon::engine::MapViewport& view,const eleeveon::engine::FlightNavigation* flight=nullptr)const;
};
extern template class AtlasData<Vector2>;
}
