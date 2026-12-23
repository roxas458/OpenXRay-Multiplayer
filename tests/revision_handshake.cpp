// Legacy v11 through v15 handshake fixtures in both directions. A mismatch is
// an admission refusal, not a transient timeout or a partially joined world.
#include "oxrmp/endpoint.hpp"
#include <enet/enet.h>
#include <chrono>
#include <thread>
#include <memory>
#include <iostream>
using namespace oxrmp;
using NativeHost=std::unique_ptr<ENetHost,decltype(&enet_host_destroy)>;
static bool send_fixture(ENetPeer* peer,const Bytes& bytes) {
    auto packet=enet_packet_create(bytes.data(),bytes.size(),ENET_PACKET_FLAG_RELIABLE);
    if(!packet) return false;
    if(enet_peer_send(peer,0,packet)!=0){enet_packet_destroy(packet);return false;}
    return true;
}
static bool check(bool newHost,std::uint8_t version) {
    ENetAddress ip{};if(enet_address_set_host_ip(&ip,"127.0.0.1")!=0) return false;
    Profile profile{Game::call_of_pripyat,"openxray16:zaton","revision-test",wire_version};
    Bytes legacy_reject{'O','X',version,3,1,0,0,0,0,0,0,0};
    auto old=profile;old.protocol=version;auto legacy_hello=encode({Kind::hello,0,old});legacy_hello[2]=version;
    Endpoint modern;
    NativeHost legacy(nullptr,enet_host_destroy);
    // v14/v15 already supported three channels. A one-channel fixture would
    // be rejected for the wrong reason even by a v15 host admitting v15.
    const std::size_t channels=version>=14?wire_channels:1;
    if(newHost) {
        for(ip.port=29910;ip.port<29930 && !modern.listen(ip.port,profile);++ip.port) {}
        if(!modern.active()||!modern.ready()) return false;
        legacy.reset(enet_host_create(nullptr,1,channels,0,0));
        if(!legacy || !enet_host_connect(legacy.get(),&ip,channels,0)) return false;
    } else {
        for(ip.port=29910;ip.port<29930;++ip.port) {
            legacy.reset(enet_host_create(&ip,1,channels,0,0));
            if(legacy)break;
        }
        if(!legacy||!modern.connect(ip.port,profile))return false;
    }
    const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while(std::chrono::steady_clock::now()<until) {
        for(const auto& msg:modern.poll()) {
            if(msg.kind==Kind::joined || msg.kind==Kind::welcome) return false;
            if(msg.kind==Kind::reject) return !newHost && !modern.active();
        }
        ENetEvent ev{};
        while(enet_host_service(legacy.get(),&ev,0)>0) {
            if(ev.type==ENET_EVENT_TYPE_CONNECT && newHost && !send_fixture(ev.peer,legacy_hello))return false;
            if(ev.type!=ENET_EVENT_TYPE_RECEIVE)continue;
            std::unique_ptr<ENetPacket,decltype(&enet_packet_destroy)> packet(ev.packet,enet_packet_destroy);
            Bytes bytes(packet->data,packet->data+packet->dataLength);
            if(newHost) return bytes==legacy_reject && modern.is_ready() && modern.agent_snapshots().empty();
            if(bytes!=encode({Kind::hello,0,profile}) || !send_fixture(ev.peer,legacy_reject)) return false;
            enet_peer_disconnect_later(ev.peer,0);
        }
        enet_host_flush(legacy.get());
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    return false;
}
int main() {
    if(enet_initialize()!=0)return 1;
    bool ok=true;
    for(std::uint8_t version=11;version<wire_version;++version) {
        const bool as_host=check(true,version),as_guest=check(false,version);
        if(!as_host||!as_guest) {
            std::cerr<<"legacy v"<<unsigned(version)<<" host check="<<as_host<<" guest check="<<as_guest<<'\n';
            ok=false;
        }
    }
    enet_deinitialize();
    if(!ok)std::cerr<<"legacy refusal was not explicit in both directions\n";
    return ok?0:2;
}
