#include "AssetStage.hpp"
#include <iostream>
#include <map>
using namespace eleeveon::android;
static void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static std::string entry(const std::string& path,const std::string& content,char fingerprint='a') {return std::string(64,fingerprint)+"\t"+std::to_string(content.size())+"\t"+path+"\n";}
static void put(const fs::path& path,const std::string& content){fs::create_directories(path.parent_path());std::ofstream(path,std::ios::binary)<<content;}
int main(int argc,char** argv){
 try{
  require(argc==2,"fixture path required");const fs::path root(argv[1]);fs::remove_all(root);fs::create_directories(root);
  const std::string a="assets/world/atlas/buildings.csv", b="configurations/profiles/base.cfg";
  std::map<std::string,std::string> payload{{a,"campus"},{b,"profile"}};
  const auto writer=[&](const std::string& path,std::ostream& out){out<<payload.at(path);};
  auto manifest=std::string("ELEEVEON-ASSETS-1\n")+entry(a,payload[a])+entry(b,payload[b]);
  std::string crlf;for(char c:manifest){if(c=='\n')crlf+='\r';crlf+=c;}
  auto windowsEntries=parseManifest(crlf);require(windowsEntries.size()==2 && windowsEntries[0].path==a && windowsEntries[1].path==b,"Windows CRLF inventory must parse without trailing carriage return");
  require(stageAssets(root/"crlf-test",crlf,writer)==2,"Windows inventory must stage successfully");
  require(stageAssets(root/"crlf-test",crlf,writer)==0,"Windows inventory must reuse staged assets");
  fs::remove_all(root/"crlf-test");
  put(root/"labadi-player.cfg","player settings");put(root/"saves/checkpoint.save","player progress");put(root/"assets/audio/custom/my-song.ogg","custom music");
  require(stageAssets(root,manifest,writer)==2,"first install should copy both files");require(readText(root/a)=="campus","first asset content");
  require(stageAssets(root,manifest,writer)==0,"repeat launch should not recopy assets");
  fs::remove(root/a);require(stageAssets(root,manifest,writer)==1,"missing file should be restored");
  payload[a]="updated campus";auto next=std::string("ELEEVEON-ASSETS-1\n")+entry(a,payload[a],'b')+entry(b,payload[b]);
  bool failed=false;try{stageAssets(root,next,[&](const std::string&,std::ostream& out){out<<"short";});}catch(const std::exception&){failed=true;}
  require(failed,"truncated copy must fail");require(readText(root/".eleeveon-android-assets")==manifest,"failed copy must not commit marker");require(readText(root/a)=="campus","failed copy must retain old file");
  require(stageAssets(root,next,writer)==2,"updated package should replace its files");require(readText(root/a)=="updated campus","updated asset content");
  require(readText(root/"labadi-player.cfg")=="player settings"&&readText(root/"saves/checkpoint.save")=="player progress"&&readText(root/"assets/audio/custom/my-song.ogg")=="custom music","player files must be preserved");
  for(const auto* path:{"../escape","assets/../escape","/assets/absolute","assets/audio/custom/my-song.ogg","assets//duplicate","assets\\bad","assets/bad\rname","saves/checkpoint.save"}){
   bool rejected=false;try{parseManifest(std::string("ELEEVEON-ASSETS-1\n")+entry(path,"x"));}catch(const std::exception&){rejected=true;}require(rejected,"unsafe/reserved path accepted");
  }
  bool duplicate=false;try{parseManifest(manifest+entry(a,"x"));}catch(const std::exception&){duplicate=true;}require(duplicate,"duplicate asset accepted");
  std::cout<<"Android asset install, reuse, recovery, update, user-data preservation and path validation passed\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
