#pragma once
#include "eleeveon/graphics/Models.hpp"
#include "raylib.h"
namespace eleeveon::backends::raylib {
class ModelBackend final:public graphics::ModelBackend {
 struct Resource final:graphics::Model {::Model handle;explicit Resource(::Model m):handle(m){}~Resource()override{if(handle.meshes||handle.materials)UnloadModel(handle);}graphics::Bounds bounds()const override{auto b=GetModelBoundingBox(handle);return {{b.min.x,b.min.y,b.min.z},{b.max.x,b.max.y,b.max.z}};}};
public:
 std::unique_ptr<graphics::Model> load(const std::filesystem::path& path)override{auto m=LoadModel(path.u8string().c_str());auto r=std::make_unique<Resource>(m);if(m.meshCount<=0||!m.meshes||m.materialCount<=0)return {};return r;}
 void draw(const graphics::Model& model,math::Vec3 p,double yaw,double scale,graphics::Color c)override{const auto& r=static_cast<const Resource&>(model);float s=static_cast<float>(scale);DrawModelEx(r.handle,{float(p.x),float(p.y),float(p.z)},{0,1,0},float(yaw*180/math::pi),{s,s,s},{c.r,c.g,c.b,c.a});}
};
}
