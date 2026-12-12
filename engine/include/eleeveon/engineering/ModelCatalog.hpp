#pragma once
#include "eleeveon/config/Configuration.hpp"
#include <vector>
namespace eleeveon::engineering {
// Editor-facing description; same field declarations drive config parsing and range validation.
struct Parameter {std::string id,label,unit;double initial,minimum,maximum;};
struct Model {std::string id,label,domain,limitations;std::vector<Parameter> parameters;};
struct Sample {std::map<std::string,double> outputs;};
const std::vector<Model>& models();
const Model& model(const std::string& id);
config::Document loadModel(const Model& model,const std::filesystem::path& directory,const std::string& id);
Sample evaluate(const Model& model,const config::Document& document);
}
