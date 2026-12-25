#pragma once
#include "oxrmp/native_guest_motion_input.hpp"
#include "oxrmp/observer_control.hpp"
#include "oxrmp/personal_profile.hpp"
namespace oxrmp::native_guest_action {
// OV11 is a dedicated managed participant's self-use request. There is no
// target/item ID, amount, health value, slot, stock event or script payload.
namespace nr=native_guest_role;
enum class Verb:std::uint8_t {subscribe=1,use_medkit,drop_medkit,pickup_medkit,subscribe_pickup,subscribe_supplies,drop_bandage,pickup_bandage,subscribe_boxes,take_box_medkit,take_box_bandage};
// all_caps is the already deployed use/drop provider mask. Pickup needs a
// separate explicit native-provider opt-in; existing host code never gains
// its bit from a header-only update.
constexpr std::uint8_t use_medkit_cap=1,drop_medkit_cap=2,pickup_medkit_cap=4,all_caps=use_medkit_cap|drop_medkit_cap;
constexpr std::uint8_t full_caps=all_caps|pickup_medkit_cap;
constexpr std::uint8_t drop_bandage_cap=8,pickup_bandage_cap=16,supply_caps=full_caps|drop_bandage_cap|pickup_bandage_cap;
constexpr std::uint8_t take_box_medkit_cap=32,take_box_bandage_cap=64,box_caps=supply_caps|take_box_medkit_cap|take_box_bandage_cap;
// Each older receipt vocabulary keeps its exact format/mask. The ordinal-zero
// supplies subscription negotiates an additional count, not arbitrary kinds.
// A separate boxes subscription adds two targetless native owner intents;
// it does not change receipt fields or grant access to container contents.
inline bool subscription(Verb v){return v==Verb::subscribe||v==Verb::subscribe_pickup||v==Verb::subscribe_supplies||v==Verb::subscribe_boxes;}
inline std::uint8_t negotiated_caps(std::uint8_t caps,bool pickup_protocol,bool supply_protocol=false,bool box_protocol=false){
    return caps&(box_protocol?box_caps:supply_protocol?supply_caps:pickup_protocol?full_caps:all_caps);
}
inline std::uint8_t capability(Verb v){return v==Verb::use_medkit?use_medkit_cap:v==Verb::drop_medkit?drop_medkit_cap:v==Verb::pickup_medkit?pickup_medkit_cap:
    v==Verb::drop_bandage?drop_bandage_cap:v==Verb::pickup_bandage?pickup_bandage_cap:
    v==Verb::take_box_medkit?take_box_medkit_cap:v==Verb::take_box_bandage?take_box_bandage_cap:0;}
inline bool box_verb(Verb v){return v==Verb::take_box_medkit||v==Verb::take_box_bandage;}
inline bool bandage_verb(Verb v){return v==Verb::drop_bandage||v==Verb::pickup_bandage||v==Verb::take_box_bandage;}
inline bool world_verb(Verb v){return v==Verb::drop_medkit||v==Verb::pickup_medkit||bandage_verb(v)||box_verb(v);}
enum class Status:std::uint8_t {idle=1,applied,denied,stale,recovery,waiting,pending}; // last two are LOCAL only
struct Outcome{Status status=Status::denied;std::uint8_t medkits{};bool inventory_known{};std::uint8_t capabilities{};std::uint8_t bandages{};bool bandages_known{};};
inline bool valid(Outcome o){
    if(o.status<Status::idle||o.status>Status::recovery||o.medkits>personal::capacity||(!o.inventory_known&&o.medkits)||(o.capabilities&~box_caps)||
       (o.bandages_known?!o.inventory_known||unsigned(o.medkits)+o.bandages>personal::capacity:bool(o.bandages)))return false;
    if(o.status==Status::stale||o.status==Status::recovery)return !o.inventory_known;
    if(o.status==Status::idle)return o.inventory_known;
    return o.status==Status::denied||o.inventory_known;
}
inline bool matches_verb(Verb v,Outcome o){
    if(!valid(o))return false;
    if(subscription(v))return o.status!=Status::applied;
    return capability(v)&&o.status!=Status::idle&&!(o.status==Status::applied&&bandage_verb(v)&&!o.bandages_known);
}
struct Request{nr::Frame ack;Verb verb;std::uint32_t ordinal{};};
inline bool valid(const Request& r){return r.ack.op==nr::Op::acknowledge&&nr::valid(r.ack)&&
    ((subscription(r.verb)&&!r.ordinal)||(capability(r.verb)&&r.ordinal));}
struct Receipt{nr::Frame ack;std::uint32_t ordinal{};Outcome value;bool supplies{};};
inline bool valid(const Receipt& r){
    if(!r.supplies&&(r.value.bandages||r.value.bandages_known||(r.value.capabilities&~full_caps)))return false;
    return r.ack.op==nr::Op::acknowledge&&nr::valid(r.ack)&&valid(r.value)&&
        (r.ordinal?r.value.status!=Status::idle:r.value.status!=Status::applied)&&
        (r.value.status==Status::idle?bool(r.value.capabilities):true);
}
inline bool same_ack(const nr::Frame& a,const nr::Frame& b){return a.op==nr::Op::acknowledge&&b.op==nr::Op::acknowledge&&
    nr::valid(a)&&nr::valid(b)&&a.sequence==b.sequence&&a.solved==b.solved&&native_guest_motion::exact_scope(a.scope,b.scope);}
// Already received on the exact live socket/ACK; only the owner thread may
// construct this token. The actual native action provider still verifies its
// own participant/custody/controller evidence before any mutation.
class Accepted final{
    friend class ::oxrmp::Endpoint;
    observer_control::Lease lease_;Request request_;std::uint64_t received_{};
    Accepted(const observer_control::Lease& lease,const Request& request,std::uint64_t at):lease_(lease),request_(request),received_(at){}
public:
    const observer_control::Lease& lease()const noexcept{return lease_;}
    const Request& request()const noexcept{return request_;}
    bool live(std::uint64_t now)const noexcept{return lease_.alive()&&now>=received_&&now-received_<1800;}
};
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+nr::wire::size;
constexpr std::size_t receipt_size(bool supplies){return header+(supplies?10:8);}
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==11;}
inline Bytes start(std::uint8_t op,const nr::Frame& ack){
    const auto frame=nr::wire::encode(ack);if(frame.size()!=nr::wire::size)return {};
    Bytes b{'O','V',11,op};b.insert(b.end(),frame.begin(),frame.end());return b;
}
inline std::optional<nr::Frame> read(const std::uint8_t* d,std::size_t n,std::uint8_t op){
    if(!prefix(d,n)||n<header||d[3]!=op)return {};
    auto f=nr::wire::decode(d+4,nr::wire::size);
    return f&&f->op==nr::Op::acknowledge?f:std::nullopt;
}
inline Bytes encode(const Request& r){if(!valid(r))return {};auto b=start(1,r.ack);if(b.empty())return {};
    c::put(b,r.ordinal,4);c::put(b,std::uint8_t(r.verb),1);return b;}
