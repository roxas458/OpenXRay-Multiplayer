#include "oxrmp/dropin_bootstrap_wire.hpp"
#include <enet/enet.h>
#include <chrono>
#include <iostream>
#include <memory>
#include <thread>
using namespace oxrmp;
using namespace oxrmp::bootstrap;
namespace w=oxrmp::bootstrap::wire;
#define CHECK(b) do{if(!(b)){std::cerr<<"ENet bootstrap check line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
struct Runtime {bool ok=enet_initialize()==0;~Runtime(){if(ok)enet_deinitialize();}};
using Socket=std::unique_ptr<ENetHost,decltype(&enet_host_destroy)>;
using Packet=std::unique_ptr<ENetPacket,decltype(&enet_packet_destroy)>;
static bool send_bytes(ENetPeer* peer,const Bytes& bytes){
    if(!peer||bytes.empty())return false;
    Packet p(enet_packet_create(bytes.data(),bytes.size(),ENET_PACKET_FLAG_RELIABLE),enet_packet_destroy);
    if(!p||enet_peer_send(peer,0,p.get())!=0)return false;
    p.release();return true;
}
struct Client {
    Socket socket{enet_host_create(nullptr,1,1,0,0),enet_host_destroy};
    ENetPeer* remote=nullptr;
    Guest gate;
    Profile loaded;
    std::optional<Offer> offer;
    std::optional<Ack> ack;
    unsigned pieces=0,rejected_old=0,applied=0;
    explicit Client(std::uint64_t id,const Profile& profile):gate(21015,id),loaded(profile){}
};
int main(){
    Runtime runtime;CHECK(runtime.ok);ENetAddress addr{0,0};CHECK(!enet_address_set_host_ip(&addr,"127.0.0.1"));
    Socket server(enet_host_create(&addr,3,1,0,0),enet_host_destroy);CHECK(server&&!enet_socket_get_address(server->socket,&addr)&&addr.port);
    const party_profile::Guid campaign{700,414};
    const party_profile::World world{{11,22},{33,44}};
    Profile z{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"cop-local"),wire_version};
    auto j=z;j.adapter="openxray16:jupiter";
    const auto level=campaign_level_id(z.adapter);BaselineId base{71,level,90201,4011,3};
    Snapshot book;book.sky.level=level;book.sky.revision=1;book.sky.cycle="mist";book.sky.frame_key={77,78};
    QuestState q;q.id=81;q.task=4000;q.revision=2;q.phase=QuestPhase::active;book.quests.push_back(q);
    Host h(21015);CHECK(h.publish(z,base,book,campaign,Basis::checkpoint_bound));
    Client first(2,z),late(3,j);CHECK(first.socket&&late.socket);
    std::map<ENetPeer*,std::uint64_t> ids;std::uint64_t serial=1;
    std::optional<Piece> stale;std::optional<Ack> previous;
    unsigned rejected_old=0;bool errors=false;
    const auto send_frame=[&](ENetPeer* p,const w::Frame& f){return send_bytes(p,w::pack(f));};
    const auto rows=[&](ENetPeer* p,std::uint64_t id){
        while(auto row=h.next(id)){if(id==2&&!stale)stale=*row;if(!send_frame(p,*row))return false;}return true;
    };
    const auto server_events=[&]{
        ENetEvent ev{};
        while(enet_host_service(server.get(),&ev,0)>0){
            if(ev.type==ENET_EVENT_TYPE_CONNECT){ids.emplace(ev.peer,++serial);continue;}
            if(ev.type!=ENET_EVENT_TYPE_RECEIVE)return false;
            Packet packet(ev.packet,enet_packet_destroy);const auto* d=packet->data;const auto n=packet->dataLength;
            auto id=ids.at(ev.peer);
            if(auto frame=w::unpack(d,n)){
                auto ack=std::get_if<Ack>(&*frame);if(!ack)return false;
                auto admission=h.accept(id,*ack,100);if(!admission){if(ack->offer.base.epoch==base.epoch)return false;++rejected_old;continue;}
                if(!send_frame(ev.peer,*admission))return false;
            }else{
                auto msg=oxrmp::decode(d,n);if(!msg||msg->kind!=Kind::hello)return false;
                auto o=h.offer(id,msg->profile,0);if(!o||!send_frame(ev.peer,*o))return false;
                if(id==2){if(!rows(ev.peer,id))return false;}
                else {auto part=h.next(id);if(!part||!send_frame(ev.peer,*part))return false;}
            }
        }
        return true;
    };
    const auto guest_events=[&](Client& g){
        ENetEvent ev{};
        while(enet_host_service(g.socket.get(),&ev,0)>0){
            if(ev.type==ENET_EVENT_TYPE_CONNECT){Message m{Kind::hello};m.profile=g.loaded;if(!send_bytes(ev.peer,oxrmp::encode(m)))return false;continue;}
            if(ev.type!=ENET_EVENT_TYPE_RECEIVE)return false;
            Packet packet(ev.packet,enet_packet_destroy);auto frame=w::unpack(packet->data,packet->dataLength);if(!frame)return false;
            if(auto o=std::get_if<Offer>(&*frame)){
                if(!g.gate.begin(*o,g.loaded))return false;
                g.offer=*o;g.ack.reset();g.pieces=0;
            }else if(auto p=std::get_if<Piece>(&*frame)){
                if(!g.offer)return false;
                if(!g.gate.receive(*p)){if(p->token.epoch==g.offer->token.epoch)return false;++g.rejected_old;continue;}
                ++g.pieces;
            }else if(auto a=std::get_if<Admit>(&*frame)){
                if(!g.gate.confirm(*a))return false;
            }else return false;
        }
        if(g.offer&&!g.ack){
            g.ack=g.gate.install(g.loaded,base,[&](const Snapshot& snap){
                if(snap.quests.size()!=1||snap.quests[0].phase!=book.quests[0].phase||snap.sky.cycle!=book.sky.cycle)return false;
                ++g.applied;return true;
            });
            if(g.ack&&!send_frame(g.remote,*g.ack))return false;
        }
        return true;
    };
    const auto wait=[&](auto pred){
        auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        do{if(!server_events()||!guest_events(first)||!guest_events(late)){errors=true;return false;}
           if(pred())return true;
           std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }while(std::chrono::steady_clock::now()<deadline);return false;
    };
    first.remote=enet_host_connect(first.socket.get(),&addr,1,0);CHECK(first.remote);
    CHECK(wait([&]{return h.ready(2)&&first.gate.ready();})&&first.applied==1);
    previous=first.ack;CHECK(previous&&stale);
    late.remote=enet_host_connect(late.socket.get(),&addr,1,0);CHECK(late.remote);
    CHECK(wait([&]{return late.pieces==1;})&&!h.ready(3)&&!late.gate.ready()&&late.applied==0);
    h.fence();first.gate.fence();late.gate.fence();CHECK(!h.ready(2)&&!h.ready(3)&&!first.gate.ready());
    ++base.epoch;base.generation=1;++base.receipt;book.quests[0].phase=QuestPhase::completed;book.sky.cycle="storm";
    CHECK(h.publish(z,base,book,campaign,Basis::checkpoint_bound));
    for(auto& peer:ids){
        auto o=h.offer(peer.second,z,20);CHECK(o&&send_frame(peer.first,*o));
        auto old=*stale;old.token.peer=peer.second;CHECK(send_frame(peer.first,old)&&rows(peer.first,peer.second));
    }
    CHECK(send_frame(first.remote,*previous));
    CHECK(wait([&]{return h.ready(2)&&first.gate.ready()&&late.pieces==2&&rejected_old==1;})&&late.rejected_old==1&&first.rejected_old==1);
    CHECK(!h.ready(3)&&!late.gate.ready()&&late.applied==0); // received EVERYTHING, still on wrong native map
    late.loaded=z;
    CHECK(wait([&]{return h.ready(3)&&late.gate.ready();})&&late.applied==1&&first.applied==2&&!errors);
    // Closed codec boundaries and strict framing. A normal gameplay packet is never admitted as a piece.
    auto data=w::pack(*late.ack);for(std::size_t n=0;n<data.size();++n)CHECK(!w::unpack(data.data(),n));
    data.push_back(4);CHECK(!w::unpack(data.data(),data.size()));
    auto command=oxrmp::encode(Message{Kind::ready,3});CHECK(!w::unpack(command.data(),command.size()));
    data=w::pack(*stale);CHECK(data.size()>42);data.resize(38);data.insert(data.end(),command.begin(),command.end());
    CHECK(!w::unpack(data.data(),data.size()));
    std::cout<<"real loopback ENet host + 2 guests: late join withheld on partial/incorrect-level world; old pieces and ack rejected, atomic epoch update admitted only after exact host confirmation\n";
}
