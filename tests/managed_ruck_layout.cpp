#include "managed_ruck_layout.hpp"
#include "managed_pm_hand.hpp"
#include <iostream>
using namespace oxrmp;
namespace h=managed_supply::hand;
using Layout=managed_supply::RuckLayout;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed layout "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    // Every held/escrow location and every insertion/erase offset. A held
    // weapon is in all/CSE children, but never in ruck. Escrow is in neither.
    for(std::size_t n=0;n<=personal::capacity;++n)for(std::size_t held=0;held<=n;++held)for(std::size_t escrow=0;escrow<=n;++escrow){
        Layout l{n,held==n?std::nullopt:std::optional<std::size_t>(held),escrow==n?std::nullopt:std::optional<std::size_t>(escrow),{}};
        if(held==escrow&&held<n){CHECK(!l.valid());continue;}
        CHECK(l.valid());std::vector<std::size_t> all,ruck;
        for(std::size_t i=0;i<n;++i){if(i!=escrow)all.push_back(i);if(i!=held&&i!=escrow)ruck.push_back(i);}
        CHECK(l.all_count()==all.size()&&l.ruck_count()==ruck.size());
        for(std::size_t i=0;i<=n;++i){
            const auto a=std::size_t(std::lower_bound(all.begin(),all.end(),i)-all.begin());
            const auto r=std::size_t(std::lower_bound(ruck.begin(),ruck.end(),i)-ruck.begin());
            CHECK(l.all_before(i)==a&&l.ruck_before(i)==r);
            if(i<n&&i!=held&&i!=escrow)CHECK(ruck[r]==i);
            if(i<n&&i!=escrow)CHECK(all[a]==i);
        }
    }
    // The independently worn outfit never consumes the primary held/offhand
    // slot. All three native indices remain exact when a row is escrowed.
    for(std::size_t n=0;n<12;++n)for(std::size_t held=0;held<=n;++held)for(std::size_t escrow=0;escrow<=n;++escrow)for(std::size_t outfit=0;outfit<=n;++outfit){
        const auto opt=[&](std::size_t at){return at==n?std::nullopt:std::optional<std::size_t>(at);};
        Layout l{n,opt(held),opt(escrow),opt(outfit)};
        if((held==escrow&&held<n)||(outfit==held&&outfit<n)||(outfit==escrow&&outfit<n)){CHECK(!l.valid());continue;}
        CHECK(l.valid());std::vector<std::size_t> all,ruck;
        for(std::size_t i=0;i<n;++i){if(i!=escrow)all.push_back(i);if(i!=held&&i!=escrow&&i!=outfit)ruck.push_back(i);}
        CHECK(l.all_count()==all.size()&&l.ruck_count()==ruck.size());
        for(std::size_t i=0;i<=n;++i){
            const auto a=std::size_t(std::lower_bound(all.begin(),all.end(),i)-all.begin());
            const auto r=std::size_t(std::lower_bound(ruck.begin(),ruck.end(),i)-ruck.begin());
            CHECK(l.all_before(i)==a&&l.ruck_before(i)==r);
            if(i<n&&i!=held&&i!=escrow&&i!=outfit)CHECK(ruck[r]==i);
            if(i<n&&i!=escrow)CHECK(all[a]==i);
        }
    }
    Layout full{64,63,0,1};CHECK(full.valid()&&full.all_count()==63&&full.ruck_count()==61&&full.all_before(63)==62&&full.ruck_before(63)==61);
    Layout bad_outfit{64,{},{},64};CHECK(!bad_outfit.valid());
    Layout wrong{1,1,{},{}};CHECK(!wrong.valid());Layout too_many{65,{},{},{}};CHECK(!too_many.valid());
    auto old=personal::managed_starter();personal::Item pm{1,personal::Kind::pm,1,627,5};
    CHECK(personal::exact_pm_condition(pm,.62731f)&&pm.condition_bits);old.items.insert(old.items.begin(),pm);
    old.items.insert(old.items.begin()+1,{2,personal::Kind::ammo9x18,12,1000,0});old.money=123;
    auto held=h::project(old,true);CHECK(held&&held->hand==1&&held->items==old.items&&held->money==old.money&&held->health==old.health);
    CHECK(!h::project(*held,true));auto back=h::project(*held,false);CHECK(back&&*back==old&&!h::project(old,false));
    auto no_pm=personal::managed_starter();CHECK(!h::project(no_pm,true));
    std::cout<<"MANAGED_RUCK_LAYOUT_OK one actual held slot/ordered ruck offsets and unchanged hand projection\n";
}
