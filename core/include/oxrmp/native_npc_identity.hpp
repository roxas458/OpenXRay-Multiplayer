#pragma once
#include "oxrmp/native_guest_game.hpp"
#include <bitset>
#include <chrono>
#include <algorithm>
#include <memory>
#include <vector>
#include <charconv>
#include <map>
#include <set>
#include <string_view>
#include "oxrmp/equipment.hpp"

namespace oxrmp::native_npc_identity {
// OV3: optional, explicitly subscribed native guest name catalogue. It is
// NOT a stock object/AI, actor admission, name command, or new NPS capability.
constexpr std::size_t max_rows=64,page_size=10,name_limit=64;
struct Row {
    std::uint64_t id{},model{},section{};AgentKind kind{};std::uint32_t story{};std::string name;std::uint64_t community{}; // actual native stock faction, optional and checkpoint-only
    bool operator==(const Row& x)const{return std::tie(id,model,section,kind,story,name,community)==std::tie(x.id,x.model,x.section,x.kind,x.story,x.name,x.community);}
};
using Rows=std::vector<Row>;
// Native owner-only metadata map, captured alongside the same visible
// incarnation/model census. Does not extend public campaign or OY rows.
using Communities=std::map<std::uint64_t,std::uint64_t>;
struct CommunityEntry {std::string id;std::uint64_t token{};};
using CommunityCatalogue=std::vector<CommunityEntry>;
// CIni_IdToIndex loads the installed [game_relations] communities as
// ordered (ID, numeric team) pairs. Do not initialize a stock game registry
// in a detached guest just to resolve an observational label. Reject
// malformed, duplicate/colliding names, or an incomplete catalogue.
inline std::optional<CommunityCatalogue> parse_communities(std::string_view text){
    if(text.empty()||text.size()>4096)return {};
    const auto trim=[](std::string_view value){
        const auto first=value.find_first_not_of(" \t\r\n");
        return first==value.npos?std::string_view{}:value.substr(first,value.find_last_not_of(" \t\r\n")-first+1);
    };
    CommunityCatalogue result;std::set<std::uint64_t> seen;
    for(;;){
        const auto sep=text.find(',');if(sep==text.npos||result.size()>=256)return {};
        const auto id=trim(text.substr(0,sep));text.remove_prefix(sep+1);
        if(id.empty()||id.size()>63)return {};
        for(const char c:id)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'))return {};
        const auto end=text.find(',');const auto team=trim(text.substr(0,end));unsigned number{};
        if(team.empty())return {};
        const auto parsed=std::from_chars(team.data(),team.data()+team.size(),number);
        const auto token=section_id(id);
        if(parsed.ec!=std::errc{}||parsed.ptr!=team.data()+team.size()||number>255||!token||!seen.insert(token).second)return {};
        result.push_back({std::string(id),token});
        if(end==text.npos)return result;
        text.remove_prefix(end+1);
    }
}

// Compare a frozen near-set against actual full host metadata, not against
// another camera-relative selection. Losing relevance cannot cancel a page;
// losing exact native identity (including its changed name/model) can.
inline bool still_exact(const Rows& pending,const Rows& actual){
    for(const auto& row:pending){
        const auto it=std::lower_bound(actual.begin(),actual.end(),row.id,[](const auto& a,std::uint64_t id){return a.id<id;});
        if(it==actual.end()||!(*it==row))return false;
    }
    return true;
}
inline bool can_pulse(std::uint32_t sequence,std::uint32_t last_complete)noexcept{
    return sequence&&sequence==last_complete;
}

inline bool valid(const Row& r){
    if(r.community&&r.kind!=AgentKind::stalker)return false;
    return r.id&&r.model&&r.section&&(r.kind==AgentKind::stalker||r.kind==AgentKind::mutant)&&
        (r.name.empty()||(valid_dialogue_label(r.name,name_limit)&&r.name.find("%c[")==std::string::npos));
}
struct Scope{bootstrap::Token token;std::uint64_t grant{};std::uint32_t world{},actor_sequence{};native_guest_actor::GameIdentity identity;};
inline bool valid(const Scope& s){return bootstrap::wire::codec::token_ok(s.token)&&s.grant&&(s.world&1u)&&s.actor_sequence&&native_guest_actor::valid(s.identity);}
inline bool same_owner(const Scope& a,const Scope& b){return a.token==b.token&&a.grant==b.grant&&a.world==b.world&&a.identity==b.identity;}
inline bool matches(const native_guest_actor::View& own,const Scope& s){
    return valid(s)&&own.offer==s.token&&own.grant==s.grant&&own.world==s.world&&s.actor_sequence<=own.sequence&&native_guest_actor::game_identity(own)==s.identity;
}
enum class Op:std::uint8_t{subscribe=1,snapshot=2,pulse=3,withdraw=4,snapshot_community=5}; // only inside authenticated OD detail, never a legacy OV3 response
struct Page{Op op;Scope scope;std::uint32_t sequence{};std::uint16_t size{},offset{};Rows rows;};
inline bool shape(const Page& p){
    if(!valid(p.scope))return false;
    if(p.op==Op::subscribe)return !p.sequence&&!p.size&&!p.offset&&p.rows.empty();
    if(p.op==Op::pulse||p.op==Op::withdraw)return p.sequence&&!p.size&&!p.offset&&p.rows.empty();
    return (p.op==Op::snapshot||p.op==Op::snapshot_community)&&p.sequence&&p.size<=max_rows&&p.offset%page_size==0&&
        (p.size?p.offset<p.size:p.offset==0)&&p.rows.size()==std::min<std::size_t>(page_size,p.size-p.offset);
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=90,row_fixed=30,community_row_fixed=38,limit=header+page_size*(community_row_fixed+name_limit);
static_assert(limit<=1200,"Both legacy and authenticated native identity pages stay bounded");
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==3;}
inline Bytes encode(const Page& p){
    if(!shape(p))return {};
    const auto& s=p.scope;Bytes b{'O','V',3,std::uint8_t(p.op)};c::put_token(b,s.token);c::put(b,s.grant,8);c::put(b,s.world,4);c::put(b,s.actor_sequence,4);c::put(b,p.sequence,4);
    c::put(b,s.identity.id,2);c::put(b,s.identity.native_client,4);c::put(b,s.identity.birth,8);for(auto x:s.identity.member)c::put(b,x,8);
    c::put(b,p.size,2);c::put(b,p.offset,2);
    for(const auto& r:p.rows){if(!valid(r)||(p.op==Op::snapshot&&r.community))return {};c::put(b,r.id,8);c::put(b,r.model,8);c::put(b,r.section,8);c::put(b,std::uint8_t(r.kind),1);
        c::put(b,r.story,4);if(p.op==Op::snapshot_community)c::put(b,r.community,8);c::put(b,r.name.size(),1);b.insert(b.end(),r.name.begin(),r.name.end());}
    return b.size()<=limit?std::move(b):Bytes{};
}
inline std::optional<Page> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>limit||d[3]<1||d[3]>5)return {};
    c::Reader r{d+4,n-4};Page p{Op(d[3]),{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}},std::uint32_t(r.get(4)),0,0,{}};
    auto& i=p.scope.identity;i.id=std::uint16_t(r.get(2));i.native_client=std::uint32_t(r.get(4));i.birth=r.get(8);for(auto& x:i.member)x=r.get(8);
    p.size=std::uint16_t(r.get(2));p.offset=std::uint16_t(r.get(2));
    while(r.n){
        if(r.n<(p.op==Op::snapshot_community?community_row_fixed:row_fixed)||p.rows.size()>=page_size)return {};
        Row x{r.get(8),r.get(8),r.get(8),AgentKind(r.get(1)),std::uint32_t(r.get(4)),{}};
        if(p.op==Op::snapshot_community)x.community=r.get(8);
        const auto size=r.get(1);if(size>name_limit||r.n<size)return {};
        x.name.assign(reinterpret_cast<const char*>(r.d),std::size_t(size));r.d+=size;r.n-=size;
        if(!valid(x))return {};
        p.rows.push_back(std::move(x));
    }
    return shape(p)?std::optional<Page>(std::move(p)):std::nullopt;
}
}
struct Image{Scope scope;std::uint32_t sequence{};Rows rows;};
using View=std::shared_ptr<const Image>;
inline const Row* match(const View& view,std::uint64_t incarnation,std::uint64_t model){
    if(!view||!incarnation||!model)return nullptr;
    const auto i=std::lower_bound(view->rows.begin(),view->rows.end(),incarnation,[](const Row& r,std::uint64_t id){return r.id<id;});
    return i!=view->rows.end()&&i->id==incarnation&&i->model==model?&*i:nullptr;
}
class Mirror final{
    using Clock=std::chrono::steady_clock;
    Clock::time_point started_{},received_{};
    std::optional<Scope> scope_;Rows work_;std::bitset<max_campaign_agents> used_;std::array<std::uint64_t,max_campaign_agents> highest_{},pending_highest_{};std::uint16_t size_{};std::uint32_t sequence_{};bool retired_=false,seen_=false,discarded_=false;View view_;
    void discard_generation(const Page& p,Clock::time_point now){
        if(p.sequence>sequence_){scope_=p.scope;sequence_=p.sequence;size_=p.size;started_=now;}
        work_.clear();view_.reset();discarded_=true;
    }
public:
    bool apply(const native_guest_actor::View& own,const Page& p,Clock::time_point now=Clock::now()){
        if(retired_||!shape(p)||p.op==Op::subscribe||p.op==Op::snapshot_community||!matches(own,p.scope)||
           (scope_&&(!same_owner(*scope_,p.scope)||now<started_||now<received_)))return false;
        // A discarded exact generation is permanently invisible; trailing
        // pages for it or an already completed generation are harmless
        // and cannot renew its age (even after a pulse advanced the scope).
        if((discarded_||view_)&&p.op==Op::snapshot&&p.offset&&p.sequence==sequence_)return true;
        if(scope_&&p.scope.actor_sequence<scope_->actor_sequence)return false;
        if(p.op==Op::pulse){
            // Same complete image, new verified native actor observation. An
            // old/repeated pulse or a pulse during an incomplete image cannot
            // extend label lifetime or cause a full-page HUD flicker.
            if(p.sequence<sequence_||(p.sequence==sequence_&&scope_&&p.scope.actor_sequence<=scope_->actor_sequence))return false;
            // The host can only pulse a completed catalogue. Its newer
            // exact pulse proves a locally skipped generation needs repair,
            // not that the missing or incomplete image is current.
            if(!view_||!scope_||discarded_||p.sequence!=sequence_){discard_generation(p,now);return false;}
            scope_=p.scope;received_=now;seen_=true;return true;
        }
        if(p.op==Op::withdraw){if(p.sequence<=sequence_)return false;sequence_=p.sequence;scope_=p.scope;view_.reset();work_.clear();retired_=true;seen_=true;discarded_=false;return true;}
        // Validate full page before changing staged/live state. Only complete
        // image is ever exposed; a new generation fences the previous labels.
        const bool begin=p.offset==0;
        if(begin){if(p.sequence<=sequence_)return false;}
        else{
            if(p.sequence>sequence_){discard_generation(p,now);return true;} // locally skipped first page
            if(p.sequence!=sequence_||p.size!=size_||!scope_||p.scope.actor_sequence!=scope_->actor_sequence)return false;
            if(work_.size()!=p.offset||now-started_>=std::chrono::milliseconds(1800)){
                discard_generation(p,now);return true; // locally skipped middle page / expired assembly
            }
        }
        auto used=begin?std::bitset<max_campaign_agents>{}:used_;auto previous=begin||work_.empty()?std::uint64_t{}:work_.back().id;
        auto highest=begin?highest_:pending_highest_;
        for(const auto& row:p.rows){if(!valid(row)||row.id<=previous)return false;const auto slot=campaign_agent_slot(row.id);
            if(used.test(slot)||row.id<highest[slot])return false;
            previous=row.id;used.set(slot);highest[slot]=row.id;
        }
        if(begin){scope_=p.scope;sequence_=p.sequence;size_=p.size;work_.clear();view_.reset();started_=now;discarded_=false;}
        scope_=p.scope;used_=used;pending_highest_=highest;work_.insert(work_.end(),p.rows.begin(),p.rows.end());
        if(work_.size()==size_){view_=std::make_shared<const Image>(Image{*scope_,sequence_,std::move(work_)});highest_=pending_highest_;received_=started_;seen_=seen_||now-started_<std::chrono::milliseconds(1800);}
        return true;
    }
    std::uint32_t sequence()const noexcept{return sequence_;}
    bool seen()const noexcept{return seen_;}
    bool needs_repair()const noexcept{return discarded_&&!retired_;}
    bool retired()const noexcept{return retired_;}
    const View& view()const noexcept{return view_;}
    View fresh(Clock::time_point now)const{
        return view_&&now>=received_&&now-received_<std::chrono::milliseconds(1800)?view_:View{};
    }
};
}
