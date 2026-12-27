#pragma once
#include "oxrmp/checkpoint_transfer.hpp"
#include "oxrmp/native_guest_dialogue.hpp"
#include <chrono>

namespace oxrmp::remote_dialogue_watch {
// OW1 is presentation-only: the guest asks to watch/leave its nearest
// current conversation. No inbound leader, NPC, row, text or dialogue action.
namespace nd=native_guest_dialogue;namespace nr=native_guest_role;
using Digest=checkpoint_transfer::Digest;
constexpr auto view_ttl=std::chrono::milliseconds(1600);
constexpr std::size_t per_page=24;
struct Conversation {
    std::uint64_t leader{},agent{},visit{},edition{};std::string name,npc,selected,reply;
    std::vector<std::string> options;
    bool operator==(const Conversation& b)const{return std::tie(leader,agent,visit,edition,name,npc,selected,reply,options)==
        std::tie(b.leader,b.agent,b.visit,b.edition,b.name,b.npc,b.selected,b.reply,b.options);}
};
inline bool label(const std::string& value,std::size_t limit){return valid_dialogue_label(value,limit)&&value.find("%c[")==std::string::npos;}
inline bool valid(const Conversation& x){
    if(!x.leader||!x.agent||!x.visit||!x.edition||!label(x.name,dialogue_name_max)||!label(x.npc,dialogue_name_max)||
       (!x.selected.empty()&&!label(x.selected,dialogue_observed_text_max))||(!x.reply.empty()&&!label(x.reply,dialogue_label_max))||
       x.options.empty()||x.options.size()>dialogue_options_max)return false;
    return std::all_of(x.options.begin(),x.options.end(),[](const auto& option){return label(option,dialogue_label_max);});
}
struct Key{std::uint64_t leader{},agent{},visit{};bool matches(const Conversation& x)const{return leader==x.leader&&agent==x.agent&&visit==x.visit;}};
inline bool nearby(const std::array<std::int32_t,3>& a,const std::array<std::int32_t,3>& b) noexcept{
    // Canonical native foot points in centimeters. Never a peer pose claim.
    std::int64_t sq=0;for(unsigned i=0;i<3;++i){const auto d=std::int64_t(a[i])-b[i];if(d<-400||d>400)return false;sq+=d*d;}
    return sq<=400*400;
}
enum class Op:std::uint8_t {join=1,leave,withdraw,page};
struct Frame {
    Op op;bootstrap::Token checkpoint,native;std::uint64_t request{},serial{},basis{},publication{};nr::Frame ack;
    std::uint8_t total{},offset{};Conversation value;Digest tag{};
};
inline bool host_to_guest(Op o){return o==Op::withdraw||o==Op::page;}
inline bool empty(const Conversation& v){return !v.leader&&!v.agent&&!v.visit&&!v.edition&&v.name.empty()&&v.npc.empty()&&v.selected.empty()&&v.reply.empty()&&v.options.empty();}
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.checkpoint)||!bootstrap::wire::codec::token_ok(f.native)||f.checkpoint==f.native||
       !f.request||!f.serial||!nr::valid(f.ack)||f.ack.op!=nr::Op::acknowledge||!(f.ack.scope.token==f.native))return false;
    if(f.op==Op::join||f.op==Op::leave)return !f.basis&&!f.publication&&!f.total&&!f.offset&&empty(f.value);
    if(f.op==Op::withdraw)return f.basis&&!f.publication&&!f.total&&!f.offset&&empty(f.value);
    return f.op==Op::page&&f.basis&&f.publication&&f.publication<=f.serial&&f.total&&f.total<=dialogue_options_max&&
        f.offset<f.total&&f.offset%per_page==0&&f.value.leader!=f.native.peer&&valid(f.value)&&
        f.value.options.size()==std::min(per_page,std::size_t(f.total-f.offset));
}
inline Frame page(Frame f,const Conversation& v,std::size_t offset,std::uint64_t publication){
    f.op=Op::page;if(!valid(v)||offset>=v.options.size()||offset%per_page||!publication||publication>f.serial)return f;
    f.total=std::uint8_t(v.options.size());f.offset=std::uint8_t(offset);f.publication=publication;f.value=v;
    f.value.options.assign(v.options.begin()+offset,v.options.begin()+std::min(v.options.size(),offset+per_page));return f;
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+64+32+nr::wire::size+2,limit=header+32+2*(dialogue_name_max+1)+dialogue_observed_text_max+1+dialogue_label_max+1+per_page*(dialogue_label_max+1)+32;
static_assert(limit<=checkpoint_transfer::packet_limit);
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='W'&&d[2]==1;}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','W',1,std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put_token(b,f.native);
    for(auto x:{f.request,f.serial,f.basis,f.publication})c::put(b,x,8);
    const auto ack=nr::wire::encode(f.ack);if(ack.size()!=nr::wire::size)return {};
    b.insert(b.end(),ack.begin(),ack.end());b.push_back(f.total);b.push_back(f.offset);
    if(f.op==Op::page){const auto& v=f.value;for(auto x:{v.leader,v.agent,v.visit,v.edition})c::put(b,x,8);
        for(const auto* s:{&v.name,&v.npc,&v.selected,&v.reply})nd::wire::put_text(b,*s);
        for(const auto& option:v.options)nd::wire::put_text(b,option);}
    return b.size()+32<=limit?std::move(b):Bytes{};
}
inline Bytes encode(const Frame& f){auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header+32||n>limit||d[3]<1||d[3]>4)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),r.token(),r.token(),r.get(8),r.get(8),r.get(8),r.get(8)};
    const auto ack=nr::wire::decode(r.d,nr::wire::size);if(!ack)return {};f.ack=*ack;r.d+=nr::wire::size;r.n-=nr::wire::size;
    f.total=std::uint8_t(r.get(1));f.offset=std::uint8_t(r.get(1));r.n-=32;
    if(f.op==Op::page){if(r.n<32||!f.total||f.total>dialogue_options_max||f.offset>=f.total||f.offset%per_page)return {};
        auto& v=f.value;v.leader=r.get(8);v.agent=r.get(8);v.visit=r.get(8);v.edition=r.get(8);
        if(!nd::wire::get_text(r,v.name,dialogue_name_max)||!nd::wire::get_text(r,v.npc,dialogue_name_max)||
           !nd::wire::get_text(r,v.selected,dialogue_observed_text_max)||!nd::wire::get_text(r,v.reply,dialogue_label_max))return {};
        const auto count=std::min(per_page,std::size_t(f.total-f.offset));for(std::size_t i=0;i<count;++i){std::string option;
            if(!nd::wire::get_text(r,option,dialogue_label_max))return {};v.options.push_back(std::move(option));}}
    if(r.n)return {};std::copy(r.d,r.d+32,f.tag.begin());if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};
    return f;
}
}
class Mirror {
    using Clock=std::chrono::steady_clock;
    std::optional<Conversation> partial_,current_;std::uint64_t publication_{};std::uint8_t total_{};
    Clock::time_point started_{},received_{};
    static bool metadata(const Conversation& a,const Conversation& b){return std::tie(a.leader,a.agent,a.visit,a.edition,a.name,a.npc,a.selected,a.reply)==
        std::tie(b.leader,b.agent,b.visit,b.edition,b.name,b.npc,b.selected,b.reply);}
public:
    void clear(){partial_.reset();current_.reset();publication_=0;total_=0;started_={};received_={};}
    bool apply(const Frame& f,Clock::time_point now){
        if(!valid(f)||!host_to_guest(f.op))return false;
        if(f.op==Op::withdraw){clear();return true;}
        if(!f.offset){
            // Every new edition abandons obsolete/incomplete rows atomically.
            if(f.publication!=f.serial)return false;
            partial_=f.value;current_.reset();publication_=f.publication;total_=f.total;started_=now;
        }else{
            if(!partial_||f.publication!=publication_||f.total!=total_||f.offset!=partial_->options.size()||!metadata(*partial_,f.value))return false;
            partial_->options.insert(partial_->options.end(),f.value.options.begin(),f.value.options.end());
        }
        if(partial_->options.size()==total_){
            if(!valid(*partial_))return false;
            if(now>=started_&&now-started_<view_ttl){current_=std::move(partial_);received_=now;}partial_.reset();
        }
        return true;
    }
    std::optional<Conversation> fresh(Clock::time_point now)const{
        return current_&&now>=received_&&now-received_<view_ttl?current_:std::nullopt;
    }
};
}
