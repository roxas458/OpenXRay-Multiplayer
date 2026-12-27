#include "managed_pm_reload.hpp"
#include <iostream>
using namespace oxrmp;
namespace r=managed_supply::reload;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed PM reload "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    using K=personal::Kind;
    lifetime::Owner exact,wrong;
    r::Journal journal;CHECK(journal.begin(exact.mark())&&journal.blocked()&&journal.owns(exact.mark()));
    CHECK(!journal.begin(wrong.mark())&&!journal.finish(wrong.mark())&&journal.blocked());
    journal.fail();CHECK(journal.blocked()&&!journal.owns(exact.mark())&&!journal.finish(exact.mark())&&!journal.begin(exact.mark()));
    journal.reset_world();CHECK(journal.begin(exact.mark())&&journal.finish(exact.mark())&&!journal.blocked());
    CHECK(journal.begin(exact.mark()));exact.retire();CHECK(!journal.owns(exact.mark())&&!journal.finish(exact.mark())&&journal.blocked());journal.reset_world();
    // A final local verification may fail after the synchronous operation
    // released its journal. The exact owner can fence that uncertainty;
    // another owner or retired mark cannot poison the replacement world.
    lifetime::Owner post,foreign;
    CHECK(journal.begin(post.mark())&&journal.finish(post.mark())&&!journal.blocked());
    CHECK(journal.fault_after(post.mark())&&journal.blocked()&&!journal.begin(foreign.mark()));
    CHECK(journal.fault_after(post.mark())&&!journal.fault_after(foreign.mark())&&!journal.finish(post.mark()));
    journal.reset_world();post.retire();
    CHECK(!journal.fault_after(post.mark())&&!journal.blocked());
    CHECK(journal.begin(foreign.mark())&&!journal.fault_after(post.mark())&&journal.owns(foreign.mark()));
    CHECK(journal.fault_after(foreign.mark())&&journal.blocked()&&!journal.owns(foreign.mark()));journal.reset_world();
    // Gear can hold a transaction mark distinct from the actual physical
    // role. Retirement of another member observes the actual role, not the
    // transaction mark, and may never treat a fault as healthy activity.
    lifetime::Owner actual_role,actual_transaction,unrelated;
    CHECK(journal.retirement_activity(actual_role.mark())==false);
    CHECK(journal.begin(actual_transaction.mark(),actual_role.mark())&&journal.owns(actual_transaction.mark()));
    CHECK(journal.retirement_activity(actual_role.mark())==true&&!journal.retirement_activity(unrelated.mark()));
    CHECK(!journal.retirement_activity(actual_transaction.mark())&&journal.blocked());
    journal.fail();CHECK(!journal.retirement_activity(actual_role.mark())&&journal.blocked());journal.reset_world();
    CHECK(journal.retirement_activity(actual_role.mark())==false);
    for(unsigned loaded=0;loaded<=8;++loaded)for(unsigned loose=1;loose<=64;++loose){
        auto state=personal::managed_starter();state.health=713;state.money=529;
        personal::Item pm{1,K::pm,1,627,static_cast<std::uint8_t>(loaded)};
        CHECK(personal::exact_pm_condition(pm,.62731f)&&pm.condition_bits);
        const personal::Item ammo{2,K::ammo9x18,static_cast<std::uint16_t>(loose),1000,0};
        state.items.insert(state.items.begin(),ammo);state.items.insert(state.items.begin(),pm);
        CHECK(pending_inventory::managed_state(state));
        const auto plan=r::project(state);
        if(loaded==8){CHECK(!plan);continue;}
        const auto moved=std::min<unsigned>(8-loaded,loose);
        CHECK(plan&&plan->before==state&&plan->moved==moved&&plan->pm_before==pm&&plan->ammo_before==ammo);
        CHECK(plan->pm_after.id==pm.id&&plan->pm_after.condition==pm.condition&&plan->pm_after.condition_bits==pm.condition_bits&&plan->pm_after.rounds==loaded+moved);
        CHECK(bool(plan->ammo_after)==(loose>moved));
        const unsigned remains=plan->ammo_after?plan->ammo_after->count:0;
        CHECK(remains==loose-moved&&loaded+loose==plan->pm_after.rounds+remains);
        CHECK(plan->after.health==state.health&&plan->after.money==state.money&&plan->after.hand==0);
        if(plan->ammo_after)CHECK(plan->ammo_after->id==ammo.id&&plan->ammo_after->condition==1000&&!plan->ammo_after->rounds);
        CHECK(plan->after.items.front()==plan->pm_after);
        const auto supplies=personal::managed_starter().items;
        CHECK(std::equal(supplies.begin(),supplies.end(),plan->after.items.begin()+(remains?2:1)));
        CHECK(pending_inventory::managed_carry_units(plan->after)==pending_inventory::managed_carry_units(state)-(remains?0:1));
        CHECK(!r::project(plan->after)); // full PM or actual empty box; replay cannot create cartridges
    }
    auto s=personal::managed_starter();CHECK(!r::project(s));
    s.items.insert(s.items.begin(),{1,K::pm,1,1000,0});CHECK(!r::project(s));
    s.items.insert(s.items.begin()+1,{2,K::ammo9x18,8,1000,0});CHECK(r::project(s));
    auto hand=s;hand.hand=1;auto held=r::project(hand);CHECK(held&&held->after.hand==1&&held->after.items.front().rounds==8);
    auto dead=s;dead.health=0;CHECK(!r::project(dead));
    auto unknown=s;unknown.money.reset();CHECK(!r::project(unknown));
    auto too_many=s;too_many.items[1].count=65;CHECK(!r::project(too_many));
    auto another=s;another.items.push_back({9,K::ammo9x18,1,1000,0});CHECK(!r::project(another));
    std::cout<<"MANAGED_PM_RELOAD_OK exact conservation/physical empty box/unchanged assets, no native action permission\n";
}
