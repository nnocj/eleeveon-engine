#pragma once
#include "raylib.h"
#include <string>
#include <vector>

namespace labadi {
struct WorldObject {
 std::string type, style, label;
 Vector2 position{};
 float size=1.f;
};
class Environment {
 std::vector<WorldObject> objects_;
 int area_=-1;
public:
 static constexpr float Width=3600.f;
 static constexpr float Height=2600.f;
 bool load(int area);
 void draw(int area, Rectangle visible, float minutes) const;
 void drawMap(int area, Rectangle bounds, Vector2 player) const;
 void drawMinimap(int area, Rectangle bounds, Vector2 player,float rotation,float arrow,float coverage) const;
 const std::vector<WorldObject>& objects() const {return objects_;}
};
}
