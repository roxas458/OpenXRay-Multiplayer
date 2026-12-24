#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;using namespace std::chrono;
#define CHECK(x) do{if(!(x)){std::cerr<<"npc scene: "<<__LINE__<<" " #x "\n";return 1;}}while(false)
int main(){
    const party_profile::World world{{5,6},{7,8}};const party_profile::Guid campaign{1,2};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"fixture"),wire_version};
    const auto level=campaign_level_id(profile.adapter);Endpoint host,guest,old;
    std::uint16_t port=42780;while(port<42870&&!host.listen_dropin(port,profile,825))++port;
    CHECK(port<42870&&host.ready()&&guest.connect_dropin(port,profile,"127.0.0.1",true)&&old.connect_dropin(port,profile));
    CHECK(!guest.capture_npc_models()&&!host.capture_npc_models());
    auto wait=[&](auto fn,unsigned timeout=4200){const auto end=steady_clock::now()+milliseconds(timeout);
        do{host.poll();guest.poll();old.poll();if(fn())return true;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<end);return false;};
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};CHECK(host.observe_environment(sky));
    agent_roster::List members;std::map<std::uint64_t,std::uint64_t> meshes;
    for(unsigned i=1;i<=53;++i){AgentState a;a.id=i;a.section=20;a.level=level;a.health=1000;a.yaw=-12000;a.position={-34,500,static_cast<int>(i)};CHECK(host.observe_agent(a));members.emplace_back(i,AgentLife::alive);meshes.emplace(i,model_id("actors/fixture_npc"));}
    CHECK(host.publish_agent_scan(true,members)&&host.observe_journal({}));
    bootstrap::BaselineId base{71,level,678,1024,1};CHECK(host.publish_dropin(profile,campaign,base));
    CHECK(wait([&]{return guest.dropin_snapshot_complete()&&old.dropin_snapshot_complete();}));
    const auto verified=*guest.dropin_offer(),legacy=*old.dropin_offer();auto wrong=verified;++wrong.token.serial;
    CHECK(host.capture_npc_models());
    bool partial=false;CHECK(wait([&]{
        if(!host.observe_npc_models(meshes))return false;
        auto x=guest.npc_scene_view(verified);partial|=x&&x->rows.size()!=53;
        return x&&x->rows.size()==53;}));
    const auto row=guest.npc_scene_view(verified)->rows.back();CHECK(!partial&&row.id==53&&row.model==model_id("actors/fixture_npc")&&row.cm[0]==-34&&row.yaw==-12000);
    CHECK(!guest.npc_scene_view(wrong)&&!old.npc_scene_view(legacy)&&!host.npc_scene_view(verified)&&!guest.is_ready()&&!guest.id());
    CHECK(!guest.observe_npc_models(meshes)&&host.sync_members().empty());
    // Death, disappearance/asset change and new transform in one atomic image.
    AgentState dead;dead.id=2;dead.level=level;dead.section=20;dead.life=AgentLife::dead;CHECK(host.observe_agent(dead));members[1].second=AgentLife::dead;
    AgentState moved;moved.id=1;moved.level=level;moved.section=20;moved.health=900;moved.position={500,10,-10};moved.yaw=700;CHECK(host.observe_agent(moved));
    meshes.erase(2);meshes[1]=model_id("actors/different");CHECK(host.publish_agent_scan(true,members));
    CHECK(wait([&]{host.observe_npc_models(meshes);auto x=guest.npc_scene_view(verified);return x&&x->rows.size()==52&&x->rows[0].model==meshes[1]&&x->rows[0].cm==moved.position&&x->rows[1].id==3;}));
    // Max-density native scan on a 10 FPS host: all pages must arrive together,
    // instead of the previous six-page-prefix expiry restarting forever.
    for(unsigned i=54;i<=max_campaign_agents;++i){AgentState a;a.id=i;a.section=20;a.level=level;a.health=1000;
        CHECK(host.observe_agent(a));members.emplace_back(i,AgentLife::alive);meshes.emplace(i,model_id("actors/test_dense"));}
    CHECK(host.publish_agent_scan(true,members));
    bool complete=false;
    for(unsigned frame=0;frame<29&&!complete;++frame){
        CHECK(host.observe_npc_models(meshes));host.poll();guest.poll();old.poll();
        auto v=guest.npc_scene_view(verified);
        complete=v&&v->rows.size()==max_campaign_agents-1&&v->rows.back().id==max_campaign_agents;
        if(!complete)std::this_thread::sleep_for(milliseconds(100));
    }
    CHECK(complete);
    // Without a current complete native scan, do not animate a stale scene indefinitely.
    CHECK(host.publish_agent_scan(false,{}));CHECK(!host.observe_npc_models(meshes));
    CHECK(wait([&]{return !guest.npc_scene_view(verified);},2000));
    CHECK(guest.dropin_snapshot_complete()&&!old.npc_scene_view(legacy));host.fence_dropin();
    CHECK(wait([&]{return !guest.dropin_offer()&&!old.dropin_offer();}));CHECK(!guest.npc_scene_view(verified)&&host.sync_members().empty());
    CHECK(npc_scene::model("Actors/Fred.ogf")=="actors\\fred"&&npc_scene::model("ui/Fred.ogf").empty()&&npc_scene::model("actors/../wrong").empty());
    // Fragment validation and no mutation of the committed generation while staging.
    npc_scene::Mirror m;const auto t=verified.token;
    npc_scene::Page page{t,1,1,0,{{1,2,{3,-4,5},-400}}};auto valid=npc_scene::wire::encode(page);
    CHECK(!valid.empty()&&npc_scene::wire::decode(valid.data(),valid.size())&&m.apply(t,page));
    auto first=page;first.sequence=2;first.size=21;first.rows.clear();for(unsigned i=0;i<20;++i)first.rows.push_back({i+1,2,{0,0,0},0});
    CHECK(m.apply(t,first)&&m.view()->sequence==1);auto last=first;last.offset=20;last.rows={{21,2,{0,0,0},0}};
    last.token.serial++;CHECK(!m.apply(t,last));last.token=t;CHECK(m.apply(t,last)&&m.view()->sequence==2&&m.view()->rows.size()==21);
    auto alias=first;alias.sequence=3;CHECK(m.apply(t,alias));alias.offset=20;
    alias.rows={{1+max_campaign_agents,2,{0,0,0},0}};
    CHECK(!m.apply(t,alias)&&m.view()->sequence==2);
    CHECK(!m.apply(t,page)&&!npc_scene::wire::decode(valid.data(),valid.size()-1));
    std::cout<<"Verified guest/legacy observer: 53 live NPC model/poses atomically, 255 living NPCs on a 10 FPS host, change, removal, stale expiry, revoke, no gameplay members\n";
}
