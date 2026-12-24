#include "oxrmp/native_ground_scene.hpp"
#include "oxrmp/visual_overlay.hpp"
#include <cstdio>
using namespace oxrmp;
namespace ng=native_ground_scene;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native ground line %d: %s\n",__LINE__,#x);return 1;}}while(false)
int main(){
    const native_guest_actor::View own{{17,3,{{100,200,-300},9000,750},3000,6,{44,71,2,7},{5,17},5},11,19};
    const native_npc_identity::Scope scope{own.offer,own.grant,own.world,own.sequence,native_guest_actor::game_identity(own)};
    const auto model=model_id("equipments/medkit");const auto q=corpse_pose::quantize({.7071068f,0,0,.7071068f});CHECK(q);
    ng::Row dropped{1,section_id("medkit"),{100,200,-300},ng::Visual{model,*q}},withheld{2,section_id("bread"),{150,200,-300},{}};
    const ng::Frame frame{ng::Op::snapshot,scope,1,{dropped,withheld}};
    const auto bytes=ng::wire::encode(frame);CHECK(!bytes.empty());const auto decoded=ng::wire::decode(bytes.data(),bytes.size());CHECK(decoded&&decoded->rows==frame.rows);
    for(std::size_t n=0;n<bytes.size();++n)CHECK(!ng::wire::decode(bytes.data(),n));
    ng::Mirror m;CHECK(m.apply(own,frame)&&m.view()&&m.view()->rows.size()==2);
    auto foreign=frame;foreign.sequence=2;foreign.scope.grant++;CHECK(!m.apply(own,foreign));
    auto bad=frame;bad.rows[0].section=section_id("quest_item");CHECK(ng::wire::encode(bad).empty());
    bad=frame;bad.rows[0].visual->q={};CHECK(ng::wire::encode(bad).empty());
    bad=frame;bad.rows[0].visual->model=0;CHECK(ng::wire::encode(bad).empty());
    auto withdraw=frame;withdraw.sequence=2;withdraw.rows.erase(withdraw.rows.begin());CHECK(m.apply(own,withdraw));
    auto resurrect=frame;resurrect.sequence=3;CHECK(!m.apply(own,resurrect)); // retired stock drop token cannot reappear
    auto replacement=withdraw;replacement.sequence=3;replacement.rows[0].visual=ng::Visual{model,*q};CHECK(m.apply(own,replacement)); // temporarily withheld identity can become visible
    auto swapped=replacement;swapped.sequence=4;swapped.rows[0].section=section_id("bandage");CHECK(!m.apply(own,swapped));
    const ground_loot::List real{{1,dropped.section,dropped.cm},{2,withheld.section,withheld.cm}};
    CHECK(ng::matches_actual(frame.rows,real));auto wrong=real;wrong[0].position[0]++;CHECK(!ng::matches_actual(frame.rows,wrong));
    // The existing visual overlay format stays byte-identical for old peers.
    visual_overlay::Row weapon{0,8,7,0,{0,0,0},0,visual_overlay::Kind::idle};weapon.addons_known=true;weapon.addons=5;
    visual_overlay::Frame visual{own.offer,own.grant,1,{weapon}};
    const auto legacy=visual_overlay::wire::encode(visual),extended=visual_overlay::wire::encode_extended(visual);
    CHECK(!legacy.empty()&&!extended.empty()&&extended.size()==legacy.size()+2);
    const auto old=visual_overlay::wire::decode(legacy.data(),legacy.size()),modern=visual_overlay::wire::decode_extended(extended.data(),extended.size());
    CHECK(old&&!old->rows[0].addons_known&&!old->rows[0].addons&&modern&&modern->rows[0].addons_known&&modern->rows[0].addons==5);
    CHECK(!visual_overlay::wire::decode(extended.data(),extended.size()));
    weapon.addons_known=false;CHECK(!visual_overlay::valid(weapon));
}
