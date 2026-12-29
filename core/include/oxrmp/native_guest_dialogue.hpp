#pragma once
#include "oxrmp/native_guest_motion_input.hpp"
#include "oxrmp/dialogue.hpp"
#include "oxrmp/dialogue_observation.hpp"
#include "oxrmp/observer_control.hpp"
#include "oxrmp/script_dialogue_person.hpp"
#include <tuple>
#include <type_traits>
namespace oxrmp::native_guest_dialogue {
// OV17 is the versioned native dialogue lane (supersedes OV7). It is not
// stock talk, normal OX Ready, or the pending observer E action.
// A peer only requests its OWN current acknowledged role's nearby use or a
// numbered response from the host's current offer. No target/script/task,
// money, native position, choice string or speaker claims travel inbound.
namespace nr=native_guest_role;
enum class Verb:std::uint8_t {subscribe=1,begin,choose,cancel,subscribe_host_speech};
enum class Status:std::uint8_t {idle=1,offered,spoken,closed,committed,cancelled,denied,stale,recovery,pending}; // pending is LOCAL ONLY; never a wire outcome
constexpr std::size_t max_options=8;
inline bool same_ack(const nr::Frame& a,const nr::Frame& b){return nr::valid(a)&&nr::valid(b)&&a.sequence==b.sequence&&a.solved==b.solved&&native_guest_motion::exact_scope(a.scope,b.scope);}
// A newer independently acknowledged grant can deliver an older exact
// ordinal's terminal receipt. Scope/step/ACK floors never regress.
inline bool receipt_ack_follows(const nr::Frame& request,const nr::Frame& reply){
    return nr::valid(request)&&nr::valid(reply)&&request.op==nr::Op::acknowledge&&reply.op==nr::Op::acknowledge&&
        nr::follows(request.scope,reply.scope)&&request.solved.role==reply.solved.role&&
        request.sequence<=reply.sequence&&request.solved.step<=reply.solved.step;
}
struct Request{nr::Frame ack;Verb verb;std::uint32_t ordinal{};std::uint64_t token{};std::uint8_t row{};};
inline bool valid(const Request& r){
    if(r.ack.op!=nr::Op::acknowledge||!nr::valid(r.ack))return false;
    switch(r.verb){
    case Verb::subscribe:return !r.ordinal&&!r.token&&!r.row;
    case Verb::subscribe_host_speech:return !r.ordinal&&!r.token&&!r.row;
    case Verb::begin:return r.ordinal&&!r.token&&!r.row;
    case Verb::choose:return r.ordinal&&r.token&&r.row<max_options;
    case Verb::cancel:return r.ordinal&&r.token&&!r.row;
    }return false;
}
inline bool same_request(const Request& a,const Request& b){return valid(a)&&valid(b)&&same_ack(a.ack,b.ack)&&
    a.verb==b.verb&&a.ordinal==b.ordinal&&a.token==b.token&&a.row==b.row;}
struct Contact{std::uint16_t native_id{};std::uint32_t story{};std::uint64_t agent{};std::string npc;script_dialogue::Person script=script_dialogue::Person::none;
    bool operator==(const Contact& c)const{return std::tie(native_id,story,agent,npc,script)==std::tie(c.native_id,c.story,c.agent,c.npc,c.script);}};
inline bool script_only(const Contact& c){return c.script!=script_dialogue::Person::none;}
inline bool valid(const Contact& c){return c.native_id&&c.native_id!=UINT16_MAX&&script_dialogue::valid(c.story,c.script)&&c.agent&&valid_dialogue_label(c.npc,dialogue_name_max);}
inline bool empty(const Contact& c){return !c.native_id&&!c.story&&!c.agent&&c.npc.empty()&&!script_only(c);}
struct WalletDelta{std::uint32_t amount{};bool paid{};bool operator==(const WalletDelta& other)const{return amount==other.amount&&paid==other.paid;}};
inline bool valid(const WalletDelta& delta){return delta.amount&&delta.amount<=20000u;}
struct Outcome{
    Status status=Status::denied;Contact contact;std::uint64_t token{};std::vector<std::string> options;
    std::string selected,npc_reply;
    std::optional<WalletDelta> wallet{}; // actual own committed effect receipt only, not public speech
    bool operator==(const Outcome& o)const{return std::tie(status,contact,token,options,selected,npc_reply,wallet)==std::tie(o.status,o.contact,o.token,o.options,o.selected,o.npc_reply,o.wallet);}
};
inline bool accepted(Status s){return s==Status::spoken||s==Status::closed||s==Status::committed;}
inline bool has_offer(Status s){return s==Status::offered||s==Status::spoken;}
inline constexpr std::size_t opening_text_max=768,reply_limit=1200,opening_reply_limit=2048;
inline bool opening_fits(const Outcome& o){
    // Native reply header, fixed receipt fields, contact, option count,
    // option text prefixes and the two speech fields. Reject before an
    // opening could create an oversized undeliverable signed offer.
    std::size_t size=4+nr::wire::size+17+15+o.contact.npc.size()+1+1+2+o.npc_reply.size();
    if(script_only(o.contact))++size;
    for(const auto& option:o.options)size+=1+option.size();
    return size<=opening_reply_limit;
}
inline bool valid(const Outcome& o){
    // An authenticated host may commit an original member-terminal
    // phrase whose graph has NO NPC reply. Do not invent a reply on wire;
    // source/owner eligibility and the mutation receipt remain host-only.
    if(script_only(o.contact)&&(o.wallet||(o.status==Status::committed&&
       !script_dialogue::permits_commit(o.contact.script))))return false;
    if(o.status<Status::idle||o.status>Status::recovery||o.options.size()>max_options)return false;
    // The existing private receipt can also acknowledge a fully committed
    // original NPC credit before an authored member close. Fresh spoken
    // token/options remain mandatory; no offer, denial or public money.
    if(o.wallet&&((o.status!=Status::committed&&o.status!=Status::spoken)||!valid(*o.wallet)))return false;
    if(has_offer(o.status)){if(!o.token||o.options.empty())return false;for(const auto& l:o.options)if(!valid_dialogue_label(l))return false;}
    else if(o.token||!o.options.empty())return false;
    if(accepted(o.status))return valid(o.contact)&&valid_dialogue_label(o.selected)&&
        (o.npc_reply.empty()?o.status!=Status::spoken:valid_dialogue_label(o.npc_reply));
    // Only the authenticated Begin's private offered receipt can carry
    // an NPC-first opening. It is not a guest selection, accepted event,
    // reward, or a spoken continuation. The old OV7 parser rejects OV17.
    if(!o.selected.empty())return false;
    if(o.status==Status::offered)return valid(o.contact)&&
        (o.npc_reply.empty()||(valid_dialogue_label(o.npc_reply,opening_text_max)&&opening_fits(o)));
    return o.npc_reply.empty()&&empty(o.contact);
}
inline bool follows_request(const Request& r,const Outcome& current,const Outcome& result){
    if(!valid(r)||!valid(current)||!valid(result)||result.status==Status::idle)return false;
    if(r.verb==Verb::begin)return !has_offer(current.status)&&(result.status==Status::offered||result.status==Status::denied||result.status==Status::stale||result.status==Status::recovery);
    if(!has_offer(current.status)||r.token!=current.token)return false;
    if(r.verb==Verb::cancel)return result.status==Status::cancelled||result.status==Status::denied||result.status==Status::stale||result.status==Status::recovery;
    if(r.verb!=Verb::choose||r.row>=current.options.size())return false;
    if(!accepted(result.status))return result.status==Status::denied||result.status==Status::stale||result.status==Status::recovery;
    return result.contact==current.contact&&result.selected==current.options[r.row]&&
        (!has_offer(result.status)||result.token!=current.token);
}
// Only an exact previously offered choice can request an asynchronous
// native transaction. The empty pending marker is never a host reply.
inline bool defer_choice(const Request& r,const Outcome& before,const Outcome& local){
    return valid(r)&&r.verb==Verb::choose&&valid(before)&&has_offer(before.status)&&r.token==before.token&&r.row<before.options.size()&&
        local.status==Status::pending&&empty(local.contact)&&!local.token&&local.options.empty()&&local.selected.empty()&&local.npc_reply.empty()&&!local.wallet;
}
// Both copies of an already accepted exact native completion are prepared
// before retiring the old handling/offer. The caller retains the original
// immutable result on allocation failure, then retries only this copy step.
struct StagedCompletion{
    Outcome current;
    std::optional<std::pair<std::uint32_t,Outcome>> response;
};
static_assert(std::is_nothrow_move_constructible_v<Outcome>&&std::is_nothrow_move_assignable_v<Outcome>);
static_assert(std::is_nothrow_move_constructible_v<StagedCompletion>);
static_assert(std::is_nothrow_move_assignable_v<std::optional<std::pair<std::uint32_t,Outcome>>>);
template<class Copy>
std::optional<StagedCompletion> stage_completion_receipt(std::uint32_t ordinal,const Outcome& value,Copy&& copy)noexcept{
    try{
        if(!ordinal||!valid(value)||value.status==Status::idle)return {};
        return StagedCompletion{copy(value),std::optional<std::pair<std::uint32_t,Outcome>>{std::in_place,ordinal,copy(value)}};
    }catch(...){return {};}
}
inline std::optional<StagedCompletion> stage_completion_receipt(std::uint32_t ordinal,const Outcome& value)noexcept{
    return stage_completion_receipt(ordinal,value,[](const Outcome& source){return source;});
}
struct Reply{nr::Frame ack;std::uint32_t sequence{},request{};Outcome value;};
inline bool valid(const Reply& r){return r.ack.op==nr::Op::acknowledge&&nr::valid(r.ack)&&r.sequence&&valid(r.value)&&
    (r.value.status==Status::idle?!r.request:bool(r.request));}
struct Event{
    nr::Frame ack;std::uint32_t sequence{};std::uint64_t speaker{};Contact contact;std::string selected,npc_reply;bool committed{};
};
inline bool valid(const Event& e){return e.ack.op==nr::Op::acknowledge&&nr::valid(e.ack)&&e.sequence&&e.speaker&&valid(e.contact)&&(!script_only(e.contact)||(e.speaker!=1&&(!e.committed||script_dialogue::permits_commit(e.contact.script))))&&
    (e.speaker==1?(!e.committed&&e.npc_reply.empty()):true)&&valid_dialogue_label(e.selected,e.speaker==1?dialogue_observed_text_max:dialogue_label_max)&&(e.npc_reply.empty()||valid_dialogue_label(e.npc_reply));}
class Accepted final {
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
constexpr std::size_t header=4+nr::wire::size,ordinary_limit=reply_limit,limit=opening_reply_limit;
inline std::size_t receipt_budget(const Outcome& o)noexcept{
    return o.status==Status::offered&&!o.npc_reply.empty()?limit:ordinary_limit;
}
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==17;}
inline Bytes start(std::uint8_t op,const nr::Frame& frame){
    const auto ack=nr::wire::encode(frame);if(ack.size()!=nr::wire::size)return {};
    Bytes out{'O','V',17,op};out.insert(out.end(),ack.begin(),ack.end());return out;
}
inline std::optional<nr::Frame> read(const std::uint8_t* d,std::size_t n,std::uint8_t op){
    if(!prefix(d,n)||n<header||n>limit||d[3]!=op)return {};
    auto frame=nr::wire::decode(d+4,nr::wire::size);
    return frame&&frame->op==nr::Op::acknowledge?frame:std::nullopt;
}
inline void put_text(Bytes& b,const std::string& s){c::put(b,s.size(),1);b.insert(b.end(),s.begin(),s.end());}
inline bool get_text(c::Reader& r,std::string& s,std::size_t max){
    if(!r.n)return false;
    const auto n=r.get(1);if(n>r.n||n>max)return false;
    s.assign(reinterpret_cast<const char*>(r.d),static_cast<std::size_t>(n));r.d+=n;r.n-=n;
    return s.empty()||valid_dialogue_label(s,max);
}
// Only OV17's offered opening needs an extended length. Ordinary
// chosen/member/NPC replies and speech events retain their byte-length
// fields, label limits and 1200-byte packet budget.
inline void put_opening(Bytes& b,const std::string& s){c::put(b,s.size(),2);b.insert(b.end(),s.begin(),s.end());}
inline bool get_opening(c::Reader& r,std::string& s){
    if(r.n<2)return false;
    const auto n=r.get(2);if(n>r.n||n>opening_text_max)return false;
    s.assign(reinterpret_cast<const char*>(r.d),static_cast<std::size_t>(n));r.d+=n;r.n-=n;
    return s.empty()||valid_dialogue_label(s,opening_text_max);
}
inline void put_contact(Bytes& b,const Contact& c0){c::put(b,c0.native_id,2);c::put(b,c0.story,4);c::put(b,c0.agent,8);if(script_only(c0))c::put(b,std::uint8_t(c0.script),1);put_text(b,c0.npc);}
inline bool get_contact(c::Reader& r,Contact& out){
    if(r.n<15)return false;
    out.native_id=std::uint16_t(r.get(2));out.story=std::uint32_t(r.get(4));out.agent=r.get(8);if(out.story==UINT32_MAX){if(!r.n)return false;out.script=script_dialogue::Person(r.get(1));if(!script_dialogue::valid(out.story,out.script))return false;}return get_text(r,out.npc,dialogue_name_max);
}
inline Bytes encode(const Request& r){
    if(!valid(r))return {};
    auto b=start(1,r.ack);if(b.empty())return {};
    c::put(b,std::uint8_t(r.verb),1);c::put(b,r.ordinal,4);c::put(b,r.token,8);c::put(b,r.row,1);return b;
}
inline std::optional<Request> request(const std::uint8_t* d,std::size_t n){
    const auto ack=read(d,n,1);if(!ack||n!=header+14)return {};
    c::Reader r{d+header,n-header};Request f{*ack,Verb(r.get(1)),std::uint32_t(r.get(4)),r.get(8),std::uint8_t(r.get(1))};
    return valid(f)?std::optional<Request>(f):std::nullopt;
}
inline Bytes encode(const Reply& r){
    if(!valid(r))return {};
    auto b=start(r.value.wallet?4:2,r.ack);if(b.empty())return {};
    c::put(b,r.sequence,4);c::put(b,r.request,4);c::put(b,std::uint8_t(r.value.status),1);c::put(b,r.value.token,8);
    put_contact(b,r.value.contact);c::put(b,r.value.options.size(),1);
    for(const auto& l:r.value.options)put_text(b,l);
    put_text(b,r.value.selected);
    if(r.value.status==Status::offered)put_opening(b,r.value.npc_reply);else put_text(b,r.value.npc_reply);
    if(r.value.wallet){c::put(b,r.value.wallet->amount,4);b.push_back(r.value.wallet->paid?1:0);}
    return b.size()<=receipt_budget(r.value)?b:Bytes{};
}
inline std::optional<Reply> reply(const std::uint8_t* d,std::size_t n){
    if(!d||n<4||(d[3]!=2&&d[3]!=4))return {};
    const bool wallet=d[3]==4;const auto ack=read(d,n,wallet?4:2);if(!ack||n-header<17)return {};
    c::Reader r{d+header,n-header};Reply f{*ack,std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}};
    f.value.status=Status(r.get(1));f.value.token=r.get(8);
    if(!get_contact(r,f.value.contact)||!r.n)return {};
    const auto count=r.get(1);if(count>max_options)return {};
    for(std::size_t i=0;i<count;++i){std::string l;if(!get_text(r,l,dialogue_label_max))return {};f.value.options.push_back(std::move(l));}
    if(!get_text(r,f.value.selected,dialogue_label_max))return {};
    if(f.value.status==Status::offered){if(!get_opening(r,f.value.npc_reply))return {};}
    else if(!get_text(r,f.value.npc_reply,dialogue_label_max))return {};
    if(n>receipt_budget(f.value))return {};
    if(wallet){if(r.n!=5)return {};const auto amount=std::uint32_t(r.get(4));const auto paid=r.get(1);
        if(paid>1)return {};f.value.wallet=WalletDelta{amount,paid==1};}
    if(r.n||!valid(f))return {};
    return f;
}
inline Bytes encode(const Event& e){
    if(!valid(e))return {};
    auto b=start(3,e.ack);if(b.empty())return {};
    c::put(b,e.sequence,4);c::put(b,e.speaker,8);c::put(b,e.committed?1:0,1);put_contact(b,e.contact);put_text(b,e.selected);put_text(b,e.npc_reply);
    return b.size()<=ordinary_limit?b:Bytes{};
}
inline std::optional<Event> event(const std::uint8_t* d,std::size_t n){
    if(n>ordinary_limit)return {};
    const auto ack=read(d,n,3);if(!ack||n-header<13)return {};
    c::Reader r{d+header,n-header};Event f{*ack,std::uint32_t(r.get(4)),r.get(8),{},{},{},false};
    const auto committed=r.get(1);if(committed>1)return {};f.committed=committed==1;
    if(!get_contact(r,f.contact)||!get_text(r,f.selected,f.speaker==1?dialogue_observed_text_max:dialogue_label_max)||!get_text(r,f.npc_reply,dialogue_label_max)||r.n||!valid(f))return {};
    return f;
}
}
}
