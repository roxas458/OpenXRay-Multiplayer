#pragma once
#include "oxrmp/native_npc_identity.hpp"
#include <chrono>

namespace oxrmp::native_agent_roster {
// OV18 is the exact current complete host ONLINE census, including the last
// retired incarnation of each used campaign slot. No native object IDs,
// renderer distance cutoff, independent AI state, or mutation commands.
using Scope=native_npc_identity::Scope;
using Rows=std::vector<std::pair<std::uint64_t,AgentLife>>;
using Clock=std::chrono::steady_clock;
constexpr std::uint16_t source_ttl_ms=600,ttl_ms=1800;
inline bool valid(const Rows& rows){
    if(rows.size()>max_campaign_agents)return false;
    std::bitset<max_campaign_agents> used;std::uint64_t last=0;
    for(const auto& row:rows){
        if(!packed_agent_life::encode(row)||row.first<=last||used.test(campaign_agent_slot(row.first))||
           (row.second!=AgentLife::alive&&row.second!=AgentLife::dead&&row.second!=AgentLife::retired))return false;
        used.set(campaign_agent_slot(row.first));last=row.first;
    }
    return true;
}
inline std::optional<Rows> canonical(const std::map<std::uint64_t,AgentState>& state,std::uint64_t level){
    Rows rows;rows.reserve(state.size());
    for(const auto& entry:state){
        if(entry.first!=entry.second.id||entry.second.level!=level||!valid_agent(entry.second))return {};
        rows.emplace_back(entry.first,entry.second.life);
    }
    if(!level||!valid(rows))return {};
    return rows;
}
inline bool exact(const Rows& rows,const std::map<std::uint64_t,AgentState>& state,std::uint64_t level){
    if(!level||rows.size()!=state.size())return false;
    std::size_t n=0;
    for(const auto& entry:state){
        if(entry.first!=entry.second.id||entry.second.level!=level||rows[n].first!=entry.first||
           rows[n].second!=entry.second.life)return false;
        ++n;
    }
    return true;
}
enum class Op:std::uint8_t {subscribe=1,snapshot=2};
struct Frame{
    Op op;Scope scope;std::uint32_t sequence{};std::uint64_t level{};
    std::uint16_t source_age_ms{};bool complete{};Rows rows;
};
inline bool valid(const Frame& f){
    if(!native_npc_identity::valid(f.scope)||!f.level)return false;
    if(f.op==Op::subscribe)return !f.sequence&&!f.source_age_ms&&!f.complete&&f.rows.empty();
    return f.op==Op::snapshot&&f.sequence&&f.source_age_ms<source_ttl_ms&&
        (f.complete?valid(f.rows):(!f.source_age_ms&&f.rows.empty()));
}
namespace wire{
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=99,width=packed_agent_life::width,limit=header+max_campaign_agents*width;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==18;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    const auto& s=f.scope;Bytes b{'O','V',18,std::uint8_t(f.op)};c::put_token(b,s.token);
    c::put(b,s.grant,8);c::put(b,s.world,4);c::put(b,s.actor_sequence,4);c::put(b,f.sequence,4);
    c::put(b,s.identity.id,2);c::put(b,s.identity.native_client,4);c::put(b,s.identity.birth,8);
    for(auto x:s.identity.member)c::put(b,x,8);
    c::put(b,f.level,8);c::put(b,f.source_age_ms,2);c::put(b,f.complete?1u:0u,1);c::put(b,f.rows.size(),2);
    for(const auto& row:f.rows)c::put(b,*packed_agent_life::encode(row),width);
    return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>limit||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}},std::uint32_t(r.get(4)),0,0,false,{}};
    auto& i=f.scope.identity;i.id=std::uint16_t(r.get(2));i.native_client=std::uint32_t(r.get(4));i.birth=r.get(8);
    for(auto& x:i.member)x=r.get(8);
    f.level=r.get(8);f.source_age_ms=std::uint16_t(r.get(2));const auto complete=r.get(1);const auto count=r.get(2);
    if(complete>1||count>max_campaign_agents||r.n!=count*width)return {};
    f.complete=complete!=0;
    for(std::size_t j=0;j<count;++j){const auto row=packed_agent_life::decode(std::uint32_t(r.get(width)));if(!row)return {};f.rows.push_back(*row);}
    return !r.n&&valid(f)?std::optional<Frame>(std::move(f)):std::nullopt;
}
// Alternate, strictly smaller encoding ONLY inside signed checkpoint OY4.
// Preserve the exact ordinary OV18 header/identity and every life row.
// A positive gap between canonical sorted tokens plus its two life bits
// typically fits one byte in a dense online census. Never truncate tokens,
// omit retired slots or choose a partial roster to fit an MTU.
inline void put_gap(Bytes& b,std::uint32_t gap){
    while(gap>=128){b.push_back(std::uint8_t((gap&127u)|128u));gap>>=7;}
    b.push_back(std::uint8_t(gap));
}
inline std::optional<std::uint32_t> get_gap(c::Reader& r){
    std::uint32_t value=0;
    for(unsigned i=0;i<5;++i){
        if(!r.n)return {};
        const auto byte=std::uint8_t(r.get(1));
        if(i==4&&(byte&0xf0u))return {}; // no continuation or overflow past 32 bits
        value|=std::uint32_t(byte&127u)<<(7*i);
        if(!(byte&128u)){
            if(i&&!(byte&127u))return {}; // shortest representation only
            return value;
        }
    }
    return {};
}
inline Bytes encode_compact(const Frame& f){
    if(f.op!=Op::snapshot||!f.complete||f.rows.empty()||!valid(f))return {};
    auto b=encode(f);if(b.size()!=header+f.rows.size()*width)return {};
    const auto fixed=b.size();b.resize(header);std::uint64_t previous=0;
    for(const auto& row:f.rows){
        const auto delta=row.first-previous;
        put_gap(b,std::uint32_t((delta<<2)|std::uint32_t(row.second)));
        previous=row.first;
        // Final compact image plus its OY4 host field flag must be smaller
        // than ordinary OV18. Future rows cannot reduce this byte count.
        if(b.size()+1>=fixed)return {};
    }
    return b;
}
inline std::optional<Frame> decode_compact(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<=header||n>=limit||d[3]!=std::uint8_t(Op::snapshot))return {};
    c::Reader count_field{d+header-2,2};const auto count=count_field.get(2);
    if(!count||count>max_campaign_agents||n<header+count||n+1>=header+count*width)return {};
    // Expand only this bounded typed format into the unchanged ordinary
    // canonical validator. It verifies all source fields, life and slot
    // uniqueness; no generic compressed blob or external decompressor.
    c::Reader gaps{d+header,n-header};Bytes ordinary(d,d+header);
    ordinary.reserve(header+std::size_t(count)*width);
    std::uint64_t previous=0;
    for(std::size_t i=0;i<count;++i){
        const auto value=get_gap(gaps);if(!value)return {};
        const auto delta=std::uint64_t(*value>>2);
        if(!delta||delta>max_campaign_agent_token-previous)return {};
        const packed_agent_life::Row row{previous+delta,AgentLife(*value&3u)};
        const auto exact_row=packed_agent_life::encode(row);if(!exact_row)return {};
        c::put(ordinary,*exact_row,width);previous=row.first;
    }
    if(gaps.n)return {};
    auto frame=decode(ordinary.data(),ordinary.size());
    if(!frame||!frame->complete)return {};
    return frame;
}
}
using View=std::shared_ptr<const Frame>;
inline std::optional<AgentLife> life(const View& view,std::uint64_t id){
    if(!view||!view->complete||!id)return {};
    const auto i=std::lower_bound(view->rows.begin(),view->rows.end(),id,[](const auto& row,std::uint64_t key){return row.first<key;});
    return i!=view->rows.end()&&i->first==id?std::optional<AgentLife>{i->second}:std::nullopt;
}
class Mirror final{
    using Slot=std::pair<std::uint64_t,AgentLife>;
    std::array<Slot,max_campaign_agents> slots_{};
    View frame_;Clock::time_point received_{};
public:
    bool seen()const noexcept{return bool(frame_);}
    std::uint32_t sequence()const noexcept{return frame_?frame_->sequence:0;}
    bool apply(const native_guest_actor::View& own,std::uint64_t level,const Frame& f,Clock::time_point now){
        if(!valid(f)||f.op!=Op::snapshot||f.level!=level||f.sequence<=sequence()||
           !native_npc_identity::matches(own,f.scope)||
           (frame_&&(!native_npc_identity::same_owner(frame_->scope,f.scope)||f.scope.actor_sequence<frame_->scope.actor_sequence||now<received_)))return false;
        auto next=slots_;
        if(f.complete){
            std::bitset<max_campaign_agents> seen;
            for(const auto& row:f.rows){
                const auto k=campaign_agent_slot(row.first);const auto& old=slots_[k];
                if(row.first<old.first||(row.first==old.first&&row.second<old.second))return false;
                next[k]=row;seen.set(k);
            }
            // Every used slot has a retained last incarnation. A complete
            // census cannot omit it or forget a terminal life transition.
            for(std::size_t k=0;k<slots_.size();++k)if(slots_[k].first&&!seen.test(k))return false;
        }
        // Incomplete source hides the roster, but does not erase its
        // incarnation/life high-water fence or infer that every NPC died.
        slots_=next;frame_=std::make_shared<const Frame>(f);received_=now;return true;
    }
    View fresh(Clock::time_point now)const{
        return frame_&&now>=received_&&now-received_+std::chrono::milliseconds(frame_->source_age_ms)<
            std::chrono::milliseconds(ttl_ms)?frame_:View{};
    }
};
}
