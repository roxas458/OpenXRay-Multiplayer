#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;using namespace std::chrono;
#define CHECK(b) do{if(!(b)){std::cerr<<"visual overlay "<<__LINE__<<": " #b "\n";return 1;}}while(false)
struct Body{};
int main(){
    namespace vo=visual_overlay;using vo::clip_id;using vo::Playback;using vo::Row;using VKind=vo::Kind;
    CHECK(clip_id("norm_torso_1_attack_1",VKind::fire)&&clip_id("norm_torso_2_reload_0",VKind::reload)&&clip_id("norm_death_0",VKind::death));
    CHECK(!clip_id("actors/test_attack_0",VKind::fire)&&!clip_id("norm_torso_attack_reload_0",VKind::reload)&&!clip_id("norm_idle_0",VKind::fire));
    CHECK(clip_id("NORM_TORSO_1_ATTACK_1",VKind::fire)==clip_id("norm_torso_1_attack_1",VKind::fire));
    Playback playback;const auto shot=clip_id("norm_torso_1_attack_1",VKind::fire);
    CHECK(playback.accept(VKind::fire,shot)&&!playback.accept(VKind::fire,shot)&&playback.clear()&&!playback.clear());
    // Actual same-slot equipment handover and stock motion partition masks.
    // A full-body fallback walking cycle would otherwise fade out an exact
    // accepted torso fire/reload clip despite an unchanged visual heartbeat.
    constexpr vo::PartMask torso=2,legs=4,head=8,authored=torso|legs|head;
    CHECK(vo::authored_parts(UINT16_MAX,authored)==authored&&vo::authored_parts(1,authored)==torso&&vo::authored_parts(0,authored)==0);
    CHECK(vo::authored_parts(9,authored)==0);
    const auto held_pm=section_id("wpn_pm"),held_alt=section_id("wpn_hpsa"),body=model_id("actors/fixture"),weapon=model_id("weapons/pm/model");
    Row current{2,body,held_pm,shot,{1,2,3},0,VKind::fire,true,0,vo::StockState{VKind::fire,shot,weapon,1000,false}};
    vo::RenderHandover handover;
    const auto first=vo::presentation_key(&current,1);CHECK(handover.changed(first));
    CHECK(handover.replace(first,torso)==0&&handover.active_parts()==torso);
    CHECK(!handover.changed(first)&&handover.replace(first,torso)==0&&handover.active_parts()==torso); // no replay on another heartbeat
    CHECK(handover.gait_parts(authored)==(legs|head)&&handover.gait_parts(torso)==0&&handover.gait_parts(legs)==legs);
    auto different=current;different.held=held_alt;different.actual->held_model=model_id("weapons/alt/model");
    const auto changed_same_slot=vo::presentation_key(&different,1);
    CHECK(first.gear.slot==changed_same_slot.gear.slot&&handover.changed(changed_same_slot));
    CHECK(handover.replace(changed_same_slot,torso)==torso&&handover.active_parts()==torso);
    different.addons=2;const auto changed_addons=vo::presentation_key(&different,1);
    CHECK(handover.changed(changed_addons)&&handover.replace(changed_addons,torso)==torso);
    const auto missing=vo::presentation_key(&different,0);
    CHECK(missing.kind==VKind::idle&&!missing.clip&&!missing.gear.section&&handover.replace(missing,torso)==torso&&handover.active_parts()==0);
    CHECK(handover.gait_parts(authored)==authored);
    // Settled corpse/death full-body action never competes with locomotion.
    const Row death{2,body,0,clip_id("norm_death_0",VKind::death),{1,2,3},0,VKind::death};
    const auto exact_death=vo::presentation_key(&death,0);
    CHECK(handover.replace(exact_death,authored)==0&&handover.gait_parts(authored)==0);
    CHECK(handover.replace(exact_death,authored)==0&&handover.replace(vo::presentation_key(nullptr,0),0)==authored);
    vo::LocalClipMatch exact;exact.offer(shot,VKind::fire,"norm_torso_1_attack_1",123,123);CHECK(exact.value()==123);
    exact.offer(shot,VKind::fire,"norm_torso_1_reload_0",7,7);CHECK(exact.value()==123);
    exact.offer(shot,VKind::fire,"norm_torso_1_attack_1",524,524);CHECK(!exact.value());
    vo::LocalClipMatch wrong_slot;wrong_slot.offer(shot,VKind::fire,"norm_torso_1_attack_1",123,234);CHECK(!wrong_slot.value());

    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"visual-overlay"),wire_version};
    constexpr std::uint64_t epoch=UINT64_C(0x100000001);const auto level=campaign_level_id(profile.adapter);
    Endpoint host,modern,old;std::uint16_t port=42790;while(port<42870&&!host.listen_dropin(port,profile,825))++port;
    CHECK(port<42870&&host.ready()&&host.enable_observer_control_host());
    CHECK(!modern.connect_dropin(port,profile,"127.0.0.1",true,true,true,true));
    CHECK(modern.connect_dropin(port,profile,"127.0.0.1",true,true,false,true)&&old.connect_dropin(port,profile,"127.0.0.1",true,true));
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};CHECK(host.observe_environment(sky));
    AgentState npc;npc.id=2;npc.section=21;npc.level=level;npc.health=1000;npc.position={100,200,300};npc.yaw=400;
    CHECK(host.observe_agent(npc)&&host.publish_agent_scan(true,{{2,AgentLife::alive}})&&host.observe_journal({}));
    CHECK(host.publish_dropin(profile,{41,42},{epoch,level,821,45000,1}));
    const auto host_model=model_id("actors/hero"),npc_model=model_id("actors/stalker");
    const auto hero=npc_scene::capture_host("actors/hero",{1.f,0.f,4.f},{1.f,0.f,0.f});CHECK(hero);
    auto wait=[&](auto f,unsigned ms=4000){const auto end=steady_clock::now()+milliseconds(ms);
        do{host.poll();modern.poll();old.poll();if(f())return true;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<end);
        return false;
    };
    CHECK(wait([&]{return modern.dropin_snapshot_complete()&&old.dropin_snapshot_complete();}));
    const auto v=*modern.dropin_offer(),o=*old.dropin_offer();auto wrong=v;++wrong.token.serial;
    CHECK(modern.request_observer_control(v)&&old.request_observer_control(o));
    CHECK(wait([&]{return host.observer_control_links().size==2;}));
    observer_control::Book<Body> book;int server,scene,story;const auto links=host.observer_control_links();
    const observer_control::Scope scope{&server,&scene,&story,epoch,links.world,level};
    CHECK(book.sync(scope,links,[](const auto&){return std::make_unique<Body>();})==2);
    auto va=book.lease(v.token),vb=book.lease(o.token);CHECK(va&&vb&&host.arm_observer_control(*va)&&host.arm_observer_control(*vb));
    const auto item=section_id("fixture_item");
    Row hero_fire{0,host_model,item,shot,hero->cm,hero->yaw,VKind::fire};
    Row npc_reload{2,npc_model,item,clip_id("norm_torso_2_reload_0",VKind::reload),npc.position,npc.yaw,VKind::reload};
    Row npc_dead{2,npc_model,0,clip_id("norm_death_0",VKind::death),npc.position,npc.yaw,VKind::death};
    auto publish_feedback=[&]{
        (void)host.publish_observer_feedback(*va,{{0,0,80},0,1000},0);
        (void)host.publish_observer_feedback(*vb,{{100,0,80},0,1000},0);
        (void)host.observe_npc_host(hero);(void)host.observe_npc_models({{2,npc_model}});
    };
    CHECK(wait([&]{publish_feedback();return modern.observer_control_view(v)&&old.observer_control_view(o)&&modern.npc_host_view(v);}));
    CHECK(host.capture_visual_overlay()&&!modern.capture_visual_overlay()&&!modern.visual_overlay_view(wrong)&&!old.visual_overlay_view(o));
    // No false death/guest publication: the host's exact current campaign row
    // must really be marked dead before a visual-only death cycle can leave.
    CHECK(!host.publish_visual_overlay({npc_dead})&&!modern.publish_visual_overlay({hero_fire}));
    CHECK(host.publish_visual_overlay({hero_fire,npc_reload}));
    CHECK(wait([&]{publish_feedback();const auto f=modern.visual_overlay_view(v);return f&&f->rows.size()==2;}));
    const auto image=modern.visual_overlay_view(v);
    CHECK(image->rows[0].kind==VKind::fire&&image->rows[0].clip==shot&&image->rows[1].kind==VKind::reload&&image->rows[1].held==item);
    const auto bytes=visual_overlay::wire::encode(*image);CHECK(!bytes.empty()&&visual_overlay::wire::decode(bytes.data(),bytes.size())&&!visual_overlay::wire::decode(bytes.data(),bytes.size()-1));
    auto prior_wire=bytes;prior_wire[2]=1;CHECK(!visual_overlay::wire::decode(prior_wire.data(),prior_wire.size()));
    auto missing_grant=*image;missing_grant.grant=0;CHECK(visual_overlay::wire::encode(missing_grant).empty());
    auto forged=*image;forged.rows.push_back(forged.rows.back());CHECK(visual_overlay::wire::encode(forged).empty());
    visual_overlay::Mirror mirror;
    CHECK(image->grant==modern.observer_control_view(v)->grant_serial&&
        mirror.apply(v.token,image->grant,*image)&&!mirror.apply(v.token,image->grant,*image)&&
        !mirror.apply(wrong.token,image->grant,*image)&&!mirror.apply(v.token,image->grant+1,*image));
    CHECK(old.active()&&old.has_observer_control(o)&&!old.visual_overlay_view(o)&&!modern.observer_pairing_ready(v)&&!modern.is_ready()&&!modern.id()&&host.sync_members().empty());
    // Same exact offer, but its private body is stopped and replaced. A
    // previously observed animation must NOT become visible again just
    // because a successor body receives a new lease within the 500ms TTL.
    const auto old_grant=modern.observer_control_view(v)->grant_serial;
    const auto stopped_at=steady_clock::now();
    CHECK(host.retire_observer_control(*va)&&wait([&]{return !modern.has_observer_control(v);}));
    CHECK(!modern.visual_overlay_view(v));
    observer_control::Links surviving{};surviving.world=links.world;
    for(std::size_t i=0;i<links.size;++i)if(!(links.members[i].offer.token==v.token))
        surviving.members[surviving.size++]=links.members[i];
    const auto make=[](const auto&){return std::make_unique<Body>();};
    CHECK(book.sync(scope,surviving,make)==1&&!va->alive());
    CHECK(book.sync(scope,host.observer_control_links(),make)==2);
    va=book.lease(v.token);CHECK(va&&host.arm_observer_control(*va));
    CHECK(wait([&]{publish_feedback();const auto next=modern.observer_control_view(v);return next&&next->grant_serial!=old_grant;}));
    CHECK(steady_clock::now()-stopped_at<milliseconds(450)); // exercise the prior image while still fresh
    CHECK(modern.dropin_offer()&&bootstrap::same(*modern.dropin_offer(),v)&&!modern.visual_overlay_view(v));
    CHECK(host.publish_visual_overlay({hero_fire,npc_reload}));
    CHECK(wait([&]{publish_feedback();const auto f=modern.visual_overlay_view(v);const auto own=modern.observer_control_view(v);
        return f&&own&&f->sequence>image->sequence&&f->grant!=old_grant&&f->grant==own->grant_serial&&f->rows.size()==2;}));
    CHECK(!mirror.apply(v.token,modern.observer_control_view(v)->grant_serial,*image));
    npc.life=AgentLife::dead;npc.health=0;CHECK(host.observe_agent(npc)&&host.publish_agent_scan(true,{{2,AgentLife::dead}}));
    CHECK(host.publish_visual_overlay({npc_dead}));(void)host.observe_npc_models({});
    CHECK(wait([&]{const auto f=modern.visual_overlay_view(v);return f&&f->rows.size()==1&&f->rows[0].kind==VKind::death;}));
    CHECK(host.publish_visual_overlay({}));
    CHECK(wait([&]{const auto f=modern.visual_overlay_view(v);return f&&f->rows.empty();}));
    CHECK(wait([&]{return !modern.visual_overlay_view(v);},1200));
    host.fence_dropin();CHECK(wait([&]{return !modern.dropin_offer()&&!old.dropin_offer();}));
    CHECK(!modern.visual_overlay_view(v)&&host.sync_members().empty());
    std::cout<<"Explicit NPSA actual observation fixture: fire/reload/exact dead state/withdrawal, NPS8 unchanged, no gameplay members\n";
}
