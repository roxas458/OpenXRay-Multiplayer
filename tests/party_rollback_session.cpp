#include "party_rollback_file.hpp"
#include "party_rollback_travel.hpp"
#include "oxrmp/rescue.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace oxrmp;
namespace fs=std::filesystem;
using V=RescueVerb;using Phase=rescue::Phase;
#define CHECK(x) do {if(!(x)){std::cerr<<"checkpoint test failure line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const auto dir=fs::temp_directory_path()/("oxrmp-common-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(dir);
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{dir};
    rescue::Host h;rescue::Guest g[3];party_disk::Pinned slots[3];
    const rescue::Ids peers{2,3};std::uint64_t t=10;std::uint32_t generation=1;
    auto save=[&](){
        if(!h.seal(123,44,generation,peers,t))return false;
        for(auto& row:h.take()){
            const auto idx=row.first-1;auto& gate=g[idx];
            if(row.second.verb!=V::seal||!gate.receive(row.second))return false;
            const checkpoint_file::Header hd{UINT32_MAX,410,120};
            const std::uint64_t payload=row.first+generation*19;
            slots[idx]=party_disk::capture(hd.data(),&payload,sizeof(payload));
            if(!slots[idx]||!party_disk::publish(dir,party_disk::slot_name(123,generation,row.first),*slots[idx]))return false;
            auto resp=gate.reply(V::sealed,slots[idx]->receipt);
            if(!resp||!h.receive(row.first,*resp,t++))return false;
        }
        for(auto& row:h.take())if(row.second.verb!=V::armed||!g[row.first-1].receive(row.second))return false;
        return h.phase()==Phase::armed;
    };
    CHECK(save());CHECK(slots[0]->receipt!=slots[1]->receipt&&slots[1]->receipt!=slots[2]->receipt);
    auto die=[&](){
        auto a=g[1].reply(V::death,slots[1]->receipt),b=g[2].reply(V::death,slots[2]->receipt);
        if(!a||!b||!h.receive(2,*a,t)||h.receive(3,*b,t))return false;
        for(auto& row:h.take())if(row.second.verb!=V::countdown||!g[row.first-1].receive(row.second))return false;
        h.tick(peers,t+2999);if(h.phase()!=Phase::countdown)return false;
        t+=3000;h.tick(peers,t);return h.phase()==Phase::preparing;
    };
    { // Travel may invalidate an armed checkpoint, but never interrupt a death rollback.
        auto stable=h;auto host_gate=g[0];
        CHECK(party_rollback::disarm_travel(stable,host_gate,t));CHECK(stable.phase()==Phase::idle);
        auto cancelled=stable.take();CHECK(cancelled.size()==3);
        for(const auto& row:cancelled)CHECK(row.second.verb==V::abort&&!row.second.recovery);
    }
    CHECK(die());CHECK(!party_rollback::disarm_travel(h,g[0],t));
    {std::ofstream f(dir/(party_disk::slot_name(123,generation,3)+".scop"),std::ios::app|std::ios::binary);f.put('!');}
    for(auto& row:h.take()){
        const auto i=row.first-1;CHECK(g[i].receive(row.second));
        const auto same=party_disk::matches_disk(dir,party_disk::slot_name(123,generation,row.first),*slots[i]);
        CHECK(same==(row.first!=3));auto f=g[i].reply(same?V::ready:V::missing,same?slots[i]->receipt:0);
        CHECK(f&&h.receive(row.first,*f,t));
    }
    CHECK(h.phase()==Phase::idle);for(auto& row:h.take()){CHECK(row.second.verb==V::abort&&!row.second.recovery);g[row.first-1].receive(row.second);}
    ++generation;CHECK(save());CHECK(die());
    for(auto& row:h.take()){
        const auto i=row.first-1;CHECK(g[i].receive(row.second));CHECK(party_disk::matches_disk(dir,party_disk::slot_name(123,generation,row.first),*slots[i]));
        auto f=g[i].reply(V::ready,slots[i]->receipt);CHECK(f&&h.receive(row.first,*f,t));
    }
    CHECK(h.phase()==Phase::committing);
    for(auto& row:h.take()){CHECK(row.second.verb==V::commit&&g[row.first-1].receive(row.second));}
    // Queueing everyone's stock QuickLoad is not evidence that ANY save loaded.
    CHECK(h.phase()==Phase::committing&&h.take().empty());
    auto was_loaded=g[0].reply(V::loaded,slots[0]->receipt);CHECK(was_loaded&&h.receive(1,*was_loaded,t++));
    h.tick({2},t);CHECK(h.phase()==Phase::recovery);
    for(auto& row:h.take()){CHECK(row.second.verb==V::abort&&row.second.recovery&&g[row.first-1].receive(row.second));}
    CHECK(!h.seal(123,44,generation+1,peers,t));
    std::cout<<"PARTY_ROLLBACK_MISMATCH_PARTIAL_COMMIT_OK\n";
}
