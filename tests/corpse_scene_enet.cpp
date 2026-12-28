#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;using namespace std::chrono;
#define CHECK(b) do{if(!(b)){std::cerr<<"corpse scene "<<__LINE__<<": " #b "\n";return 1;}}while(false)
namespace cp=corpse_pose;
struct Body{};
cp::Snapshot sample(std::uint64_t id,std::array<std::int32_t,3> cm){
    const cp::Q q{0,0,0,32767};
    return {id,model_id("actors/fixture_stalker"),UINT64_C(0x12344321),3,cm,q,2,0,{{{-200,10,20},q},{{400,100,200},q}}};
}
int main(){
    const auto now=cp::Clock::now();
    const auto a=sample(2,{100,200,300}),b=sample(3,{-200,400,0});
    auto q=cp::quantize({0.f,.7071068f,0.f,.7071068f}),opposite=cp::quantize({0.f,-.7071068f,0.f,-.7071068f});
    CHECK(q&&q==opposite&&cp::rotation(*q)&&!cp::quantize({0.f,.2f,0.f,0.f})&&!cp::valid(cp::Q{0,0,0,-32767}));
    CHECK(cp::valid(a)&&cp::valid(b));
    auto invalid=a;invalid.pose[1].mm[2]=8193;CHECK(!cp::valid(invalid));
    invalid=a;invalid.bones=65;CHECK(!cp::valid(invalid));
    invalid=a;invalid.root=2;CHECK(!cp::valid(invalid));
    invalid=a;invalid.visible=4;CHECK(!cp::valid(invalid));
    invalid=a;invalid.pose[1].q={0,0,0,0};CHECK(!cp::valid(invalid));
    invalid=a;invalid.bones=64;invalid.visible=UINT64_MAX;invalid.pose.resize(64,a.pose.front());CHECK(cp::valid(invalid));
    cp::Settled settled;
    CHECK(settled.observe({b,a},now).empty()&&settled.observe({a,b},now+milliseconds(99)).empty());
    CHECK(settled.observe({a,b},now+milliseconds(100))==cp::Rows({a,b}));
    auto moved=a;moved.pose.front().mm[0]++;
    CHECK(cp::same_rig_layout(a,moved)&&!(a==moved)&&!cp::same_rig_layout(a,b));
    auto root_moved=a;root_moved.root_cm[0]++;CHECK(cp::same_rig_layout(a,root_moved));
    auto changed_rig=a;++changed_rig.rig;CHECK(!cp::same_rig_layout(a,changed_rig));
    auto changed_mask=a;changed_mask.visible=1;changed_mask.pose.resize(1);CHECK(cp::valid(changed_mask)&&!cp::same_rig_layout(a,changed_mask));
    auto invalid_layout=a;invalid_layout.pose.front().q={0,0,0,0};CHECK(!cp::same_rig_layout(a,invalid_layout));
    CHECK(settled.observe({moved,b},now+milliseconds(150))==cp::Rows({b}));
    CHECK(settled.observe({moved,b},now+milliseconds(250))==cp::Rows({moved,b}));
    CHECK(settled.observe({moved},now+milliseconds(500))==cp::Rows({moved}));
    CHECK(settled.observe({moved,b},now+milliseconds(550))==cp::Rows({moved}));
    CHECK(settled.observe({moved,b},now+milliseconds(901)).empty());
    CHECK(settled.observe({moved,b},now+milliseconds(1010))==cp::Rows({moved,b}));
    CHECK(settled.observe({moved,moved},now+milliseconds(1020)).empty()&&settled.observe({moved},now+milliseconds(1120)).empty());

    // Per-recipient source union is independent of native census order.
    // Four low-ID distant bodies must not exhaust the nearby source budget.
    cp::Rows crowded;
    std::vector<cp::SourceCandidate> candidates;
    for(std::uint64_t id=1;id<=12;++id){
        const auto row=sample(id,{id<=6?20000+std::int32_t(id)*100:std::int32_t(id)*100,0,0});
        crowded.push_back(row);candidates.push_back({id,row.root_cm});
    }
    const auto near_rows=cp::recipient_rows(crowded,{0,0,0});
    const auto far_rows=cp::recipient_rows(crowded,{20000,0,0});
    CHECK(near_rows.size()==cp::max_rows&&near_rows.front().id==7&&near_rows.back().id==10);
    CHECK(far_rows.size()==cp::max_rows&&far_rows.front().id==1&&far_rows.back().id==4);
    CHECK(cp::source_ids(candidates,{{0,0,0},{20000,0,0}}).size()==12);
    // Crossing a relevance boundary while a four-page prefix is queued
    // cannot starve the receiver. Exact old rows remain genuine despite
    // a new rank; only actual changed/removed source pose invalidates it.
    CHECK(near_rows!=far_rows&&cp::contains_exact_source(crowded,near_rows)&&cp::contains_exact_source(crowded,far_rows));
    auto changed_source=crowded;
    changed_source[6].pose.front().mm[0]++;
    CHECK(!cp::contains_exact_source(changed_source,near_rows)&&cp::contains_exact_source(changed_source,far_rows));
    changed_source=crowded;changed_source.erase(changed_source.begin()+6);
    CHECK(!cp::contains_exact_source(changed_source,near_rows)&&cp::contains_exact_source(changed_source,far_rows));
    cp::Settled source_settled;
    CHECK(source_settled.observe(crowded,now).empty()&&source_settled.observe(crowded,now+milliseconds(100)).size()==12);

    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"corpse-scene"),wire_version};
    constexpr std::uint64_t epoch=UINT64_C(0x100000001);const auto level=campaign_level_id(profile.adapter);
    Endpoint host,modern,old,distant_peer;std::uint16_t port=42870;while(port<42950&&!host.listen_dropin(port,profile,825))++port;
    CHECK(port<42950&&host.ready()&&host.enable_observer_control_host());
    CHECK(!modern.connect_dropin(port,profile,"127.0.0.1",true,true,false,false,false,true));
    CHECK(!modern.connect_dropin(port,profile,"127.0.0.1",true,true,true,true,false,true));
    CHECK(modern.connect_dropin(port,profile,"127.0.0.1",true,true,false,true,false,true)&&old.connect_dropin(port,profile,"127.0.0.1",true,true,false,true)&&
        distant_peer.connect_dropin(port,profile,"127.0.0.1",true,true,false,true,false,true));
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};CHECK(host.observe_environment(sky));
    AgentState npc;npc.id=2;npc.section=21;npc.level=level;npc.health=1000;npc.position=a.root_cm;
    AgentState corpse=npc;corpse.id=3;corpse.position=b.root_cm;corpse.health=0;corpse.life=AgentLife::dead;
    cp::Rows distant;
    agent_roster::List canonical{{2,AgentLife::alive},{3,AgentLife::dead}};
    CHECK(host.observe_agent(npc)&&host.observe_agent(corpse));
    for(std::uint64_t id=4;id<=7;++id){
        auto row=sample(id,{20000+std::int32_t(id)*100,0,0});auto actual=corpse;
        actual.id=id;actual.position=row.root_cm;
        CHECK(host.observe_agent(actual));canonical.emplace_back(id,AgentLife::dead);distant.push_back(std::move(row));
    }
    CHECK(host.publish_agent_scan(true,canonical)&&host.observe_journal({}));
    CHECK(host.publish_dropin(profile,{41,42},{epoch,level,821,45000,1}));
    auto wait=[&](auto f,unsigned ms=4000){const auto end=steady_clock::now()+milliseconds(ms);
        do{host.poll();modern.poll();old.poll();distant_peer.poll();if(f())return true;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<end);
        return false;
    };
    CHECK(wait([&]{return modern.dropin_snapshot_complete()&&old.dropin_snapshot_complete()&&distant_peer.dropin_snapshot_complete();}));
    const auto v=*modern.dropin_offer(),o=*old.dropin_offer(),f=*distant_peer.dropin_offer();auto wrong=v;++wrong.token.serial;
    cp::Page p{v.token,7,1,2,0,a};auto wire=cp::wire::encode(p);CHECK(!wire.empty());
    auto decoded=cp::wire::decode(wire.data(),wire.size());CHECK(decoded&&decoded->row&&*decoded->row==a);
    CHECK(!cp::wire::decode(wire.data(),wire.size()-1));
    auto full=p;full.row=invalid;wire=cp::wire::encode(full);CHECK(wire.size()==1000&&cp::wire::decode(wire.data(),wire.size()));
    cp::Mirror mirror;CHECK(mirror.apply(v.token,7,p)&&!mirror.view());
    auto second=p;second.index=1;second.row=b;
    CHECK(!mirror.apply(wrong.token,7,second)&&!mirror.apply(v.token,8,second));
    auto duplicate=second;duplicate.row=a;CHECK(!mirror.apply(v.token,7,duplicate));
    CHECK(mirror.apply(v.token,7,second)&&mirror.view()&&mirror.view()->rows==cp::Rows({a,b}));
    CHECK(!mirror.apply(v.token,7,second)&&!mirror.apply(v.token,7,p));
    auto next=p;next.sequence=2;CHECK(mirror.apply(v.token,7,next)&&mirror.view()&&mirror.view()->sequence==1); // atomic image
    auto replacement=p;replacement.grant=8;CHECK(mirror.apply(v.token,8,replacement)&&!mirror.view());
    CHECK(!mirror.apply(v.token,8,second));
    auto withdrawal=replacement;withdrawal.sequence=2;withdrawal.total=0;withdrawal.row.reset();
    CHECK(mirror.apply(v.token,8,withdrawal)&&mirror.view()&&mirror.view()->rows.empty());

    // A public corpse image never regains a full TTL from a late final page,
    // nor may a retired NPC reincarnation reappear on a newer generation.
    cp::Mirror lifetime;auto head_page=p;head_page.row->id+=max_campaign_agents;
    auto last=second;last.row->id+=max_campaign_agents;
    CHECK(lifetime.apply(v.token,7,head_page,now)&&lifetime.apply(v.token,7,last,now+milliseconds(1250)));
    CHECK(!lifetime.fresh(now+milliseconds(1250)));
    auto retry=p;retry.sequence=2;CHECK(!lifetime.apply(v.token,7,retry,now+milliseconds(1260)));
    head_page.sequence=2;last.sequence=2;
    CHECK(lifetime.apply(v.token,7,head_page,now+milliseconds(1260)));
    auto wrong_slot=last;wrong_slot.row->id=head_page.row->id+max_campaign_agents;
    CHECK(!lifetime.apply(v.token,7,wrong_slot,now+milliseconds(1270)));
    CHECK(lifetime.apply(v.token,7,last,now+milliseconds(1280))&&lifetime.fresh(now+milliseconds(1280)));
    CHECK(modern.request_observer_control(v)&&old.request_observer_control(o)&&distant_peer.request_observer_control(f));
    CHECK(wait([&]{return host.observer_control_links().size==3;}));
    observer_control::Book<Body> book;int server,scene,story;const auto links=host.observer_control_links();
    const observer_control::Scope scope{&server,&scene,&story,epoch,links.world,level};
    const auto make=[](const auto&){return std::make_unique<Body>();};
    CHECK(book.sync(scope,links,make)==3);
    auto va=book.lease(v.token),vb=book.lease(o.token),vc=book.lease(f.token);
    CHECK(va&&vb&&vc&&host.arm_observer_control(*va)&&host.arm_observer_control(*vb)&&host.arm_observer_control(*vc));
    auto feedback=[&]{
        (void)host.publish_observer_feedback(*va,{{0,0,80},0,1000},0);
        (void)host.publish_observer_feedback(*vb,{{100,0,80},0,1000},0);
        (void)host.publish_observer_feedback(*vc,{{20000,0,80},0,1000},0);
    };
    CHECK(wait([&]{feedback();return modern.observer_control_view(v)&&old.observer_control_view(o)&&distant_peer.observer_control_view(f);}));
    CHECK(host.capture_corpse_scene()&&!modern.capture_corpse_scene()&&!modern.publish_corpse_scene({b}));
    CHECK(!host.publish_corpse_scene({a})&&!modern.corpse_scene_view(wrong)&&!old.corpse_scene_view(o));
    auto wrong_root=b;++wrong_root.root_cm[0];CHECK(!host.publish_corpse_scene({wrong_root}));
    npc.life=AgentLife::dead;npc.health=0;canonical.front().second=AgentLife::dead;
    CHECK(host.observe_agent(npc)&&host.publish_agent_scan(true,canonical));
    auto actual=distant;actual.push_back(b);actual.push_back(a);
    CHECK(host.publish_corpse_scene(actual)); // source > ordinary four-row wire cap
    CHECK(wait([&]{feedback();const auto close=modern.corpse_scene_view(v),away=distant_peer.corpse_scene_view(f);
        return close&&close->rows==cp::Rows({a,b})&&away&&away->rows==distant;}));
    const auto first=modern.corpse_scene_view(v);CHECK(first&&first->grant==modern.observer_control_view(v)->grant_serial);
    CHECK(old.active()&&old.has_observer_control(o)&&!old.corpse_scene_view(o)&&!modern.observer_pairing_ready(v)&&!modern.is_ready()&&!modern.id()&&host.sync_members().empty());
    // New private body on the same verified offer must not see the old grant's corpse.
    const auto old_grant=first->grant;
    CHECK(host.retire_observer_control(*va)&&wait([&]{return !modern.has_observer_control(v);})&&!modern.corpse_scene_view(v));
    observer_control::Links surviving{};surviving.world=links.world;
    for(std::size_t i=0;i<links.size;++i)if(!(links.members[i].offer.token==v.token))surviving.members[surviving.size++]=links.members[i];
    CHECK(book.sync(scope,surviving,make)==2&&!va->alive());
    CHECK(book.sync(scope,host.observer_control_links(),make)==3);
    va=book.lease(v.token);CHECK(va&&host.arm_observer_control(*va));
    CHECK(wait([&]{feedback();const auto own=modern.observer_control_view(v);return own&&own->grant_serial!=old_grant;}));
    CHECK(!modern.corpse_scene_view(v)&&modern.dropin_offer()&&bootstrap::same(*modern.dropin_offer(),v));
    // Continuous fresh native-equivalent observations retain the complete pose;
    // stale wire receipt only must not prolong it. This covers the 1200ms TTL.
    const auto pulse_start=steady_clock::now();
    CHECK(wait([&]{feedback();if(!host.publish_corpse_scene({a,b}))return false;
        const auto f=modern.corpse_scene_view(v);return f&&f->grant!=old_grant&&f->sequence>first->sequence&&f->rows==cp::Rows({a,b})&&steady_clock::now()-pulse_start>milliseconds(1400);},2600));
    CHECK(host.publish_corpse_scene({}));
    CHECK(wait([&]{feedback();const auto f=modern.corpse_scene_view(v);return f&&f->rows.empty();}));
    CHECK(host.publish_corpse_scene({b}));
    CHECK(wait([&]{feedback();const auto f=modern.corpse_scene_view(v);return f&&f->rows==cp::Rows({b});}));
    CHECK(wait([&]{feedback();return !modern.corpse_scene_view(v);},1800));
    CHECK(!old.corpse_scene_view(o)&&old.active()&&!modern.observer_pairing_ready(v));
    host.fence_dropin();CHECK(wait([&]{return !modern.dropin_offer()&&!old.dropin_offer()&&!distant_peer.dropin_offer();}));
    CHECK(!modern.corpse_scene_view(v)&&!distant_peer.corpse_scene_view(f)&&host.sync_members().empty());
    std::cout<<"NPSD exact rig codec, settled lifetime, bounded atomic pages, grant replacement, pulse expiry, NPSA unaffected\n";
}
