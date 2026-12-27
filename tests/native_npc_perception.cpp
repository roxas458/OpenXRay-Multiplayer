#include "oxrmp/native_npc_perception.hpp"
#include <iostream>
using namespace oxrmp;namespace p=native_npc_perception;namespace ng=native_guest_actor;
#define CHECK(x) do{if(!(x)){std::cerr<<"perception line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const bootstrap::Token token{44,71,2,7};const ng::View own{{17,91,{{100,200,300},9000,750},0,3,token,{5,17},5},16,12};
    const auto identity=ng::game_identity(own);auto other=identity;++other.birth;
    p::Scope scope{token,16,5,11,identity};const std::uint64_t model=99;
    p::HostRow actual{3,model,p::Target::managed,true,identity};
    CHECK(p::valid(actual)&&p::for_recipient(actual,identity).engagement==p::Engagement::self);
    CHECK(p::for_recipient(actual,other).engagement==p::Engagement::other);
    actual.target=p::Target::none;CHECK(!p::valid(actual));actual.managed.reset();actual.visible=false;
    CHECK(p::valid(actual)&&p::for_recipient(actual,identity).engagement==p::Engagement::none);
    actual.target=p::Target::story;actual.visible=true;
    auto host=p::for_recipient(actual,identity);CHECK(host.engagement==p::Engagement::story&&host.visible);
    int me=1,target=2,unknown=3;std::map<const int*,p::HostRow> exact{{&target,{0,0,p::Target::story,false,{}}}};
    int calls=0;auto seen=[&](const int* current){++calls;return current==&target;};
    CHECK(!p::observe_target(3,model,&me,&unknown,exact,seen)&&!p::observe_target(3,model,&me,&me,exact,seen)&&calls==0);
    const auto idle=p::observe_target(3,model,&me,static_cast<int*>(nullptr),exact,seen);
    CHECK(idle&&idle->target==p::Target::none&&!idle->visible&&calls==0);
    const auto live=p::observe_target(3,model,&me,&target,exact,seen);
    CHECK(live&&live->target==p::Target::story&&live->visible&&calls==1);
    auto frame=p::Frame{p::Op::snapshot,scope,1,300,{host}};
    const auto bytes=p::wire::encode(frame);auto decoded=p::wire::decode(bytes.data(),bytes.size());
    CHECK(decoded&&decoded->rows==frame.rows&&decoded->source_age_ms==300);
    CHECK(!p::wire::decode(bytes.data(),bytes.size()-1));
    auto bad=frame;bad.rows[0].engagement=p::Engagement::none;CHECK(!p::valid(bad));
    bad=frame;bad.rows.push_back(host);CHECK(!p::valid(bad));
    using namespace std::chrono;const auto now=p::Clock::now();p::Mirror mirror;
    CHECK(mirror.apply(own,frame,now)&&mirror.fresh(now+milliseconds(699))&&!mirror.fresh(now+milliseconds(700)));
    CHECK(!mirror.apply(own,frame,now+milliseconds(700))); // duplicate cannot renew host observation
    ++frame.sequence;frame.rows[0].id+=max_campaign_agents;CHECK(mirror.apply(own,frame,now));
    ++frame.sequence;frame.rows[0]=host;CHECK(!mirror.apply(own,frame,now));
    frame.rows.clear();CHECK(mirror.apply(own,frame,now)&&mirror.fresh(now)->rows.empty());
    auto wrong=own;++wrong.birth;CHECK(!mirror.apply(wrong,frame,now));
    // Explicit upgraded native creature cycle, exact old bytes before it.
    const auto cycle=p::capture_cycle(p::creature_clip("stand_run_fwd_0"),.25f,1.2f,1.5f,false);
    CHECK(cycle&&p::valid(*cycle)&&cycle->at_ms==250&&cycle->total_ms==1200&&cycle->speed_milli==1500);
    CHECK(!p::capture_cycle(cycle->clip,2.f,1.f,1.f,false)&&!p::capture_cycle(cycle->clip,0.f,1.f,9.f,false));
    p::HostRow creature{3,model,p::Target::other,true,{},cycle};
    CHECK(p::valid(creature)&&!p::for_recipient(creature,identity).cycle);
    const auto cycle_only=p::cycle_only(creature);CHECK(cycle_only&&cycle_only->target==p::Target::unknown&&!cycle_only->visible);
    const auto cycle_row=p::for_recipient(*cycle_only,identity,true);
    CHECK(cycle_row.cycle==cycle&&cycle_row.engagement==p::Engagement::unknown&&!cycle_row.visible);
    p::Frame upgraded{p::Op::cycle_snapshot,scope,1,200,{cycle_row}};
    auto extended=p::wire::encode(upgraded);CHECK(extended.size()==p::wire::header+p::wire::cycle_width);
    auto back=p::wire::decode(extended.data(),extended.size());CHECK(back&&back->rows==upgraded.rows);
    CHECK(bytes.size()==p::wire::header+p::wire::width); // unchanged deployed wire
    auto invalid=upgraded;invalid.op=p::Op::snapshot;CHECK(!p::valid(invalid));
    invalid=upgraded;invalid.source_age_ms=p::cycle_ttl_ms;CHECK(!p::valid(invalid));
    invalid=upgraded;invalid.rows[0].cycle.reset();CHECK(!p::valid(invalid));
    extended.back()=2;CHECK(!p::wire::decode(extended.data(),extended.size()));
    p::Mirror newer;
    CHECK(newer.apply(own,upgraded,now)&&newer.fresh_cycles(now+milliseconds(299))&&!newer.fresh_cycles(now+milliseconds(300)));
    CHECK(newer.fresh(now+milliseconds(300))); // ordinary target view longer, not old cycle
    CHECK(!newer.apply(own,upgraded,now+milliseconds(400))); // duplicate cannot revive
    p::Frame legacy{p::Op::snapshot,scope,2,0,{host}};CHECK(!newer.apply(own,legacy,now+milliseconds(400)));
    upgraded.sequence=2;upgraded.rows.clear();CHECK(newer.apply(own,upgraded,now+milliseconds(400))&&newer.fresh_cycles(now+milliseconds(400))&&newer.fresh(now+milliseconds(400))->rows.empty());
    const auto leg=p::capture_cycle(p::creature_clip("norm_walk_ls_0"),.9f,1.f,1.f,false,3);CHECK(leg&&leg->part==3);
    p::HostRow stalker{3,model,p::Target::other,true,{},leg};
    CHECK(!p::for_recipient(stalker,identity,true).cycle&&p::for_recipient(stalker,identity,true,true).cycle==leg);
    auto legs=p::Frame{p::Op::stalker_snapshot,scope,3,200,{p::for_recipient(stalker,identity,true,true)}};
    auto leg_bytes=p::wire::encode(legs);CHECK(leg_bytes.size()==extended.size());
    auto decoded_legs=p::wire::decode(leg_bytes.data(),leg_bytes.size());CHECK(decoded_legs&&decoded_legs->rows==legs.rows);
    auto reject_legacy=legs;reject_legacy.op=p::Op::cycle_snapshot;CHECK(!p::valid(reject_legacy));
    leg_bytes[3]=std::uint8_t(p::Op::cycle_snapshot);CHECK(!p::wire::decode(leg_bytes.data(),leg_bytes.size()));
    CHECK(newer.apply(own,legs,now+milliseconds(410)));
    CHECK(newer.cycle_age(now+milliseconds(510))==300&&!newer.cycle_age(now+milliseconds(710)));
    upgraded.sequence=4;CHECK(!newer.apply(own,upgraded,now+milliseconds(520))); // no extension downgrade
    // A real host can ignore one read-only upgrade during a temporary
    // own-source gap. A queued request never proves the selected projection.
    p::SubscribeRetry retry;p::Mirror negotiated;
    const auto base=p::Op::subscribe,cycles=p::Op::subscribe_cycles,stalker_op=p::Op::subscribe_stalker;
    const auto stamp=p::Clock::time_point{}+seconds(20);
    const auto due=[&](p::Op op,int ms){return retry.due(op,negotiated.projection_rank(),stamp+milliseconds(ms));};
    CHECK(due(base,0)&&due(cycles,0)&&due(stalker_op,0));
    retry.sent(base,stamp);retry.sent(cycles,stamp);retry.sent(stalker_op,stamp);
    CHECK(!due(base,-1)&&!due(base,699)&&!due(cycles,699)&&!due(stalker_op,699));
    retry.sent(base,stamp+milliseconds(699)); // blocked enqueue does not consume attempt
    CHECK(due(base,700)&&due(cycles,700)&&due(stalker_op,700));
    auto received=legacy;received.sequence=1;received.rows.clear();
    auto wrong_actor=own;++wrong_actor.birth;
    CHECK(!negotiated.apply(wrong_actor,received,stamp+milliseconds(700))&&due(base,700));
    CHECK(negotiated.apply(own,received,stamp+milliseconds(700))&&!due(base,700));
    CHECK(due(cycles,700)&&due(stalker_op,700));
    retry.sent(cycles,stamp+milliseconds(700));retry.sent(stalker_op,stamp+milliseconds(700));
    auto received_cycles=upgraded;received_cycles.sequence=2;received_cycles.rows.clear();
    CHECK(negotiated.apply(own,received_cycles,stamp+milliseconds(900))&&negotiated.projection_rank()==2);
    CHECK(!due(cycles,1400)&&due(stalker_op,1400));
    retry.sent(stalker_op,stamp+milliseconds(1400));
    CHECK(due(stalker_op,2100));retry.sent(stalker_op,stamp+milliseconds(2100));
    CHECK(!due(stalker_op,2800)&&!due(stalker_op,9000)); // old host: bounded, no spam
    auto received_stalker=legs;received_stalker.sequence=3;received_stalker.rows.clear();
    CHECK(negotiated.apply(own,received_stalker,stamp+milliseconds(2900))&&negotiated.projection_rank()==3);
    CHECK(!due(base,9000)&&!due(cycles,9000)&&!due(stalker_op,9000));
    // Fresh role resets retries and mirror; expiry of content isn't a new
    // subscription, and empty accepted format still proves negotiation.
    retry={};negotiated={};
    CHECK(due(base,9000)&&due(cycles,9000)&&due(stalker_op,9000));
    // New peers can receive concurrently observed actual torso/head/legs
    // without changing any deployed op1--6 projection or phase bytes.
    const auto torso=p::capture_cycle(p::creature_clip("norm_torso_0_aim_0"),.4f,1.1f,1.f,false,2);
    const auto head=p::capture_cycle(p::creature_clip("head_talk_0"),.2f,.8f,1.f,false,1);
    CHECK(torso&&head);
    stalker.extra={*head,*torso};
    CHECK(p::valid(stalker)&&p::for_recipient(stalker,identity,true,true).extra.empty());
    const auto old_projection=p::for_recipient(stalker,identity,true,true);
    auto old_leg_frame=legs;old_leg_frame.rows={old_projection};
    CHECK(p::wire::encode(old_leg_frame)==p::wire::encode(legs));
    const auto parts_row=p::for_recipient(stalker,identity,true,true,true);
    CHECK(parts_row.cycle==leg&&parts_row.extra==stalker.extra);
    p::Frame parts_frame{p::Op::parts_snapshot,scope,4,125,{parts_row}};
    const auto parts_bytes=p::wire::encode(parts_frame);
    CHECK(parts_bytes.size()==p::wire::header+p::wire::cycle_width+1+2*p::wire::part_width);
    const auto roundtrip=p::wire::decode(parts_bytes.data(),parts_bytes.size());
    CHECK(roundtrip&&roundtrip->rows==parts_frame.rows);
    for(std::size_t n=0;n<parts_bytes.size();++n)CHECK(!p::wire::decode(parts_bytes.data(),n));
    auto forged=parts_bytes;forged[p::wire::header+p::wire::cycle_width]=3;
    CHECK(!p::wire::decode(forged.data(),forged.size()));
    forged=parts_bytes;forged.back()=0;CHECK(!p::wire::decode(forged.data(),forged.size())); // extra full-creature part
    auto bad_parts=parts_frame;bad_parts.rows[0].extra[1].part=head->part;CHECK(!p::valid(bad_parts));
    bad_parts=parts_frame;bad_parts.rows[0].extra[1].part=leg->part;CHECK(!p::valid(bad_parts));
    bad_parts=parts_frame;std::swap(bad_parts.rows[0].extra[0],bad_parts.rows[0].extra[1]);CHECK(!p::valid(bad_parts));
    bad_parts=parts_frame;bad_parts.rows[0].cycle=cycle;CHECK(!p::valid(bad_parts));
    bad_parts=parts_frame;bad_parts.op=p::Op::stalker_snapshot;CHECK(!p::valid(bad_parts));
    bad_parts=parts_frame;bad_parts.source_age_ms=p::cycle_ttl_ms;CHECK(!p::valid(bad_parts));
    auto head_only=stalker;head_only.cycle.reset();head_only.target=p::Target::unknown;head_only.visible=false;
    CHECK(p::cycle_only(head_only)&&!p::valid(p::for_recipient(head_only,identity,true,true))&&
          p::valid(p::for_recipient(head_only,identity,true,true,true)));
    auto dense=parts_frame;dense.rows.clear();
    for(std::uint64_t id=1;id<=17;++id){auto row=parts_row;row.id=id;dense.rows.push_back(row);}
    CHECK(p::valid(dense)&&p::wire::encode(dense).size()<=p::wire::limit);
    auto extra_npc=parts_row;extra_npc.id=18;dense.rows.push_back(extra_npc);CHECK(!p::valid(dense)&&p::wire::encode(dense).empty());
    CHECK(newer.apply(own,parts_frame,now+milliseconds(600))&&newer.projection_rank()==4);
    CHECK(newer.cycle_age(now+milliseconds(700))==225);
    auto downgrade=legs;downgrade.sequence=5;CHECK(!newer.apply(own,downgrade,now+milliseconds(700)));
    CHECK(due(p::Op::subscribe_parts,9000));retry.sent(p::Op::subscribe_parts,stamp+milliseconds(9000));
    auto accepted_parts=parts_frame;accepted_parts.sequence=1;accepted_parts.rows.clear();
    CHECK(negotiated.apply(own,accepted_parts,stamp+milliseconds(9000))&&negotiated.projection_rank()==4);
    CHECK(!due(p::Op::subscribe_parts,10000)&&!due(stalker_op,10000));
    // A real stock global/script body uses the first selected non-head
    // callback owner, every other actual non-head part, and the head.
    const auto global=p::capture_cycle(p::creature_clip("norm_escape_0"),.4f,1.3f,1.5f,false,2,true);
    CHECK(global&&global->grouped);
    auto global_legs=*global;global_legs.part=3;global_legs.at_ms=350;
    auto global_aux=*global;global_aux.part=4;global_aux.speed_milli=1000;
    p::HostRow global_host{3,model,p::Target::other,true,{},global,{*head,global_legs,global_aux}};
    CHECK(p::valid(global_host)&&p::cycle_only(global_host));
    const auto prior=p::for_recipient(global_host,identity,true,true,true);
    CHECK(!prior.cycle&&prior.extra.empty()&&prior.engagement==p::Engagement::other);
    const auto modern=p::for_recipient(global_host,identity,true,true,true,true);
    CHECK(modern.cycle==global&&modern.extra==global_host.extra);
    auto global_frame=p::Frame{p::Op::global_snapshot,scope,5,100,{modern}};
    const auto global_bytes=p::wire::encode(global_frame);
    CHECK(global_bytes.size()==p::wire::header+p::wire::cycle_width+1+3*p::wire::part_width);
    const auto read_global=p::wire::decode(global_bytes.data(),global_bytes.size());
    CHECK(read_global&&read_global->rows==global_frame.rows);
    for(std::size_t n=0;n<global_bytes.size();++n)CHECK(!p::wire::decode(global_bytes.data(),n));
    auto forged_global=global_bytes;forged_global[3]=std::uint8_t(p::Op::parts_snapshot);
    CHECK(!p::wire::decode(forged_global.data(),forged_global.size()));
    forged_global=global_bytes;forged_global.back()|=32u;
    CHECK(!p::wire::decode(forged_global.data(),forged_global.size()));
    auto incomplete_group=global_frame;incomplete_group.rows[0].extra.erase(incomplete_group.rows[0].extra.begin());
    CHECK(!p::valid(incomplete_group));
    incomplete_group=global_frame;incomplete_group.rows[0].extra[1].clip++;
    CHECK(!p::valid(incomplete_group));
    incomplete_group=global_frame;incomplete_group.rows[0].extra[1].grouped=false;
    CHECK(!p::valid(incomplete_group));
    incomplete_group=global_frame;std::swap(*incomplete_group.rows[0].cycle,incomplete_group.rows[0].extra[1]);
    CHECK(!p::valid(incomplete_group)); // not the first actual selected owner
    auto old_body=global_frame;old_body.op=p::Op::parts_snapshot;CHECK(!p::valid(old_body));
    auto ordinary_latest=parts_frame;ordinary_latest.op=p::Op::global_snapshot;
    auto modern_ordinary_bytes=p::wire::encode(ordinary_latest);
    modern_ordinary_bytes[3]=std::uint8_t(p::Op::parts_snapshot);
    CHECK(modern_ordinary_bytes==parts_bytes); // ordinary op8 remains byte-for-byte unchanged
    CHECK(newer.apply(own,global_frame,now+milliseconds(700))&&newer.projection_rank()==5);
    parts_frame.sequence=6;CHECK(!newer.apply(own,parts_frame,now+milliseconds(800)));
    CHECK(due(p::Op::subscribe_global,10000));retry.sent(p::Op::subscribe_global,stamp+milliseconds(10000));
    global_frame.sequence=2;CHECK(negotiated.apply(own,global_frame,stamp+milliseconds(10200))&&negotiated.projection_rank()==5);
    CHECK(!due(p::Op::subscribe_global,11000));
    // Actual ordinary stock head/shoulder/spine callback inputs have
    // independent exact rig and no selected-target claim.
    const auto identity_q=corpse_pose::quantize({0.f,0.f,0.f,1.f});
    const auto turn_q=corpse_pose::quantize({0.f,.70710678f,0.f,.70710678f});
    CHECK(identity_q&&turn_q);
    p::SightPose sight{777,{7,9,5},{*turn_q,*identity_q,*identity_q}};
    CHECK(p::valid(sight));auto sight_host=stalker;sight_host.sight=sight;
    CHECK(p::valid(sight_host));
    CHECK(!p::for_recipient(sight_host,identity,true,true,true,true).sight);
    const auto sight_row=p::for_recipient(sight_host,identity,true,true,true,true,true);
    CHECK(sight_row.sight&&*sight_row.sight==sight);
    p::Frame sight_frame{p::Op::sight_snapshot,scope,6,100,{sight_row}};
    const auto sight_bytes=p::wire::encode(sight_frame);
    CHECK(sight_bytes.size()==parts_bytes.size()+1+p::wire::sight_payload);
    const auto sight_roundtrip=p::wire::decode(sight_bytes.data(),sight_bytes.size());
    CHECK(sight_roundtrip&&sight_roundtrip->rows==sight_frame.rows);
    for(std::size_t n=0;n<sight_bytes.size();++n)CHECK(!p::wire::decode(sight_bytes.data(),n));
    auto forged_sight=sight_bytes;forged_sight[3]=std::uint8_t(p::Op::global_snapshot);
    CHECK(!p::wire::decode(forged_sight.data(),forged_sight.size()));
    forged_sight=sight_bytes;forged_sight[parts_bytes.size()]=2;
    CHECK(!p::wire::decode(forged_sight.data(),forged_sight.size()));
    auto bad_sight=sight_frame;bad_sight.rows[0].sight->bones[1]=bad_sight.rows[0].sight->bones[0];
    CHECK(!p::valid(bad_sight));
    bad_sight=sight_frame;bad_sight.rows[0].sight->rotations[0]={};
    CHECK(!p::valid(bad_sight));
    bad_sight=sight_frame;bad_sight.op=p::Op::global_snapshot;CHECK(!p::valid(bad_sight));
    bad_sight=sight_frame;bad_sight.rows[0].cycle=cycle;bad_sight.rows[0].extra.clear();CHECK(!p::valid(bad_sight));
    bad_sight=sight_frame;bad_sight.rows[0].cycle=global;bad_sight.rows[0].extra=global_host.extra;CHECK(!p::valid(bad_sight));
    bad_sight=sight_frame;bad_sight.source_age_ms=p::cycle_ttl_ms;CHECK(!p::valid(bad_sight));
    auto sight_only=sight_host;sight_only.cycle.reset();sight_only.extra.clear();sight_only.target=p::Target::unknown;sight_only.visible=false;
    CHECK(p::cycle_only(sight_only)&&!p::valid(p::for_recipient(sight_only,identity,true,true,true,true))&&
          p::valid(p::for_recipient(sight_only,identity,true,true,true,true,true)));
    auto prior_group=global_frame;prior_group.sequence=5;prior_group.op=p::Op::sight_snapshot;
    auto new_group=p::wire::encode(prior_group);
    CHECK(!new_group.empty()&&new_group.back()==0);new_group.pop_back();new_group[3]=std::uint8_t(p::Op::global_snapshot);
    CHECK(new_group==global_bytes); // exact prior op10 group bytes
    CHECK(newer.apply(own,sight_frame,now+milliseconds(800))&&newer.projection_rank()==6);
    auto stale_global=global_frame;stale_global.sequence=7;CHECK(!newer.apply(own,stale_global,now+milliseconds(900)));
    CHECK(due(p::Op::subscribe_sight,11000));retry.sent(p::Op::subscribe_sight,stamp+milliseconds(11000));
    sight_frame.sequence=3;CHECK(negotiated.apply(own,sight_frame,stamp+milliseconds(11200))&&negotiated.projection_rank()==6);
    CHECK(!due(p::Op::subscribe_sight,12000));
    // Shortest-arc interpolation stays within real native observations.
    auto straight=sight;straight.rotations[0]=*identity_q;
    p::SightTrack look_track;
    CHECK(look_track.accept(straight,10,now)&&look_track.sample(now)&&*look_track.sample(now)==straight);
    CHECK(look_track.accept(sight,11,now+milliseconds(100)));
    const auto midpoint=look_track.sample(now+milliseconds(160));
    const auto expected_mid=corpse_pose::blend_rotation(*identity_q,*turn_q,.5);
    CHECK(midpoint&&expected_mid&&midpoint->rotations[0]==*expected_mid);
    CHECK(look_track.accept(sight,12,now+milliseconds(160))); // identical heartbeat keeps segment
    CHECK(look_track.sample(now+milliseconds(220))&&*look_track.sample(now+milliseconds(220))==sight);
    CHECK(!look_track.accept(straight,11,now+milliseconds(230)));
    CHECK(!look_track.accept(straight,12,now+milliseconds(230)));
    CHECK(!look_track.sample(now+milliseconds(660)));
    const auto corrected=p::advance_phase(*leg,.97f,200);CHECK(corrected&&std::abs(*corrected-.13f)<.001f);
    auto stop=*leg;stop.stop=true;const auto terminal=p::advance_phase(stop,.97f,200);CHECK(terminal&&std::abs(*terminal-.97f)<.001f);
    CHECK(!p::advance_phase(*leg,.97f,500)&&!p::advance_phase(*leg,.5f,0));
    // A newer raw native phase can advance while its estimated local
    // residence shrinks. Keep the living finite stock action monotone.
    auto finite_prior=*leg;finite_prior.stop=true;finite_prior.at_ms=400;
    auto finite_jitter=finite_prior;finite_jitter.at_ms=450;
    const auto hold=p::pace_phase(finite_jitter,finite_prior,.97f,.65f,.55f);
    CHECK(hold&&!hold->exact&&hold->phase==.65f);
    const auto advance=p::pace_phase(finite_jitter,finite_prior,.97f,.4f,.55f);
    CHECK(advance&&advance->exact&&advance->phase==.55f);
    auto finite_restart=finite_jitter;finite_restart.at_ms=100;
    const auto reset=p::pace_phase(finite_restart,finite_jitter,.97f,.85f,.2f);
    CHECK(reset&&reset->exact&&reset->phase==.2f); // actual lower source phase, not arrival-age rewind
    finite_restart.at_ms=449;
    const auto quantized=p::pace_phase(finite_restart,finite_jitter,.97f,.85f,.2f);
    CHECK(quantized&&!quantized->exact&&quantized->phase==.85f);
    auto loop_jitter=*leg;loop_jitter.at_ms=300;
    const auto paced=p::pace_phase(loop_jitter,*leg,.97f,.6f,.35f);
    CHECK(paced&&!paced->exact&&paced->phase<.6f&&paced->phase>.56f);
    const auto circular=p::pace_phase(loop_jitter,*leg,.97f,.95f,.02f);
    CHECK(circular&&!circular->exact&&circular->phase>=0.f&&circular->phase<.02f);
    const auto first_phase=p::pace_phase(loop_jitter,std::nullopt,.97f,0.f,.35f);
    CHECK(first_phase&&first_phase->exact&&first_phase->phase==.35f);
    std::cout<<"Native NPC perception scope, target privacy, actual cycle/leg phase and age OK\n";
}
