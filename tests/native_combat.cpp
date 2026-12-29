#include "oxrmp/native_combat.hpp"
#include "pending_resident_display.hpp"
#include "pending_resident_book.hpp"
#include "stock_weapon_animation.hpp"
#include <iostream>
#include <stdexcept>
using namespace oxrmp;namespace nc=native_combat;namespace vo=visual_overlay;namespace ng=native_guest_actor;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("OV9 line ")+std::to_string(__LINE__)+": " #x);}while(false)
int main()try{
    const bootstrap::Token token{44,71,2,7};const ng::View own{{17,91,{{100,200,300},9000,750},0,3,token,{5,17},5},16,12};
    const nc::Scope scope{token,16,5,11,ng::game_identity(own)};
    const auto body=model_id("actors/hero_starter"),gun=section_id("wpn_pm"),mesh=model_id("weapons/pm/model");
    const auto aim=vo::clip_id("norm_torso_1_aim_0",vo::Kind::aim),fire=vo::clip_id("norm_torso_1_attack_1",vo::Kind::fire);CHECK(aim&&fire&&!vo::clip_id("norm_torso_1_aim_1",vo::Kind::aim));
    // Pinned actor blend families are exact for the current equipped slot,
    // crouch, actual zoom and active reload phase. A higher-weight outgoing
    // gun blend is not an event for the new active gun.
    namespace sw=stock_weapon_animation;
    sw::State wi{2,false,false,false,true,sw::Phase::fire,0};
    auto names=sw::action_names(wi,vo::Kind::fire);
    CHECK(sw::matches(names,"norm_torso_2_attack_1")&&!sw::matches(names,"norm_torso_1_attack_1")&&!sw::matches(names,"norm_torso_2_attack_0"));
    wi.zoom=true;wi.crouch=true;names=sw::action_names(wi,vo::Kind::fire);
    CHECK(sw::matches(names,"cr_torso_2_attack_0")&&!sw::matches(names,"cr_torso_2_attack_1")&&!sw::matches(names,"norm_torso_2_attack_0"));
    wi.phase=sw::Phase::reload;wi.reload_phase=2;names=sw::action_names(wi,vo::Kind::reload);
    CHECK(sw::matches(names,"cr_torso_2_reload_2")&&!sw::matches(names,"cr_torso_2_reload_0"));
    wi.phase=sw::Phase::idle;wi.reload_phase=0;
    CHECK(sw::hold_name(wi,sw::HoldMotion::walk)=="cr_torso_2_aim_0"&&sw::matches(sw::action_names(wi,vo::Kind::aim),"cr_torso_2_aim_0"));
    wi.zoom=false;CHECK(sw::hold_name(wi,sw::HoldMotion::walk)=="cr_torso_2_aim_2"&&sw::hold_name(wi,sw::HoldMotion::run)=="cr_torso_2_aim_3");
    CHECK(!sw::matches(sw::action_names(wi,vo::Kind::aim),"cr_torso_2_aim_0"));
    wi.ordinary_stance=false;CHECK(sw::hold_name(wi,sw::HoldMotion::idle).empty());
    wi.ordinary_stance=true;wi.slot=0;CHECK(!sw::valid(wi)&&sw::hold_name(wi,sw::HoldMotion::idle).empty());
    wi.slot=1;wi.knife=true;wi.phase=sw::Phase::fire2;
    CHECK(sw::matches(sw::action_names(wi,vo::Kind::fire),"cr_all_1_attack_1")&&!sw::matches(sw::action_names(wi,vo::Kind::fire),"cr_all_1_attack_0"));
    // A queued optional subscription may be ignored during a transient
    // exact owner-source gap. Retry the same read-only projection a bounded
    // number of times until an actual compatible receipt, not send success.
    nc::SubscribeRetry retry;
    for(auto op:{nc::Op::subscribe,nc::Op::subscribe_timed,nc::Op::subscribe_shots_latest,nc::Op::subscribe_shots}){
        CHECK(retry.due(op,1000));retry.sent(op,1000);
        CHECK(!retry.due(op,1699)&&retry.due(op,1700));
    }
    retry.observe(nc::Op::snapshot);CHECK(!retry.due(nc::Op::subscribe,1700)&&retry.due(nc::Op::subscribe_timed,1700));
    retry.observe(nc::Op::timed_snapshot);CHECK(!retry.due(nc::Op::subscribe_timed,1700)&&retry.due(nc::Op::subscribe_shots_latest,1700));
    retry.observe(nc::Op::shot_receipt);CHECK(!retry.due(nc::Op::subscribe_shots,1700)&&retry.due(nc::Op::subscribe_shots_latest,1700));
    retry.observe(nc::Op::latest_shot_receipt);CHECK(!retry.due(nc::Op::subscribe_shots_latest,1700));
    nc::SubscribeRetry latest;latest.observe(nc::Op::latest_shot_receipt);
    CHECK(!latest.due(nc::Op::subscribe_shots,1000)&&!latest.due(nc::Op::subscribe_shots_latest,1000)&&latest.due(nc::Op::subscribe_timed,1000));
    nc::SubscribeRetry old_peer;
    for(unsigned n=0;n<4;++n){const auto at=1000+700*n;CHECK(old_peer.due(nc::Op::subscribe_timed,at));old_peer.sent(nc::Op::subscribe_timed,at);}
    CHECK(!old_peer.due(nc::Op::subscribe_timed,10000));
    old_peer.observe(nc::Op::withdraw);CHECK(!old_peer.due(nc::Op::subscribe,10000)&&!old_peer.due(nc::Op::subscribe_shots_latest,10000));
    // Real state with an unavailable local animation is not a fabricated shot.
    nc::Row host{nc::Domain::host,0,0,0,0,body,gun,{vo::Kind::aim,aim,mesh,1000,true},5,{10,20,30},9000};
    nc::Row player{nc::Domain::companion,22,44,55,100,body,gun,{vo::Kind::fire,0,mesh,900,false},0,{10,20,30},9000};
    nc::Row npc{nc::Domain::npc,22,0,0,0,body,0,{vo::Kind::death,vo::clip_id("death_1",vo::Kind::death),0,0,false},0,{10,20,30},0};
    CHECK(nc::valid(host)&&nc::valid(player)&&nc::valid(npc));
    // Coalesce only stationary monotone solver-step changes until the next
    // timed heartbeat; never hide a changed item, pose, incarnation or leave.
    auto idle_player=player;idle_player.stock.kind=vo::Kind::idle;
    auto later_player=idle_player;++later_player.step;CHECK(nc::same_visual_state({host,idle_player},{host,later_player}));
    CHECK(!nc::same_visual_state({host,later_player},{host,idle_player}));
    auto changed_player=later_player;changed_player.cm[0]++;CHECK(!nc::same_visual_state({host,idle_player},{host,changed_player}));
    changed_player=later_player;changed_player.addons=2;CHECK(!nc::same_visual_state({host,idle_player},{host,changed_player}));
    changed_player=later_player;changed_player.stock.health--;CHECK(!nc::same_visual_state({host,idle_player},{host,changed_player}));
    changed_player=later_player;changed_player.birth++;CHECK(!nc::same_visual_state({host,idle_player},{host,changed_player}));
    changed_player=later_player;changed_player.role++;CHECK(!nc::same_visual_state({host,idle_player},{host,changed_player}));
    changed_player=player;++changed_player.step;CHECK(!nc::same_visual_state({host,player},{host,changed_player})); // active state cadence unchanged
    CHECK(!nc::same_visual_state({host,player},{host}));
    // An actual shot receipt has its own closed wire shape and cannot be
    // converted into a command or a synthetic local clip.
    auto firing=host;firing.stock={vo::Kind::fire,fire,mesh,1000,false};
    const nc::Shot actual_shot{nc::Domain::host,0,1,body,gun,mesh,fire,5,{10,20,30},25};
    CHECK(nc::valid(actual_shot)&&nc::matches_shot(firing,actual_shot)&&!nc::matches_shot(host,actual_shot));
    const auto shot_bytes=nc::wire::encode(nc::ShotReceipt{scope,actual_shot});CHECK(shot_bytes.size()==nc::wire::shot_size);
    const auto decoded_shot=nc::wire::shot(shot_bytes.data(),shot_bytes.size());
    CHECK(decoded_shot&&nc::same_owner(decoded_shot->scope,scope)&&decoded_shot->shot.serial==1&&decoded_shot->shot.cm==actual_shot.cm&&decoded_shot->shot.source_age_ms==25);
    CHECK(!nc::wire::decode(shot_bytes.data(),shot_bytes.size()));
    for(std::size_t n=0;n<shot_bytes.size();++n)CHECK(!nc::wire::shot(shot_bytes.data(),n));
    auto changed_shot=actual_shot;changed_shot.serial=2;CHECK(nc::matching_shot(&firing,{actual_shot,changed_shot})==2);
    changed_shot.clip=0;CHECK(nc::valid(changed_shot)&&!nc::matches_shot(firing,changed_shot));
    changed_shot=actual_shot;changed_shot.addons=0;CHECK(!nc::matches_shot(firing,changed_shot));
    changed_shot=actual_shot;changed_shot.model++;CHECK(!nc::matches_shot(firing,changed_shot));
    changed_shot=actual_shot;changed_shot.serial=0;CHECK(!nc::valid(changed_shot));
    changed_shot=actual_shot;changed_shot.source_age_ms=nc::shot_ttl_ms;CHECK(!nc::valid(changed_shot));
    changed_shot=actual_shot;changed_shot.domain=nc::Domain::companion;changed_shot.id=22;CHECK(!nc::valid(changed_shot));
    // Optional disposable receipt adds only the exact snapshot anchor. The
    // same held model in a later snapshot cannot revive an old discharge.
    const nc::ShotReceipt anchored{scope,actual_shot,9};const auto latest_bytes=nc::wire::encode(anchored);
    CHECK(latest_bytes.size()==nc::wire::latest_shot_size&&latest_bytes[3]==std::uint8_t(nc::Op::latest_shot_receipt));
    const auto decoded_latest=nc::wire::shot(latest_bytes.data(),latest_bytes.size());
    CHECK(decoded_latest&&decoded_latest->snapshot_sequence==9&&nc::same_owner(decoded_latest->scope,scope));
    CHECK(!nc::wire::decode(latest_bytes.data(),latest_bytes.size())&&!nc::wire::shot(latest_bytes.data(),latest_bytes.size()-1));
    auto bad_anchor=latest_bytes;std::fill(bad_anchor.end()-4,bad_anchor.end(),0);CHECK(!nc::wire::shot(bad_anchor.data(),bad_anchor.size()));
    auto latest_sub=nc::wire::encode(nc::Frame{nc::Op::subscribe_shots_latest,scope,0,{}});
    CHECK(latest_sub.size()==nc::wire::header&&nc::wire::decode(latest_sub.data(),latest_sub.size())->op==nc::Op::subscribe_shots_latest);
    const nc::Frame anchor_frame{nc::Op::timed_snapshot,scope,9,{firing},{60}};
    auto anchor_view=std::make_shared<const nc::Frame>(anchor_frame);CHECK(nc::anchored_shot(anchor_view,*decoded_latest));
    auto newer=anchor_frame;++newer.sequence;CHECK(!nc::anchored_shot(std::make_shared<const nc::Frame>(newer),anchored));
    auto wrong_scope=anchor_frame;++wrong_scope.scope.actor_sequence;CHECK(!nc::anchored_shot(std::make_shared<const nc::Frame>(wrong_scope),anchored));
    auto other_gear=anchor_frame;other_gear.rows.front().addons=0;CHECK(!nc::anchored_shot(std::make_shared<const nc::Frame>(other_gear),anchored));
    CHECK(!nc::anchored_shot(nc::presentation(anchor_view,440),anchored));
    const auto empty_anchor=nc::empty_timed(anchor_view);CHECK(empty_anchor&&empty_anchor->rows.empty()&&empty_anchor->sequence==9&&!nc::anchored_shot(empty_anchor,anchored)&&nc::timed_deaths(empty_anchor));
    CHECK(nc::anchored_shot({},*decoded_shot)); // old numeric readback remains compatible
    // Dense far stock observations with smaller IDs used to occupy every
    // capped row. The real nearby high-ID shooter survives recipient ranking.
    nc::Rows dense{host,player};auto shooter=player;shooter.domain=nc::Domain::npc;shooter.birth=shooter.role=shooter.step=0;
    shooter.stock.clip=fire;shooter.id=230;shooter.cm={101,200,300};CHECK(nc::valid(shooter));
    for(std::uint64_t id=1;id<=25;++id){auto remote=shooter;remote.id=id;remote.cm={20000,200,300};dense.push_back(remote);}
    for(std::uint64_t id=70;id<=90;++id){auto local=shooter;local.id=id;local.cm={3000+std::int32_t(id)*100,200,300};dense.push_back(local);}
    dense.push_back(shooter);
    const auto selected=nc::recipient_rows(dense,own.body.position);CHECK(selected.size()==nc::max_rows);
    CHECK(std::any_of(selected.begin(),selected.end(),[&](const auto& row){return row==shooter;}));
    CHECK(std::none_of(selected.begin(),selected.end(),[](const auto& row){return row.domain==nc::Domain::npc&&row.id<26;}));
    CHECK(std::is_sorted(selected.begin(),selected.end(),[](const auto& a,const auto& b){return a.key()<b.key();}));
    const nc::Frame frame{nc::Op::snapshot,scope,1,{host,npc,player}};const auto bytes=nc::wire::encode(frame);CHECK(!bytes.empty()&&bytes[2]==9&&bytes.size()<1200);
    const auto decoded=nc::wire::decode(bytes.data(),bytes.size());CHECK(decoded&&decoded->rows==frame.rows);
    // Legacy codec is byte-identical; only explicitly timed receipts carry
    // original source age per row. An old source expires independently of
    // a fresh sibling, even if they arrive in the same reliable snapshot.
    CHECK(bytes.size()==nc::wire::header+3*nc::wire::width&&decoded->source_age_ms.empty());
    auto timed=frame;timed.op=nc::Op::timed_snapshot;timed.sequence=2;timed.source_age_ms={20,350,399};
    const auto dated=nc::wire::encode(timed);CHECK(dated.size()==bytes.size()+6&&dated[3]==5);
    const auto read_timed=nc::wire::decode(dated.data(),dated.size());CHECK(read_timed&&read_timed->rows==timed.rows&&read_timed->source_age_ms==timed.source_age_ms);
    auto invalid_age=timed;invalid_age.source_age_ms.back()=400;CHECK(!nc::valid(invalid_age)&&nc::wire::encode(invalid_age).empty());
    invalid_age=timed;invalid_age.source_age_ms.pop_back();CHECK(!nc::valid(invalid_age));
    auto disguised=dated;disguised[3]=2;CHECK(!nc::wire::decode(disguised.data(),disguised.size()));
    CHECK(!nc::wire::decode(dated.data(),dated.size()-1));
    auto timed_view=std::make_shared<const nc::Frame>(*read_timed);
    auto initial=nc::presentation(timed_view,100);CHECK(initial&&initial->rows.size()==3);
    const auto death=nc::timed_deaths(initial);CHECK(death&&death->rows.size()==1&&death->rows.front().id==npc.id&&death->rows.front().clip==npc.stock.clip);
    auto partial=nc::presentation(timed_view,150);CHECK(partial&&partial->rows.size()==1&&partial->rows.front()==host);
    CHECK(nc::timed_deaths(partial)&&nc::timed_deaths(partial)->rows.empty());
    auto withdrawn=nc::presentation(timed_view,480);CHECK(withdrawn&&withdrawn->rows.empty()&&nc::timed_deaths(withdrawn)); // no stale legacy replay on an empty exact timed view
    CHECK(!nc::timed_deaths(std::make_shared<const nc::Frame>(frame))&&!nc::presentation(std::make_shared<const nc::Frame>(frame),500));
    // Explicit phase upgrade preserves existing timed bytes, receipt age,
    // disposable-shot anchoring and empty timed withdrawal.
    auto reload=host;reload.domain=nc::Domain::npc;reload.id=1;reload.stock={vo::Kind::reload,vo::clip_id("norm_torso_1_reload_0",vo::Kind::reload),mesh,1000,false};
    reload.stock.reload_phase=vo::capture_reload_phase(.5f,1.5f,1.f,2);
    CHECK(reload.stock.reload_phase&&nc::valid(reload));
    auto phase_frame=timed;phase_frame.op=nc::Op::reload_phase_snapshot;phase_frame.sequence=4;
    phase_frame.rows[0]=reload;phase_frame.source_age_ms={20,350,399};
    const auto phase_bytes=nc::wire::encode(phase_frame);
    CHECK(phase_bytes.size()==dated.size()+nc::wire::phase_mask_width+nc::wire::phase_width);
    const auto parsed_phase=nc::wire::decode(phase_bytes.data(),phase_bytes.size());
    CHECK(parsed_phase&&parsed_phase->rows==phase_frame.rows&&parsed_phase->source_age_ms==phase_frame.source_age_ms);
    CHECK(!nc::wire::decode(phase_bytes.data(),phase_bytes.size()-1));
    auto malformed=phase_bytes;malformed[dated.size()]=0xff;CHECK(!nc::wire::decode(malformed.data(),malformed.size()));
    auto phase_wrong=phase_frame;phase_wrong.op=nc::Op::timed_snapshot;CHECK(!nc::valid(phase_wrong)&&nc::wire::encode(phase_wrong).empty());
    phase_wrong=phase_frame;phase_wrong.rows[0].stock.kind=vo::Kind::fire;CHECK(!nc::valid(phase_wrong));
    phase_wrong=phase_frame;phase_wrong.rows[0].stock.reload_phase->part=5;CHECK(!nc::valid(phase_wrong));
    phase_wrong=phase_frame;phase_wrong.rows[0].stock.reload_phase->speed_milli=8001;CHECK(!nc::valid(phase_wrong));
    phase_wrong=phase_frame;phase_wrong.rows[0].stock.clip=0;CHECK(!nc::valid(phase_wrong));
    phase_wrong=phase_frame;phase_wrong.rows[0].domain=nc::Domain::host;phase_wrong.rows[0].id=0;CHECK(!nc::valid(phase_wrong));
    phase_wrong=phase_frame;phase_wrong.rows.back().stock.reload_phase=reload.stock.reload_phase;CHECK(!nc::valid(phase_wrong));
    auto phase_view=std::make_shared<const nc::Frame>(*parsed_phase);
    auto phased_presentation=nc::presentation(phase_view,120);
    const auto* exact_reload=nc::match(phased_presentation,nc::Domain::npc,1,body);
    CHECK(exact_reload&&nc::reload_phase_age(phased_presentation,exact_reload)==140);
    CHECK(!nc::reload_phase_age(phased_presentation,&reload)); // foreign row, even byte equal
    const auto phase_overlay=nc::renderer_overlay(phased_presentation,exact_reload);
    CHECK(phase_overlay&&phase_overlay->reload_phase_age_ms==140&&phase_overlay->reload_phase_sequence==4);
    CHECK(nc::wire::encode(*phased_presentation).empty()&&nc::timed_deaths(phased_presentation));
    const auto& p=*reload.stock.reload_phase;
    CHECK(vo::advance_reload_phase(p,1.46f,0.f,140)&&std::abs(*vo::advance_reload_phase(p,1.46f,0.f,140)-.64f)<.001f);
    CHECK(vo::advance_reload_phase(p,1.46f,.9f,140)==.9f); // no local rewind
    CHECK(!vo::advance_reload_phase(p,1.46f,0.f,500));
    CHECK(!nc::reload_phase_age(nc::presentation(phase_view,480),exact_reload));
    auto phase_anchor=anchor_frame;phase_anchor.op=nc::Op::reload_phase_snapshot;
    CHECK(nc::anchored_shot(std::make_shared<const nc::Frame>(phase_anchor),anchored));
    nc::Mirror phase_mirror;CHECK(phase_mirror.apply(own,timed)&&phase_mirror.apply(own,phase_frame)&&phase_mirror.phased()&&phase_mirror.timed());
    auto old_after_phase=timed;old_after_phase.sequence=5;CHECK(!phase_mirror.apply(own,old_after_phase));
    CHECK(phase_mirror.apply(own,{nc::Op::withdraw,scope,5,{}})&&phase_mirror.view()->op==nc::Op::reload_phase_snapshot&&phase_mirror.view()->rows.empty());
    nc::SubscribeRetry phase_retry;CHECK(phase_retry.due(nc::Op::subscribe_reload_phase,1000));phase_retry.sent(nc::Op::subscribe_reload_phase,1000);
    CHECK(!phase_retry.due(nc::Op::subscribe_reload_phase,1699));phase_retry.observe(nc::Op::reload_phase_snapshot);
    CHECK(!phase_retry.due(nc::Op::subscribe_reload_phase,1700)&&!phase_retry.due(nc::Op::subscribe_timed,1700)&&phase_retry.due(nc::Op::subscribe_shots_latest,1700));
    // Actual mount is an optional same-row native rig/offset fingerprint,
    // not peer-selected transforms. Previous phase bytes remain deployed.
    const vo::WeaponMount mounted{81,92,3,7,true};CHECK(vo::valid(mounted));
    // Actor0 may now carry the actual stock mount in the same typed
    // snapshot; ordinary timed and private companion receipts still refuse.
    auto host_mounted=timed;host_mounted.op=nc::Op::weapon_mount_snapshot;
    host_mounted.rows.front().stock.weapon_mount=vo::WeaponMount{81,92,3,7,false};
    CHECK(nc::valid(host_mounted));const auto host_mount_bytes=nc::wire::encode(host_mounted);
    CHECK(host_mount_bytes.size()==dated.size()+nc::wire::phase_mask_width+nc::wire::mount_mask_width+nc::wire::mount_width);
    const auto host_mount_read=nc::wire::decode(host_mount_bytes.data(),host_mount_bytes.size());
    CHECK(host_mount_read&&host_mount_read->rows==host_mounted.rows);
    auto invalid_host_mount=host_mounted;invalid_host_mount.op=nc::Op::timed_snapshot;CHECK(!nc::valid(invalid_host_mount));
    invalid_host_mount=host_mounted;invalid_host_mount.rows.front().id=1;CHECK(!nc::valid(invalid_host_mount));
    invalid_host_mount=host_mounted;invalid_host_mount.rows.back().stock.weapon_mount=mounted;CHECK(!nc::valid(invalid_host_mount));
    const auto host_mount_view=nc::presentation(std::make_shared<const nc::Frame>(*host_mount_read),120);
    const auto* exact_host_mount=nc::match(host_mount_view,nc::Domain::host,0,host.model);
    CHECK(exact_host_mount&&exact_host_mount->stock.weapon_mount==host_mounted.rows.front().stock.weapon_mount);

    auto mount_frame=phase_frame;mount_frame.op=nc::Op::weapon_mount_snapshot;mount_frame.sequence=6;
    mount_frame.rows[0].stock.weapon_mount=mounted;
    const auto mount_bytes=nc::wire::encode(mount_frame);
    CHECK(mount_bytes.size()==phase_bytes.size()+nc::wire::mount_mask_width+nc::wire::mount_width);
    const auto decoded_mount=nc::wire::decode(mount_bytes.data(),mount_bytes.size());
    CHECK(decoded_mount&&decoded_mount->rows==mount_frame.rows&&decoded_mount->source_age_ms==mount_frame.source_age_ms);
    CHECK(!nc::wire::decode(mount_bytes.data(),mount_bytes.size()-1));
    auto malformed_mount=mount_bytes;malformed_mount.back()=2;CHECK(!nc::wire::decode(malformed_mount.data(),malformed_mount.size()));
    auto mount_wrong=mount_frame;mount_wrong.op=nc::Op::reload_phase_snapshot;CHECK(!nc::valid(mount_wrong)&&nc::wire::encode(mount_wrong).empty());
    mount_wrong=mount_frame;mount_wrong.rows[0].stock.weapon_mount->support=mounted.right;CHECK(!nc::valid(mount_wrong));
    mount_wrong=mount_frame;mount_wrong.rows[0].stock.weapon_mount->rig=0;CHECK(!nc::valid(mount_wrong));
    mount_wrong=mount_frame;mount_wrong.rows[0].stock.weapon_mount->support=64;CHECK(!nc::valid(mount_wrong));
    mount_wrong=mount_frame;mount_wrong.rows.back().stock.weapon_mount=mounted;CHECK(!nc::valid(mount_wrong));
    auto mounted_view=nc::presentation(std::make_shared<const nc::Frame>(*decoded_mount),120);
    const auto* exact_mount=nc::match(mounted_view,nc::Domain::npc,1,body);
    CHECK(exact_mount&&exact_mount->stock.weapon_mount==mounted&&nc::renderer_overlay(mounted_view,exact_mount)->actual->weapon_mount==mounted);
    CHECK(!nc::match(nc::presentation(std::make_shared<const nc::Frame>(*decoded_mount),480),nc::Domain::npc,1,body));
    nc::Mirror mount_mirror;CHECK(mount_mirror.apply(own,phase_frame)&&mount_mirror.apply(own,mount_frame)&&mount_mirror.mounted());
    auto no_mount=phase_frame;no_mount.sequence=7;CHECK(!mount_mirror.apply(own,no_mount)); // no projection downgrade
    auto mount_withdrawn=mount_frame;mount_withdrawn.sequence=7;mount_withdrawn.rows[0].stock.weapon_mount.reset();
    CHECK(mount_mirror.apply(own,mount_withdrawn)&&!nc::match(mount_mirror.view(),nc::Domain::npc,1,body)->stock.weapon_mount);
    CHECK(mount_mirror.apply(own,{nc::Op::withdraw,scope,8,{}})&&mount_mirror.view()->op==nc::Op::weapon_mount_snapshot&&mount_mirror.view()->rows.empty());
    auto mount_anchor=anchor_frame;mount_anchor.op=nc::Op::weapon_mount_snapshot;
    CHECK(nc::anchored_shot(std::make_shared<const nc::Frame>(mount_anchor),anchored));
    nc::SubscribeRetry mount_retry;CHECK(mount_retry.due(nc::Op::subscribe_weapon_mount,1000));mount_retry.sent(nc::Op::subscribe_weapon_mount,1000);
    CHECK(!mount_retry.due(nc::Op::subscribe_weapon_mount,1699));mount_retry.observe(nc::Op::weapon_mount_snapshot);
    CHECK(!mount_retry.due(nc::Op::subscribe_weapon_mount,1700)&&!mount_retry.due(nc::Op::subscribe_reload_phase,1700)&&mount_retry.due(nc::Op::subscribe_shots_latest,1700));
    nc::Rows all_mounts;for(std::uint64_t id=1;id<=nc::max_rows;++id){auto row=reload;row.id=id;row.cm={std::int32_t(id*100),0,0};row.stock.weapon_mount=mounted;all_mounts.push_back(row);}
    nc::Frame crowded_mount{nc::Op::weapon_mount_snapshot,scope,1,all_mounts,std::vector<std::uint16_t>(all_mounts.size(),1)};
    CHECK(!nc::valid(crowded_mount)); // never fragment nor silently omit exact mount
    auto bounded=nc::recipient_rows(all_mounts,{0,0,0},true);
    CHECK(bounded.size()<all_mounts.size()&&bounded.size()>0&&bounded.front().id==1&&bounded.back().id==bounded.size());
    crowded_mount.rows=bounded;crowded_mount.source_age_ms.assign(bounded.size(),1);
    CHECK(nc::valid(crowded_mount)&&nc::wire::encode(crowded_mount).size()<=nc::wire::mount_limit);
    nc::Mirror timed_mirror;CHECK(timed_mirror.apply(own,frame)&&timed_mirror.apply(own,timed)&&timed_mirror.timed());
    auto downgrade=frame;downgrade.sequence=3;CHECK(!timed_mirror.apply(own,downgrade));
    auto renewed=timed;renewed.sequence=3;renewed.source_age_ms={0,0,0};CHECK(timed_mirror.apply(own,renewed)&&nc::presentation(timed_mirror.view(),150)->rows.size()==3);
    const nc::Frame retire{nc::Op::withdraw,scope,4,{}};CHECK(timed_mirror.apply(own,retire)&&timed_mirror.view()->rows.empty()&&nc::timed_deaths(timed_mirror.view()));
    renewed.sequence=5;CHECK(!timed_mirror.apply(own,renewed));
    for(std::size_t n=0;n<bytes.size();++n){CHECK(!nc::wire::decode(bytes.data(),n));}
    auto extra=bytes;extra.push_back(1);CHECK(!nc::wire::decode(extra.data(),extra.size()));
    auto bad=frame;bad.rows.back().id=scope.grant;CHECK(!nc::valid(bad));bad=frame;bad.rows.back().stock.kind=vo::Kind::death;bad.rows.back().stock.health=0;bad.rows.back().held=0;bad.rows.back().stock.held_model=0;CHECK(!nc::valid(bad));
    auto anim=nc::overlay(player);CHECK(anim&&anim->kind==vo::Kind::idle&&!anim->clip&&anim->actual->held_model==mesh);
    player.stock.clip=fire;anim=nc::overlay(player);CHECK(anim&&anim->kind==vo::Kind::fire&&anim->clip==fire);
    anim=nc::overlay(host);CHECK(anim&&anim->kind==vo::Kind::aim&&anim->clip==aim);
    CHECK(!vo::wire::encode({token,16,1,{*anim}}).size()); // NPSA/v2 cannot accidentally encode aim
    // Separate identity domains: NPC id 22 is not companion visual grant 22.
    nc::Mirror mirror;CHECK(mirror.apply(own,frame));CHECK(!mirror.apply(own,frame));
    CHECK(nc::match(mirror.view(),nc::Domain::companion,22,body)->birth==44);
    CHECK(nc::match(mirror.view(),nc::Domain::npc,22,body)->stock.kind==vo::Kind::death);
    CHECK(!nc::match(mirror.view(),nc::Domain::companion,22,body+1));
    auto gone=frame;gone.sequence=2;gone.rows.pop_back();CHECK(mirror.apply(own,gone)&&!nc::match(mirror.view(),nc::Domain::companion,22,body));
    auto stale=frame;stale.sequence=3;stale.rows.back().step=99;CHECK(!mirror.apply(own,stale));
    stale.rows.back().step=101;stale.rows.back().birth++;CHECK(!mirror.apply(own,stale));
    stale.rows.back().birth--;CHECK(mirror.apply(own,stale));
    // Real known-empty managed hand clears old prop, not an equip command.
    auto empty=player;empty.held=0;empty.stock={vo::Kind::idle,0,0,900,false};empty.addons=0;CHECK(nc::valid(empty));auto prop=nc::overlay(empty);CHECK(prop&&!prop->held);
    const auto old=vo::Row{0,body,gun,0,{10,20,30},0,vo::Kind::idle,true,5};const vo::Frame legacy{token,16,1,{old}};
    auto v3=vo::wire::encode_extended(legacy);auto legacy_with_actual=legacy;legacy_with_actual.rows[0].actual=host.stock;CHECK(v3==vo::wire::encode_extended(legacy_with_actual));
    CHECK(!nc::from_world(old));CHECK(nc::from_world(legacy_with_actual.rows[0]));
    // Host uses the existing exact private model, not another native actor or
    // renderer instance. Supplemental local visual update cannot resurrect it.
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"combat-local"),wire_version};
    const auto level=campaign_level_id(profile.adapter);int server,scene,story;const observer_control::Scope source_scope{&server,&scene,&story,71,5,level};
    lifetime::Owner socket;const bootstrap::Offer offer{token,profile,{71,level,821,45000,1},0,0,123,{700,414},bootstrap::Basis::live_after_save};
    observer_control::Links links{};links.world=5;links.size=1;links.members[0]={offer,socket.mark(),5};
    struct Body{};observer_control::Book<Body> book;CHECK(book.sync(source_scope,links,[](const auto&){return std::make_unique<Body>();})==1);
    const auto lease=book.lease(offer.token);CHECK(lease);
    struct Mesh{int updates{};};observer_control::DisplayBook<Mesh> display;unsigned made=0,visited=0;
    CHECK(display.sync({{*lease,own.body,false,Direction::forward}},"actors\\hero_starter",[&](const auto&){++made;return std::make_unique<Mesh>();},[](auto&,const auto&){return true;})==1);
    // A real camera/display slot can survive transient local model lookup
    // failure. It must not stay permanently invisible or spin allocations.
    observer_control::DisplayBook<Mesh> retry_display;unsigned attempts=0;
    const auto now=std::chrono::steady_clock::time_point{}+std::chrono::seconds(10);
    const std::vector<observer_control::Presentation> retry_rows{{*lease,own.body,false,Direction::forward}};
    auto retry_factory=[&](const std::string&){++attempts;return attempts==1?std::unique_ptr<Mesh>{}:std::make_unique<Mesh>();};
    const auto retry_place=[](Mesh&,const auto&){return true;};
    CHECK(retry_display.sync(retry_rows,"actors\\hero_starter",retry_factory,retry_place,now)==0&&attempts==1);
    CHECK(retry_display.sync(retry_rows,"actors\\hero_starter",retry_factory,retry_place,now+std::chrono::milliseconds(1999))==0&&attempts==1);
    CHECK(retry_display.sync(retry_rows,"actors\\hero_starter",retry_factory,retry_place,now+std::chrono::seconds(2))==1&&attempts==2);
    CHECK(retry_display.sync(retry_rows,"actors\\hero_starter",retry_factory,retry_place,now+std::chrono::seconds(3))==1&&attempts==2);
    CHECK(retry_display.sync({},"actors\\hero_starter",retry_factory,retry_place,now+std::chrono::seconds(4))==0);
    auto apply=[&](Mesh& mesh,const observer_control::Lease& exact,const std::string& model){CHECK(exact.same_lifetime(*lease)&&model_id(model)==body);++mesh.updates;++visited;};
    display.visit_live(apply);display.visit_live(apply);CHECK(visited==2&&made==1);
    // A verified actual native rig chooses its own installed model, not the
    // story actor's subsequently changed outfit. The separate role mark
    // invalidates this exact renderer slot even while the old lease is alive.
    lifetime::Owner role;
    managed_avatar::Frame exact{19,"actors\\managed",{}};
    exact.bones.id=17;exact.bones.model=model_id(exact.model);exact.bones.rig=91;exact.bones.visible=1;
    exact.bones.root_cm=own.body.position;exact.bones.root_rotation={0,-23170,0,23170};
    exact.bones.bones=1;exact.bones.root=0;exact.bones.pose.push_back({{0,0,0},{0,0,0,32767}});
    CHECK(managed_avatar::valid(exact,own.body)&&managed_avatar::matches_held(exact,0,0,0,0));
    CHECK(!managed_avatar::matches_held(exact,73,gun,mesh,0));
    exact.held=managed_avatar::Held{73,gun,mesh,0};
    CHECK(managed_avatar::valid(exact,own.body)&&managed_avatar::matches_held(exact,73,gun,mesh,0));
    CHECK(!managed_avatar::matches_held(exact,74,gun,mesh,0)&&!managed_avatar::matches_held(exact,73,gun,mesh,1)&&
          !managed_avatar::matches_held(exact,73,gun,mesh+1,0)&&!managed_avatar::matches_held(exact,0,0,0,0));
    auto own_item=exact;own_item.held->native_item=17;CHECK(!managed_avatar::valid(own_item,own.body));
    const observer_control::Presentation actual{*lease,own.body,true,Direction::forward,exact,role.mark()};
    // The authenticated host render lane never accepts a guessed body or
    // detector alongside an occupied native held item. A retired role
    // cannot remain visible even if its ordinary offer lease still exists.
    auto remote=actual;remote.frame_local=true;remote.nickname="Actual Guest";
    CHECK(observer_control::valid_presentation(remote));
    remote.detector={section_id("detector_simple"),901,91,902,1};
    CHECK(!observer_control::valid_presentation(remote));
    remote.actual->held.reset();CHECK(observer_control::valid_presentation(remote));
    auto invalid_remote=remote;invalid_remote.actual.reset();CHECK(!observer_control::valid_presentation(invalid_remote));
    invalid_remote=remote;invalid_remote.frame_local=false;CHECK(!observer_control::valid_presentation(invalid_remote));
    invalid_remote=remote;invalid_remote.detector.section=section_id("device_torch");CHECK(!observer_control::valid_presentation(invalid_remote));
    observer_control::DisplayBook<Mesh> authenticated_display;unsigned authenticated_made=0;
    CHECK(authenticated_display.sync({remote},"actors\\different",[&](const std::string& model){CHECK(model==exact.model);++authenticated_made;return std::make_unique<Mesh>();},
        [](auto&,const auto& row){return row.frame_local&&row.actual&&row.detector.present();})==1&&authenticated_made==1);

    CHECK(display.sync({actual},"actors\\different",[&](const std::string& model){CHECK(model==exact.model);++made;return std::make_unique<Mesh>();},
        [](auto&,const auto&){return true;})==1&&made==2);
    display.visit_live([&](Mesh&,const auto&,const std::string& model){CHECK(model==exact.model);++visited;});CHECK(visited==3);
    role.retire();display.visit_live([&](auto&,const auto&,const auto&){++visited;});CHECK(visited==3&&lease->alive());
    unsigned authenticated_visits=0;authenticated_display.visit_live([&](auto&,const auto&,const auto&){++authenticated_visits;});
    CHECK(!authenticated_visits&&!observer_control::valid_presentation(remote));
    CHECK(display.sync({actual},"actors\\different",[&](const auto&){++made;return std::make_unique<Mesh>();},[](auto&,const auto&){return true;})==0&&made==2);
    socket.retire();display.visit_live(apply);CHECK(visited==3&&made==2);
    std::cout<<"OV9 actual render state, no fake clip/self or legacy mode crossover, exact companion role identity OK\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
