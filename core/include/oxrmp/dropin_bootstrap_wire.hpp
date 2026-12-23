#pragma once
#include "oxrmp/dropin_bootstrap.hpp"

// Distinct OB v2 envelope. Only a specifically opted-in loopback probe may
// handle this; it cannot downgrade to normal OX gameplay.
// Each message fits one bounded packet. Payloads are restricted to the three
// typed observation classes used by the bootstrap, never file blobs or commands.
namespace oxrmp::bootstrap::wire {
using Frame=std::variant<Offer,Piece,Ack,Admit>;
constexpr std::size_t limit=max_packet+38;
constexpr std::uint8_t version=2;
namespace codec {
inline bool token_ok(const Token& t){return t.session&&t.epoch&&t.peer>=2&&t.serial;}
inline bool offer_ok(const Offer& o){return valid(o.basis)&&token_ok(o.token)&&o.campaign!=party_profile::Guid{}&&o.base.epoch==o.token.epoch&&valid_base(o.target,o.base)&&
    o.agents<=max_campaign_agents&&o.quests<=max_campaign_quests&&o.checksum;}
inline void put(Bytes& b,std::uint64_t v,unsigned n){while(n--){b.push_back(static_cast<std::uint8_t>(v));v>>=8;}}
inline void put_token(Bytes& b,const Token& t){for(auto x:{t.session,t.epoch,t.peer,t.serial})put(b,x,8);}
inline bool put_offer(Bytes& b,const Offer& o){
    if(!offer_ok(o))return false;
    Message msg{Kind::hello};msg.profile=o.target;auto profile=oxrmp::encode(msg);if(profile.empty())return false;
    put_token(b,o.token);put(b,o.base.level,8);put(b,o.base.receipt,8);put(b,o.base.byte_count,8);
    put(b,o.base.generation,4);put(b,o.agents,2);put(b,o.quests,2);put(b,o.checksum,8);for(auto word:o.campaign)put(b,word,8);put(b,static_cast<std::uint8_t>(o.basis),1);b.insert(b.end(),profile.begin(),profile.end());return true;
}
inline Bytes encoded_row(const Row& r){
    if(auto e=std::get_if<EnvironmentState>(&r)){Message m{Kind::environment,1};m.environment=*e;return oxrmp::encode(m);}
    if(auto a=std::get_if<AgentState>(&r)){Message m{Kind::agent_batch,1};m.agents={*a};return oxrmp::encode(m);}
    Message m{Kind::quest_batch,1};m.quests={std::get<QuestState>(r)};return oxrmp::encode(m);
}
struct Reader {
    const std::uint8_t* d;std::size_t n;
    // Every fixed-size call site first checks the complete fixed field block.
    std::uint64_t get(unsigned count){std::uint64_t v=0;for(unsigned i=0;i<count;++i)v|=std::uint64_t(*d++)<<(8*i);n-=count;return v;}
    Token token(){return {get(8),get(8),get(8),get(8)};}
    bool offer(Offer& out){
        if(n<93)return false; // token + base fields/counts/checksum + inner magic/type
        out.token=token();out.base={out.token.epoch,get(8),get(8),get(8),static_cast<std::uint32_t>(get(4))};
        out.agents=static_cast<std::uint16_t>(get(2));out.quests=static_cast<std::uint16_t>(get(2));out.checksum=get(8);for(auto& word:out.campaign)word=get(8);out.basis=static_cast<Basis>(get(1));
        if(d[3]!=static_cast<unsigned>(Kind::hello))return false;
        auto inner=oxrmp::decode(d,n);if(!inner||inner->kind!=Kind::hello)return false;
        out.target=std::move(inner->profile);return offer_ok(out);
    }
};
}
inline Bytes pack(const Frame& f){
    Bytes b{'O','B',version,static_cast<std::uint8_t>(1+f.index())};
    if(auto o=std::get_if<Offer>(&f)){if(!codec::put_offer(b,*o))return {};}
    else if(auto p=std::get_if<Piece>(&f)){
        if(!codec::token_ok(p->token)||p->index>=1+max_campaign_agents+max_campaign_quests)return {};
        auto bytes=codec::encoded_row(p->row);if(bytes.empty()||bytes.size()>max_packet)return {};
        codec::put_token(b,p->token);codec::put(b,p->index,2);b.insert(b.end(),bytes.begin(),bytes.end());
    }else if(auto a=std::get_if<Ack>(&f)){
        if(!a->checksum)return {};
        codec::put(b,a->checksum,8);if(!codec::put_offer(b,a->offer))return {};
    }else{
        const auto& t=std::get<Admit>(f).token;if(!codec::token_ok(t))return {};codec::put_token(b,t);
    }
    return b.size()<=limit?b:Bytes{};
}
inline std::optional<Frame> unpack(const std::uint8_t* d,std::size_t n){
    if(!d||n<4||n>limit||d[0]!='O'||d[1]!='B'||d[2]!=version)return {};
    codec::Reader r{d+4,n-4};
    if(d[3]==1){Offer o;if(r.offer(o))return o;}
    else if(d[3]==2){
        if(r.n<38)return {};
        const auto t=r.token();const auto i=static_cast<std::uint16_t>(r.get(2));
        if(!codec::token_ok(t)||i>=1+max_campaign_agents+max_campaign_quests)return {};
        if(r.d[3]!=static_cast<unsigned>(Kind::environment)&&r.d[3]!=static_cast<unsigned>(Kind::agent_batch)&&
           r.d[3]!=static_cast<unsigned>(Kind::quest_batch))return {};
        auto m=oxrmp::decode(r.d,r.n);if(!m||m->id!=1)return {};
        if(m->kind==Kind::environment)return Piece{t,i,std::move(m->environment)};
        if(m->kind==Kind::agent_batch&&m->agents.size()==1)return Piece{t,i,std::move(m->agents.front())};
        if(m->kind==Kind::quest_batch&&m->quests.size()==1)return Piece{t,i,std::move(m->quests.front())};
    }else if(d[3]==3){
        if(r.n<8)return {};
        const auto sum=r.get(8);Offer o;if(sum&&r.offer(o))return Ack{o,sum};
    }else if(d[3]==4&&r.n==32){
        const auto t=r.token();if(codec::token_ok(t))return Admit{t};
    }
    return {};
}

// Probe-only frames (not coordinator ACK/Admit). One closed typed profile
// request; host-originated revoke/keepalive only identify an existing ticket.
enum class Control:std::uint8_t { revoke=6 };
enum class Query:std::uint8_t { challenge=8,response=9 };
inline bool header(const std::uint8_t* d,std::size_t n,std::uint8_t tag){
    return d&&n>=4&&n<=limit&&d[0]=='O'&&d[1]=='B'&&d[2]==version&&d[3]==tag;
}
inline Bytes request(const Profile& profile){
    if(!campaign_profile(profile))return {};
    Message m{Kind::hello};m.profile=profile;auto inner=oxrmp::encode(m);if(inner.empty())return {};
    Bytes out{'O','B',version,5};out.insert(out.end(),inner.begin(),inner.end());return out;
}
inline std::optional<Profile> requested(const std::uint8_t* d,std::size_t n){
    if(!header(d,n,5)||n<8||d[7]!=static_cast<unsigned>(Kind::hello))return {};
    auto m=oxrmp::decode(d+4,n-4);if(!m||m->kind!=Kind::hello||!campaign_profile(m->profile))return {};
    return m->profile;
}
inline Bytes control(Control c,const Token& t){
    if(!codec::token_ok(t))return {};
    Bytes b{'O','B',version,static_cast<std::uint8_t>(c)};codec::put_token(b,t);return b;
}
inline std::optional<Token> controlled(const std::uint8_t* d,std::size_t n,Control c){
    if(n!=36||!header(d,n,static_cast<std::uint8_t>(c)))return {};
    codec::Reader r{d+4,n-4};auto t=r.token();return codec::token_ok(t)?std::optional<Token>(t):std::nullopt;
}
inline Bytes query(Query c,const Token& t,std::uint32_t serial){
    if(!codec::token_ok(t)||!serial)return {};
    Bytes b{'O','B',version,static_cast<std::uint8_t>(c)};codec::put_token(b,t);codec::put(b,serial,4);return b;
}
inline std::optional<std::pair<Token,std::uint32_t>> queried(const std::uint8_t* d,std::size_t n,Query c){
    if(n!=40||!header(d,n,static_cast<std::uint8_t>(c)))return {};
    codec::Reader r{d+4,n-4};auto t=r.token();auto s=static_cast<std::uint32_t>(r.get(4));
    if(!codec::token_ok(t)||!s)return {};
    return std::make_pair(t,s);
}
}
