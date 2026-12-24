"""Extract and execute the actual optional Viewer resource-owner sequence.

Portable spies represent verified map services, current Ticket output, and a
local resource's lifetime only. Host ENet descriptor validity and real stock
CActor construction are covered by separate native/transport tests. This is
not proof that a retail map or registered player can be created.
"""
from pathlib import Path
import subprocess
import tempfile
root=Path(__file__).resolve().parents[1]
src=(root/"adapters/openxray16/static_surface_native.inc").read_text()
start=src.index("class PreparedGuestBinding final {")
end=src.index("\n};\n#endif",start)+len("\n};")
owner=src[start:end]
fixture=r'''
#include "prepared_guest_binding.hpp"
#include <iostream>
#include <stdexcept>
#include <chrono>
#include <memory>
#include <cstring>
using namespace oxrmp;
using Clock=std::chrono::steady_clock;
#define CHECK(b) do{if(!(b))throw std::runtime_error(std::string("native scene owner line ")+std::to_string(__LINE__)+": " #b);}while(false)
enum class PairingPhase{disabled,unpaired,requested,paired,revoked};
bool mode=true;
bool native_actor_requested(){return mode;}
void Msg(const char*){}
struct CLevel {};
const party_profile::World world{{11,12},{15,16}};
const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"binding"),wire_version};
const personal::Guid campaign{700,414},member{5,17};
const auto local=*personal::bind_guest(profile,campaign,member);
const bootstrap::Offer offer{{44,71,2,7},profile,{71,campaign_level_id(profile.adapter),821,45000,1},0,0,85,campaign,bootstrap::Basis::live_after_save};
const native_guest_actor::View host{{17,91,{{-300,200,101},9000,1000},-500,3,offer.token,member,5},16,1};
struct Ticket{
    lifetime::Owner link;
    native_guest_actor::View row=host;
    bool capable=true,available=false,withdraw_after_first=false;
    int reads=0;
    bool native_actor_capable()const{return capable;}
    template<class V>bool visit_native_actor(std::uint64_t grant,V visitor){
        if(!available||!link.mark().alive()||row.grant!=grant)return false;
        ++reads;visitor(offer,world,std::string("zaton"),local,link.mark(),row);
        if(withdraw_after_first)available=false;
        return true;
    }
};
struct Assets{
    bool valid=true;unsigned checks{};
    bool current(const party_profile::World& w,const CLevel*){++checks;return valid&&w==world;}
};
struct Pending{std::unique_ptr<Ticket> link=std::make_unique<Ticket>();Assets world;CLevel* native{};bool mounted=true;};
bool level_matches(CLevel& l,const Pending& p){return p.native==&l&&p.mounted;}
namespace oxrmp::guest_actor {
struct Prepared{
    lifetime::Owner owner;
    static inline int allocations{},destructions{},invalidations{};
    static inline bool fail=false;
    ~Prepared(){++destructions;}
    static std::unique_ptr<Prepared> allocate(){if(fail)return {}; ++allocations;return std::make_unique<Prepared>();}
    std::optional<lifetime::Mark> witness(){return owner.mark().alive()?std::optional<lifetime::Mark>(owner.mark()):std::nullopt;}
    bool matches(const lifetime::Mark& mark){return owner.mark().same(mark);}
    void invalidate(){if(owner.mark().alive())++invalidations;owner.retire();}
};
}
'''+owner+r'''
int main()try{
    using guest_actor::Prepared;
    CLevel level,other;
    const auto now=Clock::now();
    const auto grant=host.grant;
    auto pending=[&]{Pending p;p.native=&level;return p;};
    {
        auto p=pending();PreparedGuestBinding owner;
        CHECK(owner.frame(level,p,grant,PairingPhase::unpaired,now));
        CHECK(owner.frame(level,p,grant,PairingPhase::requested,now));
        CHECK(Prepared::allocations==0&&p.link->reads==0);
        CHECK(owner.frame(level,p,grant,PairingPhase::paired,now));
        CHECK(!owner.frame(level,p,grant,PairingPhase::paired,now+std::chrono::seconds(6)));
        p.link->available=true;CHECK(!owner.frame(level,p,grant,PairingPhase::paired,now+std::chrono::seconds(7)));
        CHECK(Prepared::allocations==0);
    }
    {
        auto p=pending();PreparedGuestBinding owner;p.link->available=true;
        p.world.valid=false;
        CHECK(!owner.frame(level,p,grant,PairingPhase::paired,now)&&Prepared::allocations==0);
    }
    {
        auto p=pending();PreparedGuestBinding owner;p.link->available=true;p.link->withdraw_after_first=true;
        CHECK(!owner.frame(level,p,grant,PairingPhase::paired,now));
        CHECK(Prepared::allocations==1&&Prepared::destructions==1); // unretained candidate
        p.link->available=true;CHECK(!owner.frame(level,p,grant,PairingPhase::paired,now));
    }
    {
        auto p=pending();PreparedGuestBinding owner;p.link->available=true;
        CHECK(owner.frame(level,p,grant,PairingPhase::paired,now));
        CHECK(Prepared::allocations==2&&Prepared::destructions==1&&p.link->reads==2&&p.world.checks==2);
        CHECK(std::strstr(owner.text(),"NOT PLAYER"));
        CHECK(owner.frame(level,p,grant,PairingPhase::paired,now)); // same fresh descriptor
        CHECK(Prepared::allocations==2&&p.world.checks==2);
        ++p.link->row.sequence;p.link->row.body.position[0]++;
        CHECK(owner.frame(level,p,grant,PairingPhase::paired,now)&&p.world.checks==3);
        // Level/event fence revokes the resource immediately but leaves the
        // physical C++ delete to clear() outside a renderer callback.
        p.link->available=false;
        CHECK(!owner.frame(level,p,grant,PairingPhase::paired,now)&&Prepared::invalidations==1);
        CHECK(Prepared::destructions==1&&!std::strstr(owner.text(),"NOT PLAYER"));
        p.link->available=true;CHECK(!owner.frame(level,p,grant,PairingPhase::paired,now));
        owner.clear();owner.clear();CHECK(Prepared::destructions==2);
    }
    {
        auto p=pending();PreparedGuestBinding owner;p.link->available=true;
        CHECK(!owner.frame(other,p,grant,PairingPhase::paired,now)&&Prepared::allocations==2);
    }
    {
        auto p=pending();PreparedGuestBinding owner;p.link->available=true;
        CHECK(owner.frame(level,p,grant,PairingPhase::paired,now));
        ++p.link->row.birth;++p.link->row.sequence;
        CHECK(!owner.frame(level,p,grant,PairingPhase::paired,now));
        owner.clear();CHECK(Prepared::allocations==3&&Prepared::destructions==3);
    }
    {
        auto p=pending();PreparedGuestBinding owner;p.link->available=true;
        Prepared::fail=true;CHECK(!owner.frame(level,p,grant,PairingPhase::paired,now));
        Prepared::fail=false;CHECK(!owner.frame(level,p,grant,PairingPhase::paired,now));
        CHECK(Prepared::allocations==3);
    }
    std::cout<<"prepared native resource owner ordering/fences OK (portable fixture; no engine admission)\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
'''
with tempfile.TemporaryDirectory() as td:
    source=Path(td)/"test.cpp"
    source.write_text(fixture)
    exe=source.with_suffix("")
    subprocess.run(["c++","-std=c++17","-Wall","-Wextra","-Wpedantic","-Werror",
                    "-fsanitize=undefined","-fno-sanitize-recover=all",
                    "-I"+str(root/"adapters/openxray16"),"-I"+str(root/"core/include"),
                    str(source),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
