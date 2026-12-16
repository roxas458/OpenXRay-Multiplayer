#include "oxrmp/actor_registry.hpp"
#include "oxrmp/contacts.hpp"
using namespace oxrmp;
struct Actor {
    static int living;
    Actor(std::uint64_t,std::uint64_t) { ++living; }
    ~Actor() { --living; }
};
int Actor::living=0;
int main() {
    ActorRegistry<Actor> registry;
    if(registry.ensure(0)) return 1;
    auto* a=registry.ensure(2); if(!a || Actor::living!=1) return 2;
    auto old=a->token;
    if(registry.ensure(2)->token!=old || !registry.resolve(2,old)) return 3;
    registry.entries().erase(2);
    if(Actor::living || registry.resolve(2,old)) return 4;
    auto* b=registry.ensure(2); if(!b || b->token==old) return 5;
    for(unsigned i=3;i<=8;++i) if(!registry.ensure(i)) return 6;
    if(registry.ensure(9) || Actor::living!=7) return 7;
    auto token=b->token; registry.clear();
    if(Actor::living || registry.resolve(2,token) || registry.ensure(2)->token==token) return 8;
    Contacts c;
    std::map<std::uint64_t,ActorBounds> bounds{{0,bounds_for({0,0,0},Motion::idle)},{1,bounds_for({0.4f,0,0},Motion::idle)}};
    auto e=c.update(bounds); if(e.size()!=1 || !e[0].entered) return 9;
    if(!c.update(bounds).empty()) return 10;
    bounds.erase(1); e=c.update(bounds);
    if(e.size()!=1 || e[0].entered || !c.update(bounds).empty()) return 11;
    registry.clear();
    auto* a2=registry.ensure(2); auto* a3=registry.ensure(3);
    if(!a2 || !a3) return 13;
    auto keep_token=a2->token, removed_token=a3->token;
    unsigned removed=0;
    registry.retain([](std::uint64_t peer){return peer==2;},
        [&](std::uint64_t peer,std::uint64_t token){if(peer==3 && token==removed_token) ++removed;});
    if(removed!=1 || Actor::living!=1 || !registry.resolve(2,keep_token) || registry.resolve(3,removed_token)) return 14;
    if(registry.ensure(3)->token==removed_token) return 15;
    registry.clear(); return Actor::living?12:0;
}