inline std::optional<Request> request(const std::uint8_t* d,std::size_t n){
    const auto ack=read(d,n,1);if(!ack||n!=header+5)return {};c::Reader r{d+header,n-header};
    const auto ordinal=std::uint32_t(r.get(4));Request out{*ack,Verb(r.get(1)),ordinal};return valid(out)?std::optional<Request>(out):std::nullopt;
}
inline Bytes encode(const Receipt& r){if(!valid(r))return {};auto b=start(r.supplies?3:2,r.ack);if(b.empty())return {};
    c::put(b,r.ordinal,4);c::put(b,std::uint8_t(r.value.status),1);c::put(b,r.value.medkits,1);c::put(b,r.value.inventory_known?1:0,1);c::put(b,r.value.capabilities,1);
    if(r.supplies){c::put(b,r.value.bandages,1);c::put(b,r.value.bandages_known?1:0,1);}return b;}
inline std::optional<Receipt> receipt(const std::uint8_t* d,std::size_t n){
    auto ack=read(d,n,2);bool supplies=false;if(!ack){ack=read(d,n,3);supplies=bool(ack);}
    if(!ack||n!=receipt_size(supplies))return {};c::Reader r{d+header,n-header};
    const auto ordinal=std::uint32_t(r.get(4));const auto status=Status(r.get(1));const auto count=std::uint8_t(r.get(1));const auto known=r.get(1);const auto caps=std::uint8_t(r.get(1));
    const auto bandages=supplies?std::uint8_t(r.get(1)):std::uint8_t{};const auto bandages_known=supplies?r.get(1):0;
    Receipt out{*ack,ordinal,{status,count,known!=0,caps,bandages,bandages_known!=0},supplies};
    return known<=1&&bandages_known<=1&&valid(out)?std::optional<Receipt>(out):std::nullopt;
}
}
}
