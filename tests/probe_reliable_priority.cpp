#include "probe_reliable_budget.hpp"
#include "probe_scene_schedule.hpp"
#include "checkpoint_read_schedule.hpp"
#include "checkpoint_disposable_budget.hpp"
#include <array>
#include <utility>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
using namespace oxrmp;
namespace pb=probe_budget;
using namespace std::chrono;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("probe reliable priority line ")+std::to_string(__LINE__)+": " #x);}while(false)
int main()try{
    CHECK(enet_initialize()==0);
    struct Cleanup{~Cleanup(){enet_deinitialize();}} cleanup;
    using Host=std::unique_ptr<ENetHost,decltype(&enet_host_destroy)>;
    ENetAddress ip{};CHECK(enet_address_set_host_ip(&ip,"127.0.0.1")==0);
    Host sender(enet_host_create(&ip,1,4,0,0),enet_host_destroy),receiver(enet_host_create(nullptr,1,4,0,0),enet_host_destroy);
    CHECK(sender&&receiver&&enet_socket_get_address(sender->socket,&ip)==0&&ip.port);
    // Both endpoints are this fixture's own local sockets. No external host.
    sender->maximumWaitingData=receiver->maximumWaitingData=64*1024;
    auto* out=enet_host_connect(receiver.get(),&ip,4,0);CHECK(out);
    ENetPeer* peer=nullptr;bool connected=false;
    std::vector<std::uint8_t> expected,received;
    using Images=std::vector<std::vector<std::uint8_t>>;
    std::array<Images,3> scene_expected,scene_received;
    auto pump=[&](ENetHost* host){
        ENetEvent e{};
        for(unsigned n=0;n<128;++n){
            const auto code=enet_host_service(host,&e,0);CHECK(code>=0);if(!code)break;
            if(e.type==ENET_EVENT_TYPE_CONNECT){if(host==sender.get())peer=e.peer;else connected=true;}
            if(e.type==ENET_EVENT_TYPE_RECEIVE){
                CHECK(host==receiver.get()&&e.channelID<4&&e.packet&&e.packet->dataLength>0);
                if(!e.channelID)received.push_back(e.packet->data[0]);
                else scene_received[e.channelID-1].emplace_back(e.packet->data,e.packet->data+e.packet->dataLength);
                enet_packet_destroy(e.packet);
            }
            CHECK(e.type!=ENET_EVENT_TYPE_DISCONNECT);
        }
    };
    auto wait=[&](auto condition){
        const auto end=steady_clock::now()+seconds(5);
        do{pump(sender.get());pump(receiver.get());if(condition())return;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<end);
        throw std::runtime_error("loopback wait expired");
    };
    wait([&]{return peer&&connected&&pb::inspect(peer).span==0;});
    auto queue=[&](std::size_t n){
        CHECK(n>0&&expected.size()<255);
        const auto value=static_cast<std::uint8_t>(expected.size()+1);
        std::vector<std::uint8_t> bytes(n,value);
        auto* packet=enet_packet_create(bytes.data(),bytes.size(),ENET_PACKET_FLAG_RELIABLE);CHECK(packet);
        if(enet_peer_send(peer,0,packet)){enet_packet_destroy(packet);throw std::runtime_error("queue");}
        expected.push_back(value);
    };
    // Deterministic starvation regression: enqueue the same frame's bulk
    // reliable scene rows before any ENet service/flush. Old guard is still
    // permissive because the bytes sit in a DIFFERENT outgoing list.
    while(probe_scene_room(peer,1000)){CHECK(expected.size()<24);queue(1000);}
    const auto scene_count=expected.size();const auto usage=pb::inspect(peer);
    CHECK(scene_count>0&&usage.pending>=scene_count&&usage.pending_bytes>=scene_count*1000&&usage.span>=scene_count);
    CHECK(peer->reliableDataInTransit<12288&&enet_list_size(&peer->outgoingCommands)<24); // old guard would still enqueue
    CHECK(!probe_scene_room(peer,1000));
    // The higher-frequency pair lane admits actual small packets only with
    // space for the matching body/clock/role rows. It cannot consume the
    // final ordered slots reserved for two private receipts.
    CHECK(probe_pose_room(peer,256,3));
    while(probe_pose_room(peer,256,3)){CHECK(expected.size()<24);queue(256);}
    CHECK(expected.size()>scene_count&&!probe_pose_room(peer,256,3));
    CHECK(probe_control_room(peer,128));queue(128); // closed action receipt
    CHECK(probe_control_room(peer,1200));queue(1200); // bounded quest reply
    CHECK(!probe_scene_room(peer,1000));
    // ENet preserves the original channel ordering; priority comes from
    // reserving admission, not overtaking already queued scene frames.
    enet_host_flush(sender.get());
    const auto in_flight=pb::inspect(peer);CHECK(in_flight.span>=expected.size()&&in_flight.bytes>0);
    std::this_thread::sleep_for(milliseconds(100));pump(receiver.get());
    std::this_thread::sleep_for(milliseconds(100)); // host sees ACK only after the 200 ms hold
    wait([&]{return received.size()==expected.size()&&pb::inspect(peer).span==0;});
    CHECK(received==expected&&pb::inspect(peer).bytes==0&&probe_scene_room(peer,1000));
    // Dense, frequently refreshed scene data must not starve the later
    // independent observations. Leave exactly one remaining bulk slot in
    // the actual ENet queues each poll. Every stream is ready in this
    // deterministic fixture (worst case). Fixed-priority scheduling would
    // spend all of those slots on stream zero, even across many drains.
    namespace ps=probe_scene_schedule;
    ps::Rotation<ps::count> presentation,other_peer;
    std::vector<std::size_t> observed_lanes,other_lanes;
    for(std::size_t i=0;i<ps::count+1;++i){
        while(probe_scene_room(peer,2400))queue(1200);
        CHECK(probe_scene_room(peer,1200));
        CHECK(presentation.run([&]{return probe_scene_room(peer);},[&](std::size_t slot){observed_lanes.push_back(slot);queue(1200);return true;}));
        CHECK(!probe_scene_room(peer)&&observed_lanes.size()==i+1&&observed_lanes.back()==i%ps::count);
        CHECK(presentation.run([&]{return probe_scene_room(peer);},[&](std::size_t){CHECK(false);return false;})); // room miss preserves turn
        enet_host_flush(sender.get());
        wait([&]{return received.size()==expected.size()&&pb::inspect(peer).span==0;});
        CHECK(received==expected);
    }
    CHECK(other_peer.run([]{return true;},[&](std::size_t slot){other_lanes.push_back(slot);return true;}));
    CHECK(other_lanes.size()==ps::count&&other_lanes.front()==0&&other_lanes.back()==ps::count-1);
    presentation={};observed_lanes.clear();
    CHECK(presentation.run([]{return true;},[&](std::size_t slot){observed_lanes.push_back(slot);return true;}));
    CHECK(observed_lanes.size()==ps::count&&observed_lanes.front()==0&&observed_lanes.back()==ps::count-1);
    // Actual ENet queue: the checkpoint read round must preserve its
    // blocked turn even across repeated polls while acknowledgments remain withheld.
    // The host's journal packet may move first ONCE; all saturated intervals
    // must not repeatedly favor the same stream (slow read pacing).
    namespace cr=checkpoint_read_schedule;
    cr::Rotation read_round,another_member;
    std::vector<cr::Stream> native_order;
    expected.clear();received.clear();
    auto serve_read=[&](cr::Stream stream){
        if(!probe_scene_room(peer,1200))return cr::Step::blocked;
        native_order.push_back(stream);queue(1200);return cr::Step::queued;
    };
    for(unsigned turn=0;turn<6;++turn){
        while(probe_scene_room(peer,2400))queue(1200);
        CHECK(probe_scene_room(peer,1200));
        CHECK(read_round.run(serve_read));
        CHECK(native_order.size()==turn+1&&native_order.back()==static_cast<cr::Stream>(turn%3));
        for(unsigned n=0;n<11;++n) CHECK(read_round.run(serve_read)); // many no-room game ticks
        CHECK(native_order.size()==turn+1);
        CHECK(probe_control_room(peer,128));queue(128);
        enet_host_flush(sender.get());
        std::this_thread::sleep_for(milliseconds(100));pump(receiver.get());
        std::this_thread::sleep_for(milliseconds(100));
        wait([&]{return received.size()==expected.size()&&pb::inspect(peer).span==0;});
        CHECK(received==expected);
    }
    // A due watch page can be larger than the next available allowance.
    // Preserve its turn rather than permanently spending that allowance on
    // the smaller journal pulse or marker. A different member stays independent.
    CHECK(read_round.run([&](cr::Stream stream){
        return stream==cr::Stream::journal||stream==cr::Stream::markers?cr::Step::idle:cr::Step::blocked;
    }));
    while(probe_scene_room(peer,2400))queue(1200);
    CHECK(probe_scene_room(peer,1200)&&!probe_scene_room(peer,2400));
    CHECK(read_round.run([&](cr::Stream stream){CHECK(stream==cr::Stream::watch);return cr::Step::blocked;}));
    CHECK(another_member.run([&](cr::Stream stream){CHECK(stream==cr::Stream::journal);return cr::Step::blocked;}));
    enet_host_flush(sender.get());
    wait([&]{return received.size()==expected.size()&&pb::inspect(peer).span==0;});
    unsigned sent_reads=0;
    CHECK(read_round.run([&](cr::Stream stream){
        if(sent_reads)return cr::Step::idle;
        CHECK(stream==cr::Stream::watch&&probe_scene_room(peer,2400));queue(2400);++sent_reads;
        return cr::Step::queued;
    }));
    CHECK(sent_reads==1);
    enet_host_flush(sender.get());wait([&]{return received.size()==expected.size()&&pb::inspect(peer).span==0;});
    CHECK(received==expected);
    CHECK(!read_round.run([](cr::Stream){return cr::Step::error;}));
    // Force just the actual ENet 16-bit boundary on our own independent
    // presentation lanes; no artificial authenticated role or packet
    // injection. Small packets remain unsequenced, a large wrap gets
    // acknowledged only when a peer-wide reliable payload allowance exists.
    namespace db=checkpoint_disposable_budget;
    expected.clear();received.clear();
    CHECK(peer->channelCount==4&&out->channelCount==4);
    constexpr std::size_t large=3072,single_datagram=64;
    auto queue_scene=[&](unsigned channel,std::size_t n,std::uint8_t value){
        const auto flags=db::display_flags(peer,channel,n,24);CHECK(flags);
        std::vector<std::uint8_t> bytes(n,value);
        auto* packet=enet_packet_create(bytes.data(),bytes.size(),*flags);CHECK(packet);
        if(enet_peer_send(peer,static_cast<enet_uint8>(channel),packet)){
            enet_packet_destroy(packet);throw std::runtime_error("scene queue");
        }
        scene_expected[channel-1].push_back(std::move(bytes));
    };
    peer->channels[1].outgoingUnreliableSequenceNumber=UINT16_MAX;
    auto before_wrap=peer->channels[1].outgoingReliableSequenceNumber;
    while(probe_scene_room(peer,1200))queue(1200);
    CHECK(!db::display_flags(peer,1,large,24)); // channel 0 is saturated, no extra reliable wrap
    CHECK(peer->channels[1].outgoingUnreliableSequenceNumber==UINT16_MAX&&peer->channels[1].outgoingReliableSequenceNumber==before_wrap);
    CHECK(db::display_flags(peer,1,single_datagram,24)==ENET_PACKET_FLAG_UNSEQUENCED);
    queue_scene(1,single_datagram,90);
    CHECK(peer->channels[1].outgoingReliableSequenceNumber==before_wrap&&peer->channels[1].outgoingUnreliableSequenceNumber==UINT16_MAX);
    // This local classification fixture deliberately verifies delivery
    // of the chosen single datagram; do not let synthetic ENet throttle
    // after our artificial ACK holds turn it into probabilistic omission.
    peer->packetThrottle=ENET_PEER_PACKET_THROTTLE_SCALE;
    enet_host_flush(sender.get());
    wait([&]{return received==expected&&scene_received==scene_expected&&pb::inspect(peer).span==0;});
    // Many tiny ordered receipts may use the lower-priority channel-0
    // ordinal allowance while leaving real byte/window and higher-priority
    // proof reserve. A different-channel wrap must still be able to proceed.
    for(unsigned n=0;n<15;++n){CHECK(probe_control_room(peer,64));queue(64);}
    CHECK(!probe_scene_room(peer,large)&&probe_control_room(peer,256,2));
    CHECK(db::display_flags(peer,1,large,24)==ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT);
    enet_host_flush(sender.get());
    wait([&]{return received==expected&&pb::inspect(peer).span==0;});
    for(unsigned channel=2;channel<=3;++channel)peer->channels[channel].outgoingUnreliableSequenceNumber=UINT16_MAX;
    CHECK(db::display_flags(peer,1,large,24)==ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT);
    queue_scene(1,large,91);
    CHECK(peer->channels[1].outgoingReliableSequenceNumber!=before_wrap&&peer->channels[1].outgoingUnreliableSequenceNumber==0);
    queue_scene(2,large,92);
    // Two actual independent wrap packets are pending reliable commands,
    // even though channel-zero span is empty and unreliable queue has room.
    CHECK(enet_list_size(&peer->outgoingSendReliableCommands)>0&&pb::inspect(peer).span==0);
    CHECK(!db::display_flags(peer,3,large,24)); // 6,144 + 3,072 > 8,192
    CHECK(peer->channels[3].outgoingUnreliableSequenceNumber==UINT16_MAX);
    CHECK(probe_control_room(peer,128));queue(128);
    enet_host_flush(sender.get());
    CHECK(peer->reliableDataInTransit>0&&!db::display_flags(peer,3,large,24));
    std::this_thread::sleep_for(milliseconds(100));pump(receiver.get());
    std::this_thread::sleep_for(milliseconds(100));
    wait([&]{return received==expected&&scene_received==scene_expected&&
        pb::inspect(peer).span==0&&peer->reliableDataInTransit==0;});
    CHECK(db::display_flags(peer,3,large,24)==ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT);
    queue_scene(3,large,93);enet_host_flush(sender.get());
    wait([&]{return scene_received==scene_expected&&peer->reliableDataInTransit==0;});
    CHECK(peer->channels[3].outgoingUnreliableSequenceNumber==0);
    const auto after_wrap=peer->channels[3].outgoingReliableSequenceNumber;
    // After actual reliable wrap completes, subsequent large scene data
    // resumes the ordinary disposable fragment lane; not permanently reliable.
    queue_scene(3,large,94);
    CHECK(peer->channels[3].outgoingReliableSequenceNumber==after_wrap&&peer->channels[3].outgoingUnreliableSequenceNumber>0);
    peer->packetThrottle=ENET_PEER_PACKET_THROTTLE_SCALE;
    enet_host_flush(sender.get());wait([&]{return scene_received==scene_expected;});
    CHECK(scene_received==scene_expected);
    std::cout<<"PROBE_RELIABLE_PRIORITY_OK real ENet queued scenes, reserved pose/control, 200 ms ACK hold, ordered receipts and fair per-peer scene resumption\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
