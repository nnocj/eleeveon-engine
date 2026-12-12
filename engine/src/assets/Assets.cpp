#include "eleeveon/assets/Assets.hpp"
#include <fstream>
#include <stdexcept>
namespace eleeveon::assets {
namespace fs=std::filesystem;
bool validPath(const std::string& s){if(s.empty()||s.size()>1024)return false;std::size_t start=0;for(std::size_t i=0;i<=s.size();++i){if(i==s.size()||s[i]=='/'){auto part=s.substr(start,i-start);if(part.empty()||part=="."||part==".."||part.back()=='.'||part.back()==' ')return false;start=i+1;}else {unsigned char c=s[i];if(c<32||c==127||c=='\\'||c==':'||c=='?'||c=='*'||c=='"'||c=='<'||c=='>'||c=='|')return false;}}return true;}
Resolver::Resolver(std::vector<fs::path> roots){for(auto& r:roots){if(r.empty())throw std::invalid_argument("empty asset root");roots_.push_back(fs::weakly_canonical(r));}}
std::optional<fs::path> Resolver::resolve(const std::string& id)const{if(!validPath(id))throw std::invalid_argument("invalid asset path: "+id);for(auto& root:roots_){std::error_code ec;auto f=fs::weakly_canonical(root/fs::u8path(id),ec);if(ec)continue;auto r=root.begin(),i=f.begin();for(;r!=root.end()&&i!=f.end()&&*r==*i;++r,++i){}if(r!=root.end()||i==f.end())continue;if(fs::is_regular_file(f,ec)&&!ec)return f;}return {};}
std::vector<std::uint8_t> Resolver::read(const std::string& id,std::size_t maxBytes)const{auto f=resolve(id);if(!f)throw std::runtime_error("asset missing: "+id);std::ifstream in(*f,std::ios::binary|std::ios::ate);auto n=in.tellg();if(n<0||static_cast<std::uintmax_t>(n)>maxBytes)throw std::runtime_error("asset unreadable or exceeds limit: "+id);std::vector<std::uint8_t> bytes(static_cast<std::size_t>(n));in.seekg(0);if(!bytes.empty()&&!in.read(reinterpret_cast<char*>(bytes.data()),n))throw std::runtime_error("asset read failed: "+id);return bytes;}
}
