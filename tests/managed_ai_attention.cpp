#include "oxrmp/managed_ai_attention.hpp"
#include <iostream>
using namespace oxrmp::managed_ai_attention;
#define CHECK(x) do{if(!(x)){std::cerr<<"attention line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const IdleFacts idle{true,true,true,true,true,true,true,true};
    const View view{{0,1.5,0},{0,0,1},110,25};const Vec center{0,1,6};
    int rays=0,blocks=0;
    auto target=[&](const Ray& r)->std::optional<double>{++rays;return r.distance-.15;};
    auto open=[&](const Ray&,double){++blocks;return false;};
    CHECK(observe(idle,view,center,.8,target,open)&&rays==1&&blocks==1);
    auto deny=idle;deny.no_enemy=false;CHECK(!observe(deny,view,center,.8,target,open));
    deny=idle;deny.no_script=false;CHECK(!observe(deny,view,center,.8,target,open));
    deny=idle;deny.hostile=false;CHECK(!observe(deny,view,center,.8,target,open));
    deny=idle;deny.exact_body=false;CHECK(!observe(deny,view,center,.8,target,open));
    // A native direct-class stalker and script alias both retain the
    // stock actor already visible to them, including the hostile sight case.
    auto occupied=idle;occupied.primary_visible=true;
    CHECK(!observe(occupied,view,center,.8,target,open));
    CHECK(!observe(occupied,view,center,.8,target,open,Purpose::stock_sight));
    CHECK(rays==1&&blocks==1); // no speculative guest ray while occupied

    CHECK(!observe(idle,view,{0,1,-6},.8,target,open)); // behind real eye
    CHECK(!observe(idle,view,{40,1,6},.8,target,open)&&rays==1&&blocks==1);
    CHECK(!observe(idle,view,center,.8,[](const Ray&)->std::optional<double>{return {};},open));
    CHECK(!observe(idle,view,center,.8,target,[](const Ray&,double){return true;}));
    CHECK(!observe(idle,view,center,.8,[](const Ray& r)->std::optional<double>{return r.distance+10;},open));
    auto broken=view;broken.forward={0,0,0};CHECK(!observe(idle,broken,center,.8,target,open));
    broken=view;broken.forward={0,0,std::numeric_limits<double>::quiet_NaN()};CHECK(!observe(idle,broken,center,.8,target,open));
    // Actual stock weather range and edge-of-FOV falloff. The exact
    // same physical center may be observable in clear forward view, but
    // not in dense fog or at the same distance at the edge of vision.
    const View stock{{0,0,0},{0,0,1},120,20,4,24};
    CHECK(cone(stock,{0,0,16},.8));
    CHECK(!cone(stock,{7,0,7},.8)); // 45 degrees: allowed range = 8m
    CHECK(cone(stock,{4,0,4},.8));
    auto fog=stock;fog.range=8;fog.edge_range=2;
    CHECK(!cone(fog,{0,0,9},.8)&&cone(fog,{0,0,7},.8));
    auto attack=stock;attack.cap=8;
    CHECK(!cone(attack,{0,0,9},.8)&&cone(attack,{0,0,7},.8));
    auto invalid=stock;invalid.edge_range=21;CHECK(!cone(invalid,{0,0,2},.8));
    invalid.edge_range=std::numeric_limits<double>::quiet_NaN();CHECK(!cone(invalid,{0,0,2},.8));
    // A genuine neutral/friendly relation is eligible only in the distinct
    // head-only stock-sight lane, and never competes with a primary actor
    // that the native visual memory already sees.
    auto friendly=idle;friendly.hostile=false;friendly.nonhostile=true;
    CHECK(!observe(friendly,view,center,.8,target,open));
    CHECK(observe(friendly,view,center,.8,target,open,Purpose::stock_sight));
    friendly.primary_visible=true;CHECK(!observe(friendly,view,center,.8,target,open,Purpose::stock_sight));
    friendly.primary_visible=false;friendly.no_conversation=false;CHECK(!observe(friendly,view,center,.8,target,open,Purpose::stock_sight));
    friendly.no_conversation=true;friendly.hostile=true;CHECK(!eligible(friendly,Purpose::stock_sight)&&!eligible(friendly));
    friendly.hostile=false;friendly.nonhostile=false;CHECK(!eligible(friendly,Purpose::stock_sight));
    // A real private-body observation is already admitted before ranking.
    // No endpoint order or ephemeral ID decides equal native distances.
    const SightRank friendly_near{{1,4},4.,false};
    const SightRank hostile_far{{2,1},36.,true};
    const SightRank hostile_near{{3,1},9.,true};
    const SightRank hostile_tie{{2,2},9.,true};
    const SightRank invalid_rank{{},1.,true};
    CHECK(better(hostile_far,friendly_near)&&!better(friendly_near,hostile_far));
    CHECK(better(hostile_near,hostile_far)&&!better(hostile_far,hostile_near));
    CHECK(better(hostile_tie,hostile_near)&&!better(hostile_near,hostile_tie));
    CHECK(!better(invalid_rank,hostile_near)&&better(hostile_near,invalid_rank));
    auto nonfinite=hostile_near;nonfinite.squared=std::numeric_limits<double>::quiet_NaN();
    CHECK(!valid(nonfinite)&&!better(nonfinite,hostile_near));
    // A real committed sanitized native hit can outlive the 1.2s material
    // preference while the same stock record survives. A replaced/null
    // record cannot take over a Hitted branch, even in the same frame.
    CHECK(paid_contact_current(true,0,0));
    CHECK(!paid_contact_current(false,0,0));
    CHECK(paid_contact_current(false,14,14));
    CHECK(!paid_contact_current(false,15,14)&&!paid_contact_current(false,0,14));
    CHECK(paid_hit_reaction(false,false,0,0));
    CHECK(!paid_hit_reaction(false,true,0,0));
    CHECK(!paid_hit_reaction(true,false,0,14));
    CHECK(!paid_hit_reaction(true,true,15,14));
    CHECK(paid_hit_reaction(true,true,14,14));
    CHECK(!paid_hit_reaction(true,true,14,0));
    std::cout<<"managed stock attention: exact native relation, separate hostile action and friendly sight, actual body intersection and unobstructed space\n";
}
