#include "eleeveon/worlds/BackendSelection.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#include <cerrno>
#endif
namespace fs=std::filesystem;
namespace b=eleeveon::worlds::backend;
namespace {
enum class Mode {Raylib,Native};
Mode other(Mode m){return m==Mode::Raylib?Mode::Native:Mode::Raylib;}
const char* name(Mode m){return m==Mode::Raylib?"raylib":"native";}
fs::path executable(Mode m){
#ifdef _WIN32
 return m==Mode::Raylib?L"eleeveon-worlds.exe":L"eleeveon-native-journey.exe";
#else
 return m==Mode::Raylib?"eleeveon-worlds":"eleeveon-native-journey";
#endif
}
fs::path root(const char* argv0){
#ifdef _WIN32
 std::wstring buffer(32768,L'\0');auto n=GetModuleFileNameW(nullptr,buffer.data(),static_cast<DWORD>(buffer.size()));if(n==0||n>=buffer.size())throw std::runtime_error("Cannot locate launcher");buffer.resize(n);return fs::path(buffer).parent_path();
#else
 std::error_code ec;auto p=fs::read_symlink("/proc/self/exe",ec);return ec?fs::absolute(argv0).parent_path():p.parent_path();
#endif
}
Mode readPreference(){std::ifstream f("zevotu-backend.cfg");std::string s;std::getline(f,s);return s=="native"?Mode::Native:Mode::Raylib;}
void persist(Mode m){const fs::path tmp="zevotu-backend.cfg.tmp", dst="zevotu-backend.cfg";{std::ofstream f(tmp,std::ios::trunc);f<<name(m)<<'\n';f.close();if(!f){std::cerr<<"Could not save backend preference\n";return;}}
#ifdef _WIN32
 if(!MoveFileExW(tmp.c_str(),dst.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))std::cerr<<"Could not replace backend preference\n";
#else
 std::error_code ec;fs::rename(tmp,dst,ec);if(ec)std::cerr<<"Could not replace backend preference: "<<ec.message()<<'\n';
#endif
}
int run(Mode m,bool dual){auto exe=fs::absolute(executable(m));std::cout<<"Starting Zevotu: "<<name(m)<<std::endl;
#ifdef _WIN32
 if(!SetEnvironmentVariableW(L"ELEEVEON_DUAL_LAUNCHER",dual?L"1":L"0"))return 1;
 std::wstring command=L"\""+exe.wstring()+L"\"";STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
 if(!CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&si,&pi)){std::cerr<<"Cannot launch backend: "<<GetLastError()<<'\n';return 1;}
 CloseHandle(pi.hThread);DWORD code=1;if(WaitForSingleObject(pi.hProcess,INFINITE)==WAIT_OBJECT_0)GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hProcess);return code==b::toRaylib||code==b::toNative||code==0?static_cast<int>(code):1;
#else
 if(setenv("ELEEVEON_DUAL_LAUNCHER",dual?"1":"0",1)!=0)return 1;
 auto pid=fork();if(pid==0){execl(exe.c_str(),exe.c_str(),static_cast<char*>(nullptr));_exit(127);}if(pid<0)return 1;int status=0;pid_t waited;do{waited=waitpid(pid,&status,0);}while(waited<0&&errno==EINTR);return waited==pid&&WIFEXITED(status)?WEXITSTATUS(status):1;
#endif
}
}
int main(int argc,char**argv){try{fs::current_path(root(argv[0]));Mode selected=readPreference();if(argc==2){std::string arg=argv[1];if(arg=="--raylib")selected=Mode::Raylib;else if(arg=="--native")selected=Mode::Native;else throw std::runtime_error("Usage: eleeveon-launcher [--raylib|--native]");}else if(argc!=1)throw std::runtime_error("Usage: eleeveon-launcher [--raylib|--native]");
 bool dual=fs::is_regular_file(executable(Mode::Raylib))&&fs::is_regular_file(executable(Mode::Native));if(!fs::is_regular_file(executable(selected))){selected=other(selected);if(!fs::is_regular_file(executable(selected)))throw std::runtime_error("No game backend installed");std::cerr<<"Requested backend missing; using available backend\n";}
 bool fallbackUsed=false;for(;;){int code=run(selected,dual);if(code==0){persist(selected);return 0;}if(dual&&(code==b::toRaylib||code==b::toNative)){Mode target=code==b::toRaylib?Mode::Raylib:Mode::Native;if(target!=selected){persist(selected);selected=target;fallbackUsed=false;continue;}}
 if(dual&&!fallbackUsed&&code!=b::toRaylib&&code!=b::toNative){std::cerr<<"Backend exited with error "<<code<<"; trying other backend once\n";selected=other(selected);fallbackUsed=true;continue;}std::cerr<<"Backend failed or invalid switch request: "<<code<<'\n';return 1;}
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
