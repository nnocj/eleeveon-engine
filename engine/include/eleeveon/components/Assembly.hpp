#pragma once
#include "eleeveon/config/Configuration.hpp"
#include "eleeveon/physics/Units.hpp"
#include <map>
#include <string>
#include <vector>
namespace eleeveon::components {
using physics::Dimension;using physics::Quantity;
enum class Direction {Input,Output};
struct Port {Direction direction;Dimension dimension;};
struct Property {Dimension dimension;double minimum,maximum;};
struct Type {std::map<std::string,Property> properties;std::map<std::string,Port> ports;};
struct Entity {std::string id,parent;};
struct Component {std::string id,entity,type;std::map<std::string,Quantity> properties;};
struct Endpoint {std::string component,port;};
struct Connection {Endpoint source,target;};
class Assembly {
    std::map<std::string,Type> types_;
    std::map<std::string,Entity> entities_;
    std::map<std::string,Component> components_;
    std::vector<Connection> connections_;
public:
    void registerType(const std::string& id,Type type);
    void addEntity(Entity entity);
    void addComponent(Component component);
    void connect(Endpoint source,Endpoint target);
    const Component& component(const std::string& id)const{return components_.at(id);}
    const auto& entities()const{return entities_;}
    const auto& components()const{return components_;}
    const auto& connections()const{return connections_;}
    const Type& type(const std::string& id)const{return types_.at(id);}
};
// Load a trusted local, versioned assembly into a copy of the supplied type registry.
// Entity containment and explicit typed connections are independent of document inheritance.
Assembly loadAssembly(const std::filesystem::path& directory,const std::string& id,Assembly registry);
Assembly mechanicalRegistry();
}
