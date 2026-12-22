#include "peer_nickname.hpp"
#include "peer_aim.hpp"
#include <chrono>
#include <iostream>
using namespace oxrmp;
int main(){
    const std::string utf8="\xd0\xa1\xd0\xb0\xd0\xb2\xd1\x85\xd0\xb0 \xd0\xa0\xd1\x8b\xd0\xb6\xd0\xb8\xd0\xb9";
    const std::string cp="\xd1\xe0\xe2\xf5\xe0 \xd0\xfb\xe6\xe8\xe9";
    if(peer_nick::edit_bytes(utf8)!=cp||peer_nick::from_edit(cp)!=utf8)return 1;
    const auto joined=peer_nick::normalize("  "+utf8+"   North  2 ");
    if(!joined||*joined!=utf8+" North 2")return 2;
    for(const std::string s:{"P12","p7","a\nspoof","foo%c[red]","bad\xe2\x80\xae","\xc0\x80","a/b","1234567890123456789012345"})
        if(peer_nick::normalize(s))return 3;
    if(!peer_nick::normalize("")||!peer_nick::normalize("  "))return 4;
    namespace fs=std::filesystem;
    const auto dir=fs::temp_directory_path()/("oxrmp-profile-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(!fs::create_directory(dir))return 5;
    struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}} clean{dir};
    const auto path=dir/"nick.txt";
    if(!peer_nick::save(path,utf8)||peer_nick::read(path)!=utf8||peer_nick::save(path,"bad\nname")||
       peer_nick::read(path)!=utf8||!peer_nick::save(path,"Fox")||peer_nick::read(path)!="Fox")return 6;
    if(!peer_nick::save(path,"")||!peer_nick::read(path).empty())return 7;
    {std::ofstream f(path,std::ios::binary);f<<std::string(200,'a');}if(!peer_nick::read(path).empty())return 8;
    struct Target{std::uint64_t id;ActorBounds bounds;};
    using peer_aim::Point;std::vector<Target> rows{{42,bounds_for({0,0,9},Motion::idle)},{9,bounds_for({0,0,5},Motion::idle)}};
    const Point eye{0,1.5f,0},dir3{0,0,1};
    auto h=peer_aim::nearest(rows,eye,dir3,55);if(h.id!=9||std::abs(h.distance-4.65)>.01)return 9;
    if(peer_aim::nearest(rows,eye,dir3,3).id||peer_aim::nearest(rows,{1,1.5f,0},dir3,55).id)return 10;
    rows[1].bounds=bounds_for({0,0,5},Motion::crouch_idle);
    if(peer_aim::nearest(rows,eye,dir3,55).id!=42||peer_aim::nearest(rows,{0,1,0},dir3,55).id!=9)return 11;
    auto cap=peer_aim::entry({0,5,5},{0,-1,0},rows[1].bounds);if(!cap||std::abs(*cap-3.85)>.001)return 12;
    if(peer_aim::nearest(rows,eye,{0,0,0},55).id||peer_aim::nearest(rows,eye,dir3,std::numeric_limits<float>::quiet_NaN()).id)return 13;
    std::cout<<"NICKNAME_ENCODING_PERSISTENCE_AIM_OK\n";
}
