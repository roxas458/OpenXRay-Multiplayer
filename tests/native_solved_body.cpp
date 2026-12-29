#include "oxrmp/native_solved_body.hpp"
#include <iostream>
using namespace oxrmp;
namespace ns=native_solved_body;namespace nr=native_guest_role;namespace ng=native_guest_actor;
#define CHECK(x) do{if(!(x)){std::cerr<<"solved body line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const bootstrap::Token token{44,71,2,7};
    const ng::View actor{{17,91,{{100,0,-200},9000,750},3000,3,token,{5,17},5},16,3};
    const ng::GameClock clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false};
    const ng::GameView game{ng::game_identity(actor),token,16,5,3,4,clock};const auto own=*nr::scope(actor,game);
    const ns::Sample solved{actor.body,actor.pitch,{.7f,1.6f,.7f},.35f,{0,0,0},22,.02f,.44,ns::Stance::standing,false,false,true,false,true};
    CHECK(ns::valid(solved,22));
    ns::Frame f{ns::Op::snapshot,own,1,{77,22},solved};CHECK(ns::valid(f)&&ns::matches(actor,game,f));
    auto bytes=ns::wire::encode(f);CHECK(bytes.size()==ns::wire::size&&ns::wire::decode(bytes.data(),bytes.size()));
    CHECK(!ns::wire::decode(bytes.data(),bytes.size()-1));bytes.push_back(0);CHECK(!ns::wire::decode(bytes.data(),bytes.size()));
    // Two formerly reserved bits carry exactly the native HUD movement
    // selector. Old OV8 bytes remain unknown and canonical.
    const auto legacy=ns::wire::encode(f);const auto legacy_read=ns::wire::decode(legacy.data(),legacy.size());
    CHECK((legacy.back()&0xe0)==0&&legacy_read&&legacy_read->sample->hud_motion==ns::HudMotion::unknown);
    auto observed=f;observed.sample->hud_motion=ns::HudMotion::idle;
    const auto idle=ns::wire::encode(observed);const auto idle_read=ns::wire::decode(idle.data(),idle.size());
    CHECK(idle.size()==legacy.size()&&(idle.back()&0x60)==0x20&&idle_read&&idle_read->sample==observed.sample);
    observed.sample->moving=true;observed.sample->velocity={3.f,0.f,0.f}; // drift, native AnyMove may remain false
    const auto drifting=ns::wire::encode(observed);const auto drift_read=ns::wire::decode(drifting.data(),drifting.size());
    CHECK(ns::valid(observed)&&drift_read&&drift_read->sample->hud_motion==ns::HudMotion::idle);
    observed.sample->hud_motion=ns::HudMotion::moving;
    const auto walking=ns::wire::encode(observed);const auto walk_read=ns::wire::decode(walking.data(),walking.size());
    CHECK(walking.size()==legacy.size()&&(walking.back()&0x60)==0x40&&walk_read&&walk_read->sample==observed.sample);
    auto airborne=observed;airborne.sample->grounded=false;airborne.sample->jumping=true;
    const auto jump_bytes=ns::wire::encode(airborne);const auto jump_read=ns::wire::decode(jump_bytes.data(),jump_bytes.size());
    CHECK(ns::valid(airborne)&&jump_read&&jump_read->sample->hud_motion==ns::HudMotion::moving);
    observed.sample->hud_motion=ns::HudMotion::sprint;
    const auto running=ns::wire::encode(observed);const auto run_read=ns::wire::decode(running.data(),running.size());
    CHECK(running.size()==legacy.size()&&(running.back()&0x60)==0x60&&run_read&&run_read->sample==observed.sample);
    auto bad_hud=observed;bad_hud.sample->grounded=false;CHECK(!ns::valid(bad_hud));
    bad_hud=observed;bad_hud.sample->jumping=true;CHECK(!ns::valid(bad_hud));
    bad_hud=observed;bad_hud.sample->stance=ns::Stance::crouch;CHECK(!ns::valid(bad_hud));
    bad_hud=observed;bad_hud.sample->moving=false;CHECK(!ns::valid(bad_hud));
    bad_hud=observed;bad_hud.sample->hud_motion=ns::HudMotion(4);CHECK(!ns::valid(bad_hud));
    auto reserved=running;reserved.back()|=0x80;CHECK(!ns::wire::decode(reserved.data(),reserved.size()));
    bad_hud=f;bad_hud.sample->hud_motion=ns::HudMotion::moving;CHECK(!ns::valid(bad_hud));

    auto extended=f;extended.sample->path_distance=7.25;
    auto measured=ns::wire::encode(extended);auto decoded=ns::wire::decode(measured.data(),measured.size());
    CHECK(decoded&&decoded->sample&&decoded->sample->path_distance==extended.sample->path_distance&&measured.size()==ns::wire::size+8);
    CHECK(!ns::wire::decode(measured.data(),measured.size()-1));
    auto upgrade=ns::wire::encode({ns::Op::subscribe_path,own,0,{}, {}});
    CHECK(upgrade.size()==nr::wire::size&&ns::wire::decode(upgrade.data(),upgrade.size())->op==ns::Op::subscribe_path);
    auto psychic=extended;psychic.psyche_protocol=true;psychic.sample->psy_health_bits=managed_metabolism::capture_psy(.421875f);
    const auto psyche=ns::wire::encode(psychic);const auto projected=ns::wire::decode(psyche.data(),psyche.size());
    CHECK(psyche.size()==ns::wire::psyche_size&&projected&&projected->psyche_protocol&&projected->sample==psychic.sample);
    CHECK(!ns::wire::decode(psyche.data(),psyche.size()-1));
    auto psyche_request=ns::wire::encode({ns::Op::subscribe_psy,own,0,{}, {}});
    CHECK(psyche_request.size()==nr::wire::size&&ns::wire::decode(psyche_request.data(),psyche_request.size())->op==ns::Op::subscribe_psy);
    auto malformed=psychic;malformed.psyche_protocol=false;CHECK(!ns::valid(malformed));
    malformed=psychic;malformed.sample->path_distance.reset();CHECK(!ns::valid(malformed));
    malformed=psychic;malformed.sample->psy_health_bits=0x80000000u;CHECK(!ns::valid(malformed));
    auto invalid_wire=psyche;invalid_wire[invalid_wire.size()-ns::wire::psy_bytes]=2;CHECK(!ns::wire::decode(invalid_wire.data(),invalid_wire.size()));
    invalid_wire=psyche;invalid_wire[invalid_wire.size()-ns::wire::psy_bytes]=0;CHECK(!ns::wire::decode(invalid_wire.data(),invalid_wire.size()));
    // A real zero is different from an unavailable/legacy source. Explicit
    // unknown withdraws only the psyche meter, not the existing body/role.
    psychic.sample->psy_health_bits=0u;const auto zero_bytes=ns::wire::encode(psychic);
    const auto zero=ns::wire::decode(zero_bytes.data(),zero_bytes.size());CHECK(zero&&zero->sample->psy_health_bits==0u);
    ns::Mirror conditions;CHECK(conditions.apply(own,psychic));
    auto unavailable=psychic;unavailable.sample->psy_health_bits.reset();++unavailable.sequence;++unavailable.solved.step;
    ++unavailable.sample->body_step;unavailable.sample->elapsed_seconds+=.02;
    const auto unknown_bytes=ns::wire::encode(unavailable);const auto missing=ns::wire::decode(unknown_bytes.data(),unknown_bytes.size());
    CHECK(missing&&missing->psyche_protocol&&!missing->sample->psy_health_bits&&conditions.apply(own,*missing));
    CHECK(conditions.view()&&conditions.view()->sample&&!conditions.view()->sample->psy_health_bits);
    auto downgrade=unavailable;downgrade.psyche_protocol=false;++downgrade.sequence;++downgrade.solved.step;
    ++downgrade.sample->body_step;downgrade.sample->elapsed_seconds+=.02;
    CHECK(ns::valid(downgrade)&&!conditions.apply(own,downgrade)&&!conditions.apply(own,psychic));
    auto final=unavailable;final.op=ns::Op::withdraw;final.sample.reset();final.psyche_protocol=false;++final.sequence;
    CHECK(conditions.apply(own,final)&&!conditions.view());
    for(const double invalid:{-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()}){
        extended.sample->path_distance=invalid;CHECK(!ns::valid(extended));
    }
    auto bad=f;bad.sample->body.position[0]++;CHECK(!ns::matches(actor,game,bad));
    bad=f;bad.sample->dimensions[0]=.8f;bad.sample->dimensions[2]=.8f;CHECK(!ns::valid(bad));
    bad=f;bad.sample->body_step=21;CHECK(!ns::valid(bad)); // stale contact cannot be positive
    bad.sample->support_contact=false;CHECK(ns::valid(bad));
    bad=f;bad.sample->grounded=true;bad.sample->at_wall=true;CHECK(!ns::valid(bad));
    ns::Mirror mirror;CHECK(mirror.apply(own,f)&&mirror.view());CHECK(!mirror.apply(own,f));
    auto next=f;++next.sequence;++next.solved.step;++next.sample->body_step;next.sample->elapsed_seconds+=.02;next.sample->stance=ns::Stance::crouch;next.sample->dimensions[1]=1.f;
    CHECK(mirror.apply(own,next));bad=next;++bad.sequence;++bad.solved.role;CHECK(!mirror.apply(own,bad));
    auto withdraw=next;++withdraw.sequence;withdraw.op=ns::Op::withdraw;withdraw.sample.reset();CHECK(mirror.apply(own,withdraw)&&!mirror.view());
    ++next.sequence;++next.sequence;++next.solved.step;CHECK(!mirror.apply(own,next));
    auto req=ns::Frame{ns::Op::subscribe,own,0,{}, {}};CHECK(ns::valid(req)&&ns::wire::encode(req).size()==nr::wire::size);
    std::cout<<"OV8 exact actor+clock/role/actual solved stance, dimensions and fresh contact; no admission, no stale replay\n";
}
