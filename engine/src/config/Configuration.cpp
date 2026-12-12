#include "eleeveon/config/Configuration.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <locale>
#include <set>
#include <sstream>
#include <stdexcept>
namespace eleeveon::config {
namespace {
std::string trim(const std::string& s) {
    auto a=s.find_first_not_of(" \t\r\n"), b=s.find_last_not_of(" \t\r\n");
    return a==std::string::npos ? std::string{} : s.substr(a,b-a+1);
}
[[noreturn]] void fail(const std::string& where,const std::string& why){throw std::runtime_error(where+": "+why);}
Value convert(Type t,const std::string& s,const std::string& where) {
    if(t==Type::Text){if(s.empty())fail(where,"empty text");return s;}
    if(t==Type::Boolean){if(s=="true")return true;if(s=="false")return false;fail(where,"expected true or false");}
    if(t==Type::List){Strings list; if(s.empty())return list;std::size_t pos=0;
        for(;;){auto end=s.find(',',pos);auto item=trim(s.substr(pos,end==std::string::npos?end:end-pos));
            if(item.empty())fail(where,"empty list item");
            if(std::find(list.begin(),list.end(),item)!=list.end())fail(where,"duplicate list item");
            list.push_back(item);
            if(end==std::string::npos)break;
            pos=end+1;}return list;}
    std::istringstream in(s);in.imbue(std::locale::classic());
    if(t==Type::Integer){long long n;if(!(in>>n)||in.peek()!=std::char_traits<char>::eof())fail(where,"invalid integer");return n;}
    double n;if(!(in>>n)||in.peek()!=std::char_traits<char>::eof()||!std::isfinite(n))fail(where,"invalid finite real");return n;
}
Values read(const std::filesystem::path& directory,const std::string& id,const Schema& schema,std::set<std::string>& chain){
    if(!validId(id))fail(id,"invalid document ID");
    if(chain.size()>=16||!chain.insert(id).second)fail(id,"inheritance cycle or depth limit");
    auto path=directory/(id+".cfg");std::error_code ec;auto size=std::filesystem::file_size(path,ec);
    if(ec||size>65536)fail(path.string(),"missing/unreadable or larger than 64 KiB");
    std::ifstream in(path,std::ios::binary);if(!in)fail(path.string(),"cannot open");
    std::string line,parent;std::set<std::string> seen;Values local;unsigned n=0;
    while(std::getline(in,line)){
        ++n;auto where=path.string()+":"+std::to_string(n);if(line.find('\0')!=std::string::npos)fail(where,"NUL not permitted");
        if(n==1&&line.compare(0,3,"\xef\xbb\xbf")==0)line.erase(0,3);
        line=trim(line);if(line.empty()||line[0]=='#')continue;
        auto eq=line.find('=');if(eq==std::string::npos)fail(where,"expected key=value");
        auto key=trim(line.substr(0,eq)), val=trim(line.substr(eq+1));
        if(!seen.insert(key).second)fail(where,"duplicate key "+key);
        if(key=="extends"){if(!validId(val))fail(where,"invalid parent ID");parent=val;continue;}
        auto f=schema.find(key);if(f==schema.end())fail(where,"unknown key "+key);
        local.emplace(key,convert(f->second.type,val,where+" "+key));
    }
    if(in.bad())fail(path.string(),"read failed");
    Values result;if(!parent.empty())result=read(directory,parent,schema,chain);
    for(auto& kv:local)result.insert_or_assign(kv.first,std::move(kv.second));
    chain.erase(id);return result;
}
}
bool validId(const std::string& id){if(id.empty()||id.size()>64||id[0]<'a'||id[0]>'z')return false;for(char c:id)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_'))return false;return true;}
Document load(const std::filesystem::path& directory,const std::string& id,const Schema& schema){
    std::set<std::string> chain;auto values=read(directory,id,schema,chain);
    for(const auto& kv:schema)if(kv.second.required&&!values.count(kv.first))fail(id,"missing required key "+kv.first);
    return {id,std::move(values)};
}
}
