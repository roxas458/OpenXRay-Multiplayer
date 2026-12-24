#include "oxrmp/personal_profile_store.hpp"
#include "oxrmp/personal_apply.hpp"
#include "oxrmp/campaign.hpp"
#include <chrono>
#include <filesystem>
#include <iostream>
using namespace oxrmp;namespace p=personal;namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"personal currency line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const party_profile::World world{{11,12},{13,14}};const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"wallet"),wire_version};
    const p::Guid campaign{1,2};auto a=p::bind_guest(profile,campaign,{3,4}),b=p::bind_guest(profile,campaign,{5,6});CHECK(a&&b);
    auto legacy=p::starter();CHECK(!legacy.money);
    const auto v1=p::encode(*a,{1,legacy});CHECK(v1.size()==p::fixed_bytes+a->manifest().size()+p::row_bytes*legacy.items.size()&&v1[4]==1);
    auto old=p::decode(*a,v1);CHECK(old&&old->state==legacy&&!old->state.money&&p::encode(*a,*old)==v1);
    auto zero=legacy;zero.money=0;CHECK(!(zero==legacy));const auto v2=p::encode(*a,{1,zero});
    CHECK(v2[4]==2&&v2.size()==v1.size()+4&&p::decode(*a,v2)->state==zero&&p::decode(*a,v2)->state.money==0);
    for(std::size_t n=0;n<v2.size();++n)CHECK(!p::decode(*a,{v2.begin(),v2.begin()+n}));
    auto corrupt=v2;corrupt[4]=1;corrupt.resize(corrupt.size()-4);p::detail::put(corrupt,p::detail::check(corrupt,corrupt.size()),4);CHECK(!p::decode(*a,corrupt));
    auto high=legacy;high.money=UINT32_MAX;CHECK(p::decode(*a,p::encode(*a,{7,high}))->state==high);
    auto funded=legacy;funded.money=12345;
    personal_apply::Ticket t{profile,{1,campaign_level_id("openxray16:zaton"),23,50,1},campaign,a->player(),1};
    personal_apply::Detached detached(t,{personal_apply::Issue::none,legacy});CHECK(detached.apply(t,*a,p::encode(*a,{1,funded}))==personal_apply::Issue::none&&detached.state()==funded);
    const auto root=fs::temp_directory_path()/("oxrmp-currency-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(root));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{root};
    p::Store store(root);CHECK(store.join(*a,p::Arrival::first).status==p::Status::created&&store.join(*b,p::Arrival::first).status==p::Status::created);
    p::CheckpointKey first{campaign_level_id(t.target.adapter),111,500},second{first.level,222,500},third{first.level,333,500};
    CHECK(store.seal_checkpoint(t.target,campaign,first,{{*a,1,legacy},{*b,1,legacy}}).status==p::Status::created);
    CHECK(store.update(*a,1,funded).status==p::Status::updated&&store.join(*a,p::Arrival::returning).record->state.money==12345);
    CHECK(store.update(*a,2,legacy).status==p::Status::conflict); // can't discard known balance
    CHECK(store.seal_checkpoint(t.target,campaign,second,{{*a,2,legacy},{*b,1,legacy}}).status==p::Status::conflict);
    CHECK(store.seal_checkpoint(t.target,campaign,second,{{*a,2,funded},{*b,1,legacy}}).status==p::Status::created);
    auto before=store.load_checkpoint(t.target,campaign,first),after=store.load_checkpoint(t.target,campaign,second);
    CHECK(before.status==p::Status::restored&&before.members.size()==2&&!before.members[0].state.money&&!before.members[1].state.money);
    CHECK(after.status==p::Status::restored&&after.members[0].state.money==12345&&!after.members[1].state.money);
    CHECK(store.seal_checkpoint(t.target,campaign,third,{{*a,2,zero},{*b,1,high}}).status==p::Status::created);
    auto known=store.load_checkpoint(t.target,campaign,third);CHECK(known.members[0].state.money==0&&known.members[1].state.money==UINT32_MAX);
    std::cout<<"PERSONAL_CURRENCY_OK V1 legacy unknown remains readable, V2 exact balances, mixed atomic group, no implicit downgrade\n";
}
