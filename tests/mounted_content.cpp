#include "oxrmp/mounted_content.hpp"
#include <iostream>
namespace mc=oxrmp::mounted_content;
#define CHECK(x) do{if(!(x)){std::cerr<<"mounted content line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
std::string hex(const mc::Digest& digest){std::string out;constexpr char digits[]="0123456789abcdef";for(auto b:digest){out+=digits[b>>4];out+=digits[b&15];}return out;}
mc::Entry entry(std::string name,std::string_view bytes){return {std::move(name),bytes.size(),oxrmp::checkpoint_digest::sha256(bytes.data(),bytes.size())};}
int main(){
    CHECK(mc::canonical_name("CONFIGS\\Text/RUS/file.XML")==std::optional<std::string>("configs/text/rus/file.xml"));
    for(auto raw:{"","/etc/file","C:/raw","configs/../file","configs//file","./file","configs/file/","file.","file ","file?"})CHECK(!mc::canonical_name(raw));
    const char bin[]{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    std::vector<mc::Entry> rows{entry("configs/system.ltx","[actor]\nhealth=1.0\n"),
        entry("scripts/bind_stalker.script","local fixture = true\r\n"),entry("level/zaton/level.ai",std::string_view(bin,sizeof bin)),entry("configs/empty.ltx","")};
    const auto digest=mc::manifest(rows);CHECK(digest&&hex(*digest)=="714350ce0f06ae55eff484fa4fdddfc9ebff2f9c872067fa0733a44f4040e0c6");
    std::reverse(rows.begin(),rows.end());CHECK(mc::manifest(rows)==digest);
    // Same GUIDs cannot mask an actual modified gameplay definition, a
    // removed resource, another map, or an ambiguous effective path.
    auto changed=rows;changed[3]=entry("configs/system.ltx","[actor]\nhealth=0.9\n");CHECK(mc::manifest(changed)&&mc::manifest(changed)!=digest);
    changed=rows;changed[1].name="level/jupiter/level.ai";CHECK(mc::manifest(changed)!=digest);
    changed=rows;changed.erase(changed.begin());CHECK(mc::manifest(changed)!=digest);
    changed=rows;changed.push_back(rows[0]);CHECK(!mc::manifest(changed));
    changed=rows;changed[0].name="configs/../other";CHECK(!mc::manifest(changed));
    changed=rows;changed[0].name="CONFIGS/empty.ltx";CHECK(!mc::manifest(changed));
    changed=rows;changed[0].size=mc::max_file+1;CHECK(!mc::manifest(changed));
    changed=rows;changed[0].bytes={};CHECK(!mc::manifest(changed));
    CHECK(!mc::manifest({})&&mc::valid(mc::Witness{{{1,2},{3,4}},*digest}));
    return 0;
}
