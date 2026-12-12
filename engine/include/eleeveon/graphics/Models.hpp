#pragma once
#include "eleeveon/assets/Assets.hpp"
#include "eleeveon/math/Math.hpp"
#include "eleeveon/engine/ResourceLifecycle.hpp"
#include <memory>
#include <unordered_map>
namespace eleeveon::graphics {
struct Color {unsigned char r=255,g=255,b=255,a=255;};
struct Bounds {math::Vec3 min,max;};
struct Model {virtual ~Model()=default;virtual Bounds bounds()const=0;};
// Backend owns actual device resources; no graphics API types in the interface.
class ModelBackend {public:virtual ~ModelBackend()=default;virtual std::unique_ptr<Model> load(const std::filesystem::path&)=0;virtual void draw(const Model&,math::Vec3 position,double yawRadians,double scale,Color)=0;};
class ModelCache {
 ModelBackend& backend_;assets::Resolver assets_;engine::Residency residency_;unsigned frame_=0;
 struct Entry {std::unique_ptr<Model> model;double height=0;math::Vec3 base;};
 std::unordered_map<std::string,Entry> entries_;
public:
 ModelCache(ModelBackend& b,assets::Resolver a):backend_(b),assets_(std::move(a)){}
 bool draw(const std::string& id,math::Vec3 position,double height,double yawRadians,Color color);
 void endFrame(unsigned idleFrames=1800,std::size_t limit=64);
 void clear(){entries_.clear();residency_.clear();frame_=0;}
 std::size_t count()const{return entries_.size();}
};
}
