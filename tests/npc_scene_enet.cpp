#include "oxrmp/endpoint.hpp"
#include "oxrmp/scene_motion.hpp"
#include <chrono>
#include <iostream>
#include <thread>
#include <set>
using namespace oxrmp;using namespace std::chrono;
#define CHECK(x) do{if(!(x)){std::cerr<<"npc scene: "<<__LINE__<<" " #x "\n";return 1;}}while(false)
int processes(std::string_view role,std::uint16_t port){
    const party_profile::World world{{5,6},{7,8}};const party_profile::Guid campaign{1,2};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"fixture"),wire_version};
    const auto level=campaign_level_id(profile.adapter);
    Endpoint node;const auto started=steady_clock::now();
    if(role=="host"){
        CHECK(node.listen_dropin(port,profile,825)&&node.ready());
        EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
        CHECK(node.observe_environment(sky));
        AgentState a;a.id=1;a.section=20;a.level=level;a.health=1000;a.yaw=20;a.position={-34,500,700};
        CHECK(node.observe_agent(a)&&node.publish_agent_scan(true,{{1,AgentLife::alive}})&&node.observe_journal({}));
        CHECK(node.publish_dropin(profile,campaign,{71,level,678,1024,1}));
        std::cout<<"HOST_UP"<<std::endl;
        const auto model=model_id("actors/test");
        bool withdrew=false;
        while(steady_clock::now()-started<milliseconds(8100)){
            node.poll();const auto elapsed=steady_clock::now()-started;
            CHECK(node.publish_agent_scan(true,{{1,AgentLife::alive}}));
            if(node.capture_npc_models()){
                if(elapsed<milliseconds(6300)){
                    const bool moved=elapsed>milliseconds(2600);
                    if(moved&&a.position[0]!=666){a.position[0]=666;CHECK(node.observe_agent(a));}
                    CHECK(node.observe_npc_models({{1,model}}));
                    CHECK(node.observe_npc_camera(npc_scene::capture_camera({moved?4.f:-5.f,1.5f,7.f},{0.f,.5f,.8660254f})));
                    if(node.capture_npc_host())CHECK(node.observe_npc_host(npc_scene::capture_host(
                        moved?"actors/hero_suit":"actors/hero_starter",{moved?9.f:-4.f,0.f,7.f},{1.f,0.f,0.f})));
                }else if(!withdrew){
                    CHECK(node.observe_npc_camera(std::nullopt));
                    if(node.capture_npc_host())CHECK(node.observe_npc_host(std::nullopt));
                    withdrew=true;
                }
            }
            CHECK(node.sync_members().empty());std::this_thread::sleep_for(milliseconds(50));
        }
        CHECK(withdrew);std::cout<<"HOST_CLEAN"<<std::endl;return 0;
    }
    const bool scene=role=="scene";
    CHECK(scene||role=="legacy");
    CHECK(node.connect_dropin(port,profile,"127.0.0.1",scene));
    bool joined=false,initial=false,moved=false,expired=false;std::optional<bootstrap::Offer> exact;
    while(steady_clock::now()-started<milliseconds(7400)){
        node.poll();if(node.dropin_snapshot_complete()&&!exact){exact=node.dropin_offer();joined=exact.has_value();}
        if(exact){
            const auto cam=node.npc_camera_view(*exact);const auto rows=node.npc_scene_view(*exact);const auto teammate=node.npc_host_view(*exact);
            if(!scene){CHECK(!cam&&!rows&&!teammate);}
            if(cam&&teammate&&rows&&rows->rows.size()==1){
                const auto x=cam->pose.cm[0];const auto agent=rows->rows.front().cm[0];
                if(x==-500&&agent==-34&&teammate->actor.cm[0]==-400&&teammate->actor.model==model_id("actors/hero_starter"))initial=true;
                if(x==400&&agent==666&&teammate->actor.cm[0]==900&&teammate->actor.model==model_id("actors/hero_suit"))moved=true;
            }
            if(scene&&initial&&moved&&!cam&&!teammate){expired=true;break;}
        }
        CHECK(!node.id()&&!node.is_ready());std::this_thread::sleep_for(milliseconds(10));
    }
    CHECK(joined&&(!scene||(initial&&moved&&expired)));
    std::cout<<(scene?"SCENE_FRAME_AND_WITHDRAWAL":"LEGACY_OBSERVATION_ONLY")<<std::endl;return 0;
}
int main(int argc,char** argv){
    if(argc==3)return processes(argv[1],static_cast<std::uint16_t>(std::stoi(argv[2])));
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
    CHECK(host.capture_npc_models()&&host.capture_npc_host());
    const auto host_visual=npc_scene::capture_host("Actors/Hero.ogf",{0.f,1.f,4.f},{1.f,0.f,0.f});
    CHECK(host_visual&&host_visual->model==model_id("actors/hero")&&host.observe_npc_host(host_visual));
    CHECK(wait([&]{return guest.npc_host_view(verified).has_value();}));
    auto teammate=guest.npc_host_view(verified);CHECK(teammate->actor==*host_visual&&!guest.npc_host_view(wrong)&&!old.npc_host_view(legacy));
    CHECK(!guest.observe_npc_host(host_visual)&&!host.npc_host_view(verified)&&!guest.id());
    CHECK(!npc_scene::capture_host("monsters/boar",{0.f,1.f,4.f},{1.f,0.f,0.f}));
    CHECK(!npc_scene::capture_host("actors/../wrong",{0.f,1.f,4.f},{1.f,0.f,0.f}));
    CHECK(host.observe_npc_host(std::nullopt)&&wait([&]{return !guest.npc_host_view(verified);}));
    CHECK(host.observe_npc_host(host_visual)&&wait([&]{return guest.npc_host_view(verified).has_value();}));
    auto suit=*host_visual;suit.model=model_id("actors/hero_suit");suit.cm[0]=100;
    CHECK(host.observe_npc_host(suit)&&wait([&]{auto v=guest.npc_host_view(verified);return v&&v->actor==suit;}));
    CHECK(wait([&]{return !guest.npc_host_view(verified);},1200));


    // A view anchor comes only from the actual host's optional scene stream.
    const auto camera=npc_scene::capture_camera({-5.0f,20.0f,30.0f},{0.f,.5f,.8660254f});
    CHECK(camera&&host.observe_npc_camera(camera));
    CHECK(wait([&]{return guest.npc_camera_view(verified).has_value();}));
    CHECK(!guest.npc_camera_view(wrong)&&!old.npc_camera_view(legacy)&&!host.npc_camera_view(verified));
    CHECK(guest.npc_camera_view(verified)->pose==*camera);
    CHECK(!guest.observe_npc_camera(camera));
    // A stale or withdrawn host camera must not leave the independent scene view alive forever.
    CHECK(host.observe_npc_camera(std::nullopt));
    CHECK(wait([&]{return !guest.npc_camera_view(verified);},1200));
    CHECK(!npc_scene::capture_camera({0.f,0.f,0.f},{0.f,0.f,0.f}));
    CHECK(!npc_scene::capture_camera({std::numeric_limits<float>::infinity(),0.f,0.f},{1.f,0.f,0.f}));
    CHECK(host.observe_npc_camera(camera)&&wait([&]{return guest.npc_camera_view(verified).has_value();}));
    CHECK(wait([&]{return !guest.npc_camera_view(verified);},1500));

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
    // A stationary 255-body scene does not flood the reliable channel with
    // the same full geometry at movement cadence. Only fresh repeated host
    // observations trigger repairs; the legacy preflight never sees them.
    const auto hold_start=steady_clock::now();
    std::set<std::uint32_t> seen_sequences;
    while(steady_clock::now()-hold_start<milliseconds(1600)){
        CHECK(host.observe_npc_models(meshes));host.poll();guest.poll();old.poll();
        auto v=guest.npc_scene_view(verified);CHECK(v&&v->rows.size()==max_campaign_agents-1);
        CHECK(!old.npc_scene_view(legacy));seen_sequences.insert(v->sequence);
        std::this_thread::sleep_for(milliseconds(10));
    }
    CHECK(seen_sequences.size()>=2&&seen_sequences.size()<=5);
    // Without a current complete native scan, do not animate a stale scene indefinitely.
    CHECK(host.publish_agent_scan(false,{}));CHECK(!host.observe_npc_models(meshes));
    CHECK(wait([&]{auto v=guest.npc_scene_view(verified);return v&&v->rows.empty();},600));
    CHECK(wait([&]{return !guest.npc_scene_view(verified);},2000));
    CHECK(guest.dropin_snapshot_complete()&&!old.npc_scene_view(legacy));
    CHECK(host.observe_npc_camera(camera)&&wait([&]{return guest.npc_camera_view(verified).has_value();}));
    CHECK(host.observe_npc_host(host_visual)&&wait([&]{return guest.npc_host_view(verified).has_value();}));
    host.fence_dropin();
    CHECK(wait([&]{return !guest.dropin_offer()&&!old.dropin_offer();}));CHECK(!guest.npc_scene_view(verified)&&!guest.npc_camera_view(verified)&&!guest.npc_host_view(verified)&&host.sync_members().empty());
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
    npc_scene::CameraFrame cf{t,3,camera};const auto cb=npc_scene::wire::camera_encode(cf);
    CHECK(cb.size()==57&&npc_scene::wire::camera_decode(cb.data(),cb.size()));
    CHECK(!npc_scene::wire::camera_decode(cb.data(),cb.size()-1));
    auto bad_camera=cf;bad_camera.pose->pitch=9000;CHECK(npc_scene::wire::camera_encode(bad_camera).empty());
    auto bad_flag=cb;bad_flag[40]=2;CHECK(!npc_scene::wire::camera_decode(bad_flag.data(),bad_flag.size()));
    npc_scene::CameraMirror cm;CHECK(cm.apply(t,cf)&&cm.view()->pose==*camera);
    CHECK(!cm.apply(t,cf));auto stale=cf;stale.sequence++;stale.token.serial++;CHECK(!cm.apply(t,stale));
    cf.sequence++;cf.pose.reset();CHECK(cm.apply(t,cf)&&!cm.view());
    // Distinct host body wire: no native/canonical actor ID, strict scope, and
    // old NPS1/2/3 are never eligible for an unknown ON/type3.
    CHECK(!npc_scene::host_preview_capable(npc_scene::capability)&&!npc_scene::host_preview_capable(npc_scene::camera_capability)&&
        !npc_scene::host_preview_capable(0x4e505333)&&npc_scene::host_preview_capable(npc_scene::host_capability)&&
        npc_scene::host_preview_capable(npc_scene::controlled_host_capability));
    npc_scene::HostFrame hf{t,1,host_visual};const auto hb=npc_scene::wire::host_encode(hf);
    CHECK(hb.size()==63&&npc_scene::wire::host_decode(hb.data(),hb.size())&&!npc_scene::wire::host_decode(hb.data(),hb.size()-1));
    npc_scene::HostMirror hm;const auto received=std::chrono::steady_clock::time_point{}+std::chrono::seconds(5);
    CHECK(hm.apply(t,hf,received)&&hm.view()->actor==*host_visual&&hm.view()->received==received&&
          hm.view()->nominal==npc_scene::host_preview_period&&!hm.apply(t,hf,received+std::chrono::milliseconds(20)));
    auto foreign=hf;foreign.sequence=2;foreign.token.serial++;CHECK(!hm.apply(t,foreign,received));
    hf.sequence=2;hf.actor.reset();CHECK(hm.apply(t,hf,received+std::chrono::milliseconds(100))&&!hm.view());
    auto foot=npc_scene::pose(*host_visual);
    CHECK(!npc_scene::host_body_visible(foot,{0.f,2.55f,4.f}));
    CHECK(npc_scene::host_body_visible(foot,{1.f,2.55f,4.f}));
    CHECK(!npc_scene::host_body_visible(foot,{200.f,2.55f,4.f}));
    // Deterministic interpolation, shortest turn, settle and teleport.
    npc_scene::Track track;const auto t0=npc_scene::Clock::time_point{}+seconds(1);
    npc_scene::Row r{1,2,{0,0,0},17900};auto pose=npc_scene::pose(r);CHECK(track.accept(1,pose,t0));
    CHECK(!track.moving(t0));r.cm[0]=100;r.yaw=-17900;CHECK(track.accept(2,npc_scene::pose(r),t0+milliseconds(100)));
    auto midpoint=track.sample(t0+milliseconds(150));
    CHECK(std::abs(midpoint.metres[0]-.5f)<.001f&&std::abs(std::abs(midpoint.yaw)-3.14159265f)<.02f&&track.moving(t0+milliseconds(150)));
    CHECK(!track.moving(t0+milliseconds(201))&&!track.accept(1,pose,t0+milliseconds(201)));
    r.cm[0]=10000;CHECK(track.accept(3,npc_scene::pose(r),t0+milliseconds(210)));
    CHECK(track.sample(t0+milliseconds(210)).metres[0]==100.f&&!track.moving(t0+milliseconds(210)));
    std::cout<<"Verified guest/legacy observer: 53 live NPC model/poses atomically, 255 living NPCs on a 10 FPS host, change, removal, stale expiry, revoke, no gameplay members\n";
}
