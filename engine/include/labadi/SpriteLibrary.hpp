#pragma once
#include "raylib.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace labadi {
// Owns textures for the entire game session. Missing assets fall back to procedural art.
class SpriteLibrary {
 std::unordered_map<std::string, Texture2D> textures_;
 std::vector<std::string> missing_;
public:
 void load();
 void unload();
 ~SpriteLibrary() = default;
 bool has(const std::string& id) const;
 size_t loadedCount() const { return textures_.size(); }
 const std::vector<std::string>& missing() const { return missing_; }
 void center(const std::string& id,Vector2 at,float width,float height,float angle=0.f,Color tint=WHITE) const;
 void rect(const std::string& id,Rectangle destination,Color tint=WHITE) const;
 void character(const std::string& id,Vector2 at,int direction,int frame,float size) const;
 void animal(const std::string& id,Vector2 at,int frame,float size) const;
};
}
