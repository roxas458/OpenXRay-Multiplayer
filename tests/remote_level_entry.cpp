#include "remote_level_entry.hpp"
#include <iostream>
#include <set>
#include <vector>
namespace re=oxrmp::remote_entry;
#define CHECK(b) do{if(!(b)){std::cerr<<"map entry failed line "<<__LINE__<<"\n";return 1;}}while(false)
int main(){
    std::vector<const char*> folders{"MP_Pripyat/","Zaton/","jupiter/","junk.z/","../../../alien/"};
    std::set<std::string> files{"Zaton/level","Zaton/level.ltx","Zaton/level.geom","Zaton/level.cform"};
    unsigned visits=0; auto exists=[&](const std::string& p){++visits;return files.count(p);};
    CHECK(re::mounted("zaton",folders,exists)==re::Assets::present&&visits==4);
    CHECK(re::mounted("jupiter",folders,exists)==re::Assets::incomplete&&visits==5);
    CHECK(re::mounted("pripyat",folders,exists)==re::Assets::not_mounted&&visits==5);
    CHECK(re::mounted("../Zaton",folders,exists)==re::Assets::unsupported&&visits==5);
    CHECK(re::mounted("..",folders,exists)==re::Assets::unsupported&&visits==5);
    CHECK(re::mounted("Zaton/a",folders,exists)==re::Assets::unsupported&&visits==5);
    CHECK(re::mounted("junk.z",folders,exists)==re::Assets::unsupported&&visits==5);
    folders.emplace_back("ZATON\\");CHECK(re::mounted("zaton",folders,exists)==re::Assets::ambiguous&&visits==5);
    folders.resize(900,"other/");CHECK(re::mounted("zaton",folders,exists)==re::Assets::unsupported&&visits==5);
    CHECK(!re::stock_client_entry_available());
    std::cout<<"MAP_ASSET_SCAN_READONLY_PRESENT_INCOMPLETE_STALE_DUPLICATE_UNSUPPORTED_OK\n";
}
