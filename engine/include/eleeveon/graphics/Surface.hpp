#pragma once
#include "eleeveon/graphics/Models.hpp"
#include <functional>
#include <string_view>
namespace eleeveon::graphics {
struct UV {double u=0,v=0;};
// RGBA8, first row is the top of the image. UV origin is bottom-left (OBJ convention).
struct Image {int width=0,height=0;std::vector<std::uint8_t> rgba;void validate()const;};
Image readPpm(const std::vector<std::uint8_t>& bytes); // P6, max value 255
Image checkerboard(int size,Color a,Color b,int tiles);
struct SurfaceVertex {math::Vec3 position,normal;UV uv;};
struct Mesh {std::vector<SurfaceVertex> vertices;std::vector<std::uint32_t> indices;void validate()const;Bounds bounds()const;};
Mesh readObj(std::string_view text); // polygon faces triangulated as a fan; convex faces only
Mesh loadObj(const assets::Resolver&,const std::string& id);
Mesh heightfield(unsigned columns,unsigned rows,double spacing,const std::function<double(double,double)>& height);
Mesh surfaceBox(math::Vec3 dimensions);
struct Material {Color tint{};std::shared_ptr<const Image> texture;bool lit=true;};
Material loadMaterial(const std::filesystem::path& directory,const std::string& id,const assets::Resolver&);
struct DirectionalLight {math::Vec3 towardLight{0,1,0};double ambient=.25;double intensity=.75;};
}
