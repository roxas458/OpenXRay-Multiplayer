#include "dropin_member_binding.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace oxrmp;
namespace d=dropin_local;namespace m=dropin_member;namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"local durable member failed at "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(false)
int main(){
 auto root=fs::temp_directory_path()/("oxrmp-local-member-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 CHECK(d::io::make_private_leaf(root));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{root};
 auto transfer=root/"transfer";CHECK(d::io::make_private_leaf(transfer));
 auto campaign=d::initialize(transfer);CHECK(campaign&&d::claim(transfer,*campaign));
 const std::string session="00000000000000010000000000000002",player="00000000000000030000000000000004";
 Profile p{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{5,6},{7,8}},"local-"+session),wire_version};
 CHECK(!m::binding(transfer,p,*campaign));
 const auto text=session+player;CHECK(d::io::write(root,"guest.member",d::Bytes(text.begin(),text.end())));
 auto bound=m::binding(transfer,p,*campaign);const personal::Guid expected{3,4};CHECK(bound&&bound->player()==expected&&bound->campaign()==*campaign&&bound->manifest()==p.manifest);
 auto wrong=p;wrong.manifest=party_profile::manifest({{5,6},{7,8}},"local-"+player);CHECK(!m::binding(transfer,wrong,*campaign));
 CHECK(!m::binding(transfer,p,{9,9})&&!m::binding(root,p,*campaign));
 auto file=root/"guest.member";{std::ofstream out(file,std::ios::trunc);out<<session<<session;}CHECK(!m::binding(transfer,p,*campaign));
 {std::ofstream out(file,std::ios::trunc);out<<text;}CHECK(m::binding(transfer,p,*campaign));
#ifndef _WIN32
 auto alt=root/"other.member";fs::create_hard_link(file,alt);CHECK(!m::binding(transfer,p,*campaign));fs::remove(alt);CHECK(m::binding(transfer,p,*campaign));
 fs::remove(file);{std::ofstream out(alt);out<<text;}fs::create_symlink(alt,file);CHECK(!m::binding(transfer,p,*campaign));
#endif
 std::cout<<"stable local profile binding, exact session lineage, no automatic socket claim OK\n";
}
