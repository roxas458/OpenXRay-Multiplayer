// Exercise the exact shipped listener with the original and modern fixed, local-only
// observation capabilities. No stock/foreign network traffic is generated.
#include "oxrmp/endpoint.hpp"
#include "oxrmp/observer_journal.hpp"
#include "pending_resident_book.hpp"
#include <enet/enet.h>
#include <chrono>
#include <iostream>
#include <memory>
#include <thread>
using namespace oxrmp;
using namespace std::chrono;
#define REQUIRE(x) do{if(!(x))throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": " #x);}while(false)
struct Body{};
struct Peer {
    unsigned mode; // fixed local NPS negotiation values, no supplied endpoint
    Profile profile;
    std::unique_ptr<ENetHost,decltype(&enet_host_destroy)> host{nullptr,enet_host_destroy};
    ENetPeer* wire_peer{};
    std::optional<bootstrap::Offer> offer;
    std::optional<bootstrap::Guest> snapshot;
    bool queried=false,requested=false,npcs=false,camera=false,avatar=false,feedback=false,companions=false,claim_sent=false;
    observer_journal::Mirror journal;
    std::uint32_t query=0,move_seq=0;
    steady_clock::time_point queried_at{},move_at{};
    std::optional<companion_input::Permit> permit;
    bool controlled()const{return mode==3||mode==5||mode==7||mode==8||mode==9;}
    bool wants_camera()const{return mode==2||mode==4||mode==6;}
    bool wants_avatar()const{return mode>=4;}
    bool wants_journal()const{return mode>=6;}
    explicit Peer(unsigned m,const Profile& p,std::uint16_t port):mode(m),profile(p){
        REQUIRE(mode>=1&&mode<=9);
        ENetAddress ip{};ip.port=port;REQUIRE(enet_address_set_host_ip(&ip,"127.0.0.1")==0);
        host.reset(enet_host_create(nullptr,1,wire_channels,0,0));REQUIRE(host);
        wire_peer=enet_host_connect(host.get(),&ip,wire_channels,0x4e505330u+mode);REQUIRE(wire_peer);
    }
    void send(const Bytes& d,unsigned channel=0){
        REQUIRE(!d.empty()&&d.size()<=max_offer_packet);
        auto* p=enet_packet_create(d.data(),d.size(),channel?0:ENET_PACKET_FLAG_RELIABLE);REQUIRE(p);
        if(enet_peer_send(wire_peer,static_cast<enet_uint8>(channel),p)!=0){enet_packet_destroy(p);throw std::runtime_error("typed fixture send failed");}
    }
    void pump(){
        ENetEvent ev{};
        while(enet_host_service(host.get(),&ev,0)>0){
            if(ev.type==ENET_EVENT_TYPE_CONNECT){send(bootstrap::wire::request(profile));continue;}
            REQUIRE(ev.type!=ENET_EVENT_TYPE_DISCONNECT);
            if(ev.type!=ENET_EVENT_TYPE_RECEIVE)continue;
            const std::unique_ptr<ENetPacket,decltype(&enet_packet_destroy)> pkt(ev.packet,enet_packet_destroy);
            const auto* d=pkt->data;const auto n=pkt->dataLength;
            if(auto f=bootstrap::wire::unpack(d,n)){
                REQUIRE(ev.channelID==0);
                if(auto o=std::get_if<bootstrap::Offer>(&*f)){
                    REQUIRE(!offer&&o->basis==bootstrap::Basis::live_after_save);offer=*o;
                    snapshot.emplace(o->token.session,o->token.peer);REQUIRE(snapshot->begin(*o,profile));
                }else{auto p=std::get_if<bootstrap::Piece>(&*f);REQUIRE(p&&snapshot&&snapshot->receive(*p));}
            }else if(auto q=bootstrap::wire::queried(d,n,bootstrap::wire::Query::response)){
                REQUIRE(ev.channelID==0&&offer&&q->first==offer->token&&q->second==query);queried=true;
            }else if(npc_scene::wire::camera_header(d,n)){
                auto f=npc_scene::wire::camera_decode(d,n);
                REQUIRE(ev.channelID==0&&wants_camera()&&offer&&f&&f->token==offer->token);camera=camera||bool(f->pose);
            }else if(npc_scene::wire::host_header(d,n)){
                auto f=npc_scene::wire::host_decode(d,n);
                REQUIRE(ev.channelID==0&&wants_avatar()&&offer&&f&&f->token==offer->token);avatar=avatar||bool(f->actor);
            }else if(npc_scene::wire::header(d,n)){
                auto f=npc_scene::wire::decode(d,n);REQUIRE(ev.channelID==0&&offer&&f&&f->token==offer->token);npcs=npcs||!f->rows.empty();
            }else if(observer_journal::wire::prefix(d,n)){
                auto f=observer_journal::wire::decode(d,n);
                REQUIRE(ev.channelID==0&&wants_journal()&&offer&&f&&journal.apply(*offer,*f));
            }else if(observer_scene::wire::prefix(d,n)){
                const auto f=observer_scene::wire::decode(d,n);
                REQUIRE(mode>=8&&ev.channelID==0&&offer&&permit&&f&&f->token==offer->token&&f->grant==permit->key.serial);
                for(const auto& row:f->rows)REQUIRE(row.visual!=f->grant&&row.model==model_id("actors/test"));
                companions=companions||!f->rows.empty();
            }else if(observer_control::wire::prefix(d,n)){
                auto f=observer_control::wire::decode(d,n);REQUIRE(controlled()&&offer&&f&&f->token==offer->token);
                using Op=companion_input::Op;
                if(f->input.op==Op::permit){REQUIRE(ev.channelID==0);permit=f->input.permit;}
                else if(f->input.op==Op::feedback){
                    REQUIRE(ev.channelID==2&&permit&&f->input.permit.key==permit->key);
                    // Each body has a different host-local position/pitch. No
                    // controlling observer ever receives another's feedback.
                    REQUIRE(f->input.body.position[0]==static_cast<int>(mode)*1000&&f->pitch==static_cast<int>(mode)*100);
                    feedback=true;
                }else REQUIRE(false); // no stop/withdrawal until this fixture ends
            }else REQUIRE(false); // no unnegotiated new protocol is delivered
        }
        const auto now=steady_clock::now();
        if(offer&&snapshot&&snapshot->complete()&&(!query||(queried&&now-queried_at>=milliseconds(600)))){
            send(bootstrap::wire::query(bootstrap::wire::Query::challenge,offer->token,++query));queried=false;queried_at=now;
        }
        // Deliberately test the host-side denial for read-only negotiated
        // sockets too. This is a legitimate typed request under the same exact
        // local offer, but capability alone must never turn it into control.
        if(queried&&!requested){send(observer_control::wire::encode({offer->token,{companion_input::Op::hello}}));requested=true;}
        if(permit&&now-move_at>=milliseconds(50)){
            const companion_input::Move m{static_cast<std::int16_t>(mode*10),0,static_cast<std::int16_t>(mode*100),static_cast<std::int16_t>(mode*100)};
            send(observer_control::wire::encode({offer->token,{companion_input::Op::move,*permit,++move_seq,m}}),2);move_at=now;
        }
        // An NPS8 connection cannot become action-capable by a legitimate
        // typed member claim on its own live body grant. The NPS9 control
        // client below proves the separate host-side configuration is live.
        if(mode==8&&feedback&&offer&&permit&&!claim_sent){
            observer_action::Frame claim{offer->token,*permit,observer_action::Op::claim};
            claim.member={901,902};send(observer_action::wire::encode(claim));claim_sent=true;
        }
        enet_host_flush(host.get());
    }
    bool complete()const{return requested&&npcs&&camera==wants_camera()&&avatar==wants_avatar()&&
        bool(journal.view())==wants_journal()&&feedback==controlled();}
};
int main()try{
    REQUIRE(enet_initialize()==0);struct Done{~Done(){enet_deinitialize();}} done;
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"observer-matrix"),wire_version};
    const auto level=campaign_level_id(profile.adapter);const party_profile::Guid campaign{700,414};constexpr std::uint64_t epoch=UINT64_C(0x100000001);
    Endpoint host;std::uint16_t port=42700;while(port<42790&&!host.listen_dropin(port,profile,825))++port;
    REQUIRE(port<42790&&host.ready()&&host.enable_observer_control_host());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};REQUIRE(host.observe_environment(sky));
    AgentState a;a.id=2;a.section=21;a.level=level;a.health=1000;REQUIRE(host.observe_agent(a)&&host.publish_agent_scan(true,{{2,AgentLife::alive}}));
    JournalBook book;book.rows.push_back({{81,90,0},0,QuestPhase::active,true,"Task","Return"});REQUIRE(host.observe_journal(book));
    const bootstrap::BaselineId base{epoch,level,821,45000,1};REQUIRE(host.publish_dropin(profile,campaign,base));
    std::array<std::unique_ptr<Peer>,7> peers;for(unsigned i=0;i<peers.size();++i)peers[i]=std::make_unique<Peer>(i+1,profile,port);
    const auto camera=npc_scene::capture_camera({-5.f,20.f,30.f},{0.f,.5f,.8660254f});
    const auto avatar=npc_scene::capture_host("actors/test",{0.f,1.f,4.f},{1.f,0.f,0.f});REQUIRE(camera&&avatar);
    const std::map<std::uint64_t,std::uint64_t> meshes{{2,model_id("actors/fixture_npc")}};
    observer_control::Book<Body> bodies;int server,scene,story;const observer_control::Scope scope{&server,&scene,&story,epoch,host.ground_generation(),level};
    auto pump=[&]{host.poll();REQUIRE(host.sync_members().empty());for(auto& p:peers){
        try{p->pump();}catch(const std::exception& e){throw std::runtime_error("NPS"+std::to_string(p->mode)+": "+e.what());}}
        REQUIRE(host.publish_agent_scan(true,{{2,AgentLife::alive}}));(void)host.observe_journal(book);
        (void)host.observe_npc_models(meshes);(void)host.observe_npc_camera(camera);(void)host.observe_npc_host(avatar);
        const auto links=host.observer_control_links();REQUIRE(links.size<=3);
        REQUIRE(bodies.sync(scope,links,[](const observer_control::Link&){return std::make_unique<Body>();})==links.size);
        for(std::size_t i=0;i<links.size;++i){
            const auto& l=links.members[i];auto peer=std::find_if(peers.begin(),peers.end(),[&](const auto& p){return p->offer&&p->offer->token==l.offer.token;});
            REQUIRE(peer!=peers.end()&&(*peer)->controlled());auto lease=bodies.lease(l.offer.token);REQUIRE(lease&&host.arm_observer_control(*lease));
            if(auto move=host.read_observer_control(*lease)){
                const auto mode=static_cast<int>((*peer)->mode);REQUIRE(move->forward==mode*10&&move->pitch==mode*100);
                REQUIRE(bodies.observe(*lease,[&](Body&){(void)host.publish_observer_feedback(*lease,{{mode*1000,0,0},move->yaw,1000},move->pitch);return true;}));
            }
        }
    };
    auto until=steady_clock::now()+seconds(5);bool complete=false;
    while(steady_clock::now()<until){pump();if(std::all_of(peers.begin(),peers.end(),[](const auto& p){return p->complete();})){complete=true;break;}std::this_thread::sleep_for(milliseconds(2));}
    if(!complete)for(const auto& p:peers)std::cerr<<"NPS"<<p->mode<<" query/scene/camera/avatar/journal/control="<<p->queried<<'/'<<p->npcs<<'/'<<p->camera<<'/'<<p->avatar<<'/'<<bool(p->journal.view())<<'/'<<p->feedback<<'\n';
    REQUIRE(complete&&host.observer_control_links().size==3);
    // Continue pumping after all expected packets arrived, so the legacy
    // viewers also have a full timing window to catch unexpected traffic.
    until=steady_clock::now()+milliseconds(450);while(steady_clock::now()<until){pump();REQUIRE(host.observer_control_links().size==3);std::this_thread::sleep_for(milliseconds(2));}
    for(auto& p:peers){REQUIRE(p->complete());if(auto j=p->journal.view())REQUIRE(j->rows.size()==1&&j->rows.front()==book.rows.front());}
    // Actual public client selection: modern read-only NPS6, movement-only
    // NPS8, explicit NPS9. A fourth, raw NPS8 link also submits a typed pairing
    // claim to the local host to exercise the server capability gate itself.
    for(auto& p:peers)enet_peer_disconnect_now(p->wire_peer,0);
    until=steady_clock::now()+milliseconds(100);while(steady_clock::now()<until){host.poll();std::this_thread::sleep_for(milliseconds(2));}
    REQUIRE(host.observer_control_links().size==0);bodies.clear();
    Endpoint view,control,action;REQUIRE(view.connect_dropin(port,profile,"127.0.0.1",true,false)&&
        control.connect_dropin(port,profile,"127.0.0.1",true,true)&&
        action.connect_dropin(port,profile,"127.0.0.1",true,true,true));
    Peer raw8(8,profile,port);
    const auto member=personal::bind_guest(profile,campaign,{901,902});REQUIRE(member.has_value());
    bool started=false,modern=false,pair_requested=false,inspect_requested=false,control_denied=false;
    unsigned inspections=0;std::optional<bootstrap::Offer> view_offer,control_offer,action_offer;
    const auto model=model_id("actors/test");
    const auto peers_match=[](const observer_scene::Frame& f,std::uint64_t own,int a,int b){
        if(f.grant!=own||f.rows.size()!=2)return false;
        std::vector<int> positions;
        for(const auto& r:f.rows){if(r.visual==own||r.model!=model_id("actors/test"))return false;positions.push_back(r.cm[0]);}
        std::sort(positions.begin(),positions.end());return positions==std::vector<int>{a,b};
    };
    until=steady_clock::now()+seconds(6);
    while(steady_clock::now()<until){
        host.poll();view.poll();control.poll();action.poll();raw8.pump();
        REQUIRE(host.sync_members().empty()&&!view.is_ready()&&!control.is_ready()&&!action.is_ready()&&!view.id()&&!control.id()&&!action.id());
        REQUIRE(host.publish_agent_scan(true,{{2,AgentLife::alive}}));(void)host.observe_journal(book);
        (void)host.observe_npc_models(meshes);(void)host.observe_npc_camera(camera);(void)host.observe_npc_host(avatar);
        REQUIRE(host.enable_observer_actions_host(*member));
        if(!started&&view.dropin_snapshot_complete()&&control.dropin_snapshot_complete()&&action.dropin_snapshot_complete()){
            view_offer=view.dropin_offer();control_offer=control.dropin_offer();action_offer=action.dropin_offer();REQUIRE(view_offer&&control_offer&&action_offer);
            REQUIRE(!view.request_observer_control(*view_offer)&&control.request_observer_control(*control_offer)&&action.request_observer_control(*action_offer));started=true;
        }
        if(started){
            REQUIRE(!control.npc_camera_view(*control_offer)&&!action.npc_camera_view(*action_offer)&&
                !view.observer_control_view(*view_offer)&&!view.observer_scene_view(*view_offer));
            const auto links=host.observer_control_links();REQUIRE(links.size<=3);
            REQUIRE(bodies.sync(scope,links,[](const observer_control::Link&){return std::make_unique<Body>();})==links.size);
            std::vector<observer_scene::Observation> rows;
            for(std::size_t i=0;i<links.size;++i){
                const auto& token=links.members[i].offer.token;
                auto lease=bodies.lease(token);REQUIRE(lease&&host.arm_observer_control(*lease));
                int pos=0,axis=0,pitch=0;
                if(token==control_offer->token){
                    pos=7000;axis=70;pitch=700;
                    if(control.has_observer_control(*control_offer))(void)control.submit_observer_control(*control_offer,{70,0,700,700});
                }else if(token==action_offer->token){
                    pos=9000;axis=90;pitch=900;
                    if(action.has_observer_control(*action_offer))(void)action.submit_observer_control(*action_offer,{90,0,900,900});
                }else{
                    REQUIRE(raw8.offer&&token==raw8.offer->token);pos=8000;axis=80;pitch=800;
                }
                if(auto m=host.read_observer_control(*lease))REQUIRE(m->forward==axis&&m->pitch==pitch);
                const companion_input::BodyPose actual{{pos,0,0},static_cast<std::int16_t>(pitch),1000};
                REQUIRE(bodies.observe(*lease,[&](Body&){(void)host.publish_observer_feedback(*lease,actual,std::int16_t(pitch));return true;}));
                rows.push_back({*lease,actual,model,true,Direction::forward});
                if(token==action_offer->token){
                    (void)host.handle_observer_action(*lease,[&](const personal::Binding& paired,observer_action::Kind kind)->observer_action::Outcome{
                        REQUIRE(observer_action::same(*member,paired)&&kind==observer_action::Kind::inspect);
                        ++inspections;return {observer_action::Result::inspected,0,true};
                    });
                }else{
                    REQUIRE(!host.observer_action_binding(*lease));
                    REQUIRE(!host.handle_observer_action(*lease,[&](const personal::Binding&,observer_action::Kind)->observer_action::Outcome{
                        REQUIRE(false);return {};
                    }));
                }
            }
            REQUIRE(host.publish_observer_scene(rows));
            const auto control_pose=control.observer_control_view(*control_offer),action_pose=action.observer_control_view(*action_offer);
            if(control_pose){
                REQUIRE(!control.request_observer_pairing(*control_offer,*member)&&!control.observer_pairing_ready(*control_offer)&&
                    !control.submit_observer_action(*control_offer,observer_action::Kind::inspect));control_denied=true;
            }
            // Let the valid raw NPS8 claim run before the legitimate NPS9
            // claim, so a mistaken server-side upgrade cannot hide behind
            // the already-paired NPS9 member.
            if(action_pose&&raw8.claim_sent&&!pair_requested){
                REQUIRE(action.request_observer_pairing(*action_offer,*member));pair_requested=true;
            }
            if(action.observer_pairing_ready(*action_offer)&&!inspect_requested){
                REQUIRE(action.submit_observer_action(*action_offer,observer_action::Kind::inspect));inspect_requested=true;
            }
            const auto receipt=action.observer_action_receipt(*action_offer);
            const auto control_scene=control.observer_scene_view(*control_offer),action_scene=action.observer_scene_view(*action_offer);
            if(control_pose&&action_pose&&control_scene&&action_scene&&raw8.companions&&control_denied&&
               view.npc_camera_view(*view_offer)&&view.npc_host_view(*view_offer)&&control.npc_host_view(*control_offer)&&action.npc_host_view(*action_offer)&&
               view.dropin_journal_view(*view_offer)&&control.dropin_journal_view(*control_offer)&&action.dropin_journal_view(*action_offer)&&
               receipt&&receipt->result==observer_action::Result::inspected&&inspections==1&&
               peers_match(*control_scene,control_pose->grant_serial,8000,9000)&&peers_match(*action_scene,action_pose->grant_serial,7000,8000)){
                REQUIRE(control_pose->body.position[0]==7000&&action_pose->body.position[0]==9000);
                modern=true;break;
            }
        }
        std::this_thread::sleep_for(milliseconds(2));
    }
    REQUIRE(modern&&host.sync_members().empty()&&inspections==1);
    // Drain every queued packet on the raw NPS8 link after a successful NPS9
    // action. Its parser deliberately accepts no OA message at all.
    until=steady_clock::now()+milliseconds(250);
    while(steady_clock::now()<until){host.poll();view.poll();control.poll();action.poll();raw8.pump();std::this_thread::sleep_for(milliseconds(2));}
    REQUIRE(raw8.claim_sent&&!control.observer_pairing_ready(*control_offer)&&inspections==1&&host.sync_members().empty());
    std::cout<<"NPS1..7 fixed legacy streams; NPS6 modern read-only; NPS8 and NPS9 distinct companion scenes; NPS8 valid OA claim refused, NPS9 paired and inspected once; no gameplay members\n";

}catch(const std::exception& e){std::cerr<<"observer capability matrix: "<<e.what()<<"\n";return 1;}
