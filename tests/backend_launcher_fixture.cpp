#include <filesystem>
#include <fstream>
#include <string>
#include <cstdlib>
int main(int,char**argv){auto n=std::filesystem::path(argv[0]).stem().string();bool native=n=="eleeveon-native-journey";std::ofstream log("trace",std::ios::app);const char* flag=std::getenv("ELEEVEON_DUAL_LAUNCHER");log<<(native?"native":"raylib")<<":"<<(flag?flag:"missing")<<"\n";log.close();std::ifstream f(native?"native.status":"raylib.status");int code=0;f>>code;return code;}
