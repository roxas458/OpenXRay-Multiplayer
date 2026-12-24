// Exercise the exact shipped listener with the seven fixed, local-only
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
    bool queried=false,requested=false,npcs=false,camera=false,avatar=false,feedback=false;
    observer_journal::Mirror journal;
    std::uint32_t query=0,move_seq=0;
    steady_clock::time_point queried_at{},move_at{};
    std::optional<companion_input::Permit> permit;
    bool controlled()const{return mode==3||mode==5||mode==7;}
    bool wants_camera()const{return mode==2||mode==4||mode==6;}
    bool wants_avatar()const{return mode>=4;}
    bool wants_journal()const{return mode>=6;}
    explicit Peer(unsigned m,const Profile& p,std::uint16_t port):mode(m),profile(p){
        REQUIRE(mode>=1&&mode<=7);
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
    // Also verify the actual public client selection, not just fixed raw
    // legacy negotiation. Fresh modern scene peers should now request NPS6/7.
    for(auto& p:peers)enet_peer_disconnect_now(p->wire_peer,0);
    until=steady_clock::now()+milliseconds(100);while(steady_clock::now()<until){host.poll();std::this_thread::sleep_for(milliseconds(2));}
    REQUIRE(host.observer_control_links().size==0);bodies.clear();
    Endpoint view,control;REQUIRE(view.connect_dropin(port,profile,"127.0.0.1",true,false)&&control.connect_dropin(port,profile,"127.0.0.1",true,true));
    bool started=false,modern=false;std::optional<bootstrap::Offer> view_offer,control_offer;
    until=steady_clock::now()+seconds(5);
    while(steady_clock::now()<until){
        host.poll();view.poll();control.poll();REQUIRE(host.sync_members().empty()&&!view.is_ready()&&!control.is_ready()&&!view.id()&&!control.id());
        REQUIRE(host.publish_agent_scan(true,{{2,AgentLife::alive}}));(void)host.observe_journal(book);
        (void)host.observe_npc_models(meshes);(void)host.observe_npc_camera(camera);(void)host.observe_npc_host(avatar);
        if(!started&&view.dropin_snapshot_complete()&&control.dropin_snapshot_complete()){
            view_offer=view.dropin_offer();control_offer=control.dropin_offer();REQUIRE(view_offer&&control_offer);
            REQUIRE(!view.request_observer_control(*view_offer)&&control.request_observer_control(*control_offer));started=true;
        }
        if(started){
            REQUIRE(!control.npc_camera_view(*control_offer)&&!view.observer_control_view(*view_offer));
            const auto links=host.observer_control_links();REQUIRE(links.size<=1);
            REQUIRE(bodies.sync(scope,links,[](const observer_control::Link&){return std::make_unique<Body>();})==links.size);
            if(links.size){
                REQUIRE(links.members[0].offer.token==control_offer->token);auto lease=bodies.lease(control_offer->token);REQUIRE(lease&&host.arm_observer_control(*lease));
                if(control.has_observer_control(*control_offer))(void)control.submit_observer_control(*control_offer,{70,0,700,700});
                if(auto m=host.read_observer_control(*lease)){REQUIRE(m->forward==70);(void)host.publish_observer_feedback(*lease,{{7000,0,0},m->yaw,1000},m->pitch);}
            }
            const auto pose=control.observer_control_view(*control_offer);
            if(pose&&view.npc_camera_view(*view_offer)&&view.npc_host_view(*view_offer)&&control.npc_host_view(*control_offer)&&
               view.dropin_journal_view(*view_offer)&&control.dropin_journal_view(*control_offer)){
                REQUIRE(pose->body.position[0]==7000&&pose->pitch==700);modern=true;break;
            }
        }
        std::this_thread::sleep_for(milliseconds(2));
    }
    REQUIRE(modern&&host.sync_members().empty());std::cout<<"NPS1/2 legacy, NPS3/5/7 own control, NPS4/6 read-only, NPS6/7 journal, NPS4/5/6/7 avatar; 7 real local ENet peers and public NPS6/7 selection, no gameplay members\n";
}catch(const std::exception& e){std::cerr<<"observer capability matrix: "<<e.what()<<"\n";return 1;}
