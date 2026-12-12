#include "eleeveon/platform/Platform.hpp"
#include "eleeveon/config/Configuration.hpp"
#include <chrono>
#include <fstream>
#include <stdexcept>
namespace eleeveon::platform {
namespace fs=std::filesystem;
Storage::Storage(fs::path root){if(root.empty())throw std::invalid_argument("storage root required");fs::create_directories(root);root_=fs::canonical(root);if(!fs::is_directory(root_))throw std::runtime_error("storage root not directory");}
fs::path Storage::slot(const std::string& id)const{if(!config::validId(id))throw std::invalid_argument("invalid storage slot");auto p=root_/(id+".save");if(fs::is_symlink(fs::symlink_status(p)))throw std::runtime_error("symlink slot refused");return p;}
void Storage::saveNew(const std::string& id,const std::string& bytes)const{if(bytes.size()>maxBytes)throw std::length_error("storage size limit");auto p=slot(id);if(fs::exists(p))throw std::runtime_error("slot already exists");auto tmp=p;tmp+=".tmp";if(fs::exists(fs::symlink_status(tmp)))throw std::runtime_error("temporary slot exists");try{std::ofstream out(tmp,std::ios::binary);if(!out)throw std::runtime_error("cannot write slot");out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));out.close();if(!out)throw std::runtime_error("slot write failed");fs::rename(tmp,p);}catch(...){std::error_code ec;fs::remove(tmp,ec);throw;}}
std::string Storage::load(const std::string& id)const{auto p=slot(id);if(!fs::is_regular_file(p))throw std::runtime_error("slot not regular file");auto n=fs::file_size(p);if(n>maxBytes)throw std::length_error("storage size limit");std::ifstream in(p,std::ios::binary);std::string s(static_cast<std::size_t>(n),'\0');if(!in||!in.read(s.data(),static_cast<std::streamsize>(n))||in.peek()!=std::char_traits<char>::eof())throw std::runtime_error("slot read failed");return s;}
void HostLifecycle::suspend(){if(state_==Lifecycle::Stopped)throw std::logic_error("host stopped");state_=Lifecycle::Suspended;}
void HostLifecycle::resume(){if(state_==Lifecycle::Stopped)throw std::logic_error("host stopped");state_=Lifecycle::Active;}
DeviceProfile chooseProfile(const fs::path& dir,const Capabilities& c){using config::Type;auto id=c.ramMiB>=8192&&c.logicalCpus>=6&&!c.touch?"high":c.ramMiB>=4096&&c.logicalCpus>=4?"medium":"low";auto d=config::load(dir,id,{{"target-fps",{Type::Integer,true}},{"texture-limit",{Type::Integer,true}},{"terrain-detail",{Type::Integer,true}},{"view-scale",{Type::Real,true}}});auto f=d.get<long long>("target-fps"),t=d.get<long long>("texture-limit"),l=d.get<long long>("terrain-detail");auto v=d.get<double>("view-scale");if(f<15||f>240||t<64||t>16384||l<1||l>10||v<=0||v>4)throw std::runtime_error("invalid device profile");return {id,(unsigned)f,(unsigned)t,(unsigned)l,v};}
double monotonicSeconds()noexcept{return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
}
