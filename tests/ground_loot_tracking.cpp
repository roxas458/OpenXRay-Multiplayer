#include "../adapters/openxray16/ground_loot_tracking.hpp"
#include "oxrmp/ground_loot.hpp"
#include <map>
#include <cstdlib>

static void check(bool ok) { if (!ok) std::abort(); }

int main() {
    using namespace oxrmp::ground_tracking;
    Tracker<2> t;
    check(!t.note(0,8));
    check(t.enter({3,6,9}));
    check(!t.enter({3,6,9}));
    check(!t.note(UINT16_MAX,8));
    check(!t.note(1,0));
    check(t.note(42,8));
    check(t.note(42,8));
    check(t.note(3,10));
    check(!t.note(5,12)); // never evict a real drop to fit a third
    auto rows=t.collect([](const Binding& b){return b.section!=0;});
    check(rows.size()==2 && rows[0].local==42 && rows[1].local==3 &&
        rows[0].token<rows[1].token && rows[0].token!=42);
    const auto old=rows[0].token;
    t.gone(42); // actual owner pickup or destroyed object
    check(t.note(42,8));
    rows=t.collect([](const Binding& b){return b.local==42;});
    check(rows.size()==1 && rows[0].token>old && rows[0].section==8);
    check(t.collect([](const Binding&){return false;}).empty()); // unrelated NPC took it
    check(t.note(8,8));
    check(t.enter({3,6,10})); // rollback generation without changing connection
    check(t.collect([](const Binding&){return true;}).empty());
    check(t.note(8,8));
    check(t.enter({3,7,10})); // same endpoint but changed native level
    check(t.collect([](const Binding&){return true;}).empty());
    check(t.note(9,8));
    check(t.enter({4,7,10})); // reconnect, IDs can be reused
    check(t.collect([](const Binding&){return true;}).empty());
    t.enter({}); check(!t.note(8,8));

    // Locally installed world mesh or nothing. No user/peer supplied resource names.
    for(const char* name:{"bandage","medkit","antirad","bread","kolbasa","conserva"}) {
        const auto* local=oxrmp::ground_loot::local_section(oxrmp::section_id(name));
        check(local && std::string_view(local)==name);
    }
    check(oxrmp::ground_loot::local_section(oxrmp::section_id("wpn_pm"))==nullptr);
    check(oxrmp::ground_loot::local_section(0)==nullptr);
    check(!foreign(1,1,1) && !foreign(0,1,1) && !foreign(2,0,1) && !foreign(2,1,0) && foreign(2,1,1));
    check(!ordinary(Facts{}));
    Facts f; f.generated=f.takeable=f.live=f.eatable=true;
    check(ordinary(f)); f.quest=true;check(!ordinary(f));f.quest=false;f.story=true;check(!ordinary(f));
    f.story=false;f.script=true;check(!ordinary(f));f.script=false;f.special=true;check(!ordinary(f));
    f.special=false;f.generated=false;check(!ordinary(f));
    std::map<int,int> visuals{{1,1},{2,2}};
    prune(visuals,std::set<int>{2,4});
    check(visuals.size()==1 && visuals.count(2));
    prune(visuals,std::set<int>{});
    check(visuals.empty());
    return 0;
}
