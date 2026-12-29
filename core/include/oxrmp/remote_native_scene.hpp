#pragma once
#include "oxrmp/checkpoint_transfer.hpp"
#include "oxrmp/ranked_prefix.hpp"
#include "oxrmp/native_guest_motion_input.hpp"
#include "oxrmp/native_agent_roster.hpp"
#include "oxrmp/npc_scene.hpp"
#include "oxrmp/native_combat.hpp"
#include "oxrmp/native_npc_perception.hpp"
#include "oxrmp/native_player_names.hpp"
#include "oxrmp/native_pm_presentation.hpp"
#include "oxrmp/party_gait.hpp"

namespace oxrmp::remote_live_scene {
// Closed host-authored display stream, separate from ordinary ON/OV ingress
// and from checkpoint/role commands. Subscription is only a typed read intent.
namespace nr=native_guest_role;namespace census=native_agent_roster;
using Clock=std::chrono::steady_clock;
using Digest=checkpoint_transfer::Digest;
constexpr auto period=std::chrono::milliseconds(200);
// Reuse part of the smaller compact life roster budget for more real
// nearby NPCs on each authenticated observer scene. The prepared native
// renderer already supports up to 64 living spatial rows.
constexpr std::size_t max_living=48;
// The production source has already validated each actual living row. Rank
// only its bounded presentation subset, computing the same three-axis
// squared distance exactly once per real recipient/row instead of on every
// sort comparison. Keep the existing ID tie order and final wire ID order;
// neither the full roster nor its incarnation/life history is affected.
inline npc_scene::Rows nearest_living(const npc_scene::Rows& actual,const corpse_pose::Position& center){
    using Near=std::pair<double,const npc_scene::Row*>;
    std::vector<Near> nearby;nearby.reserve(actual.size());
    for(const auto& row:actual)nearby.emplace_back(corpse_pose::distance_cm2(center,row.cm),&row);
    ranked_prefix(nearby,max_living,[](const Near& a,const Near& b){
        return std::tie(a.first,a.second->id)<std::tie(b.first,b.second->id);});
    npc_scene::Rows out;out.reserve(nearby.size());
    for(const auto& entry:nearby)out.push_back(*entry.second);
    std::sort(out.begin(),out.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    return out;
}
enum class Op:std::uint8_t {subscribe=1,snapshot=2};
struct CyclePresentation {native_npc_perception::View view;std::uint16_t age_ms{};};
struct DetailProjection {
    native_npc_identity::View names;
    std::map<std::uint64_t,native_combat::View> combat; // 0 is exact observed host
    std::map<std::uint64_t,CyclePresentation> cycles;
    std::uint64_t serial{};
};
// Only an actual finite stock death blend on the complete authored body
// may be presented before a true settled native corpse. No gameplay Die.
struct DeathPhase {
    native_npc_perception::CreatureCycle cycle;visual_overlay::PartMask parts{};
    bool operator==(const DeathPhase& x)const{return cycle==x.cycle&&parts==x.parts;}
};
inline bool valid(const DeathPhase& p){return native_npc_perception::valid(p.cycle)&&p.cycle.stop&&
    !p.cycle.part&&!p.cycle.grouped&&p.parts&&(p.parts&~visual_overlay::all_parts)==0;}
struct NativeDeathSample {native_combat::Row row;DeathPhase phase;Clock::time_point observed{};};
using NativeDeathSamples=std::vector<NativeDeathSample>;
inline bool valid(const NativeDeathSample& s){return native_combat::valid(s.row)&&s.row.domain==native_combat::Domain::npc&&
    s.row.stock.kind==visual_overlay::Kind::death&&valid(s.phase)&&s.phase.cycle.clip==s.row.stock.clip;}
struct DeathPresentation {DeathPhase phase;std::uint32_t sequence{};std::uint16_t age_ms{};};
struct DeathProjection {
    std::shared_ptr<const corpse_pose::Received> corpses;
    std::optional<visual_overlay::Frame> dying; // real native finite clips only
    std::map<std::uint64_t,DeathPresentation> phases;
    std::uint64_t serial{};
};
struct PartyVisualStamp {
    std::uint8_t slot{};std::uint64_t birth{},role{},step{};
    native_pm_presentation::Cue action{};
    party_gait::Gait gait=party_gait::Gait::unknown;
    party_gait::Torso torso{};party_gadget::Mount detector{};
    std::optional<visual_overlay::ReloadPhase> reload_phase{};
    bool operator==(const PartyVisualStamp& b)const{return std::tie(slot,birth,role,step,action,gait,torso,detector,reload_phase)==std::tie(b.slot,b.birth,b.role,b.step,b.action,b.gait,b.torso,b.detector,b.reload_phase);}
};
struct PartyProjection {
    std::optional<observer_scene::TimedFrame> poses; // actual other-role render serials
    native_combat::View gear;
    native_player_names::View names;
    std::map<std::uint64_t,PartyVisualStamp> stamps;
    std::map<std::uint64_t,std::uint8_t> slots; // stable authenticated roster display slot, not engine ID
    std::uint64_t serial{};
    native_pm_presentation::Cue own_action{}; // actual own settled PM, no self mesh
    std::map<std::uint64_t,std::uint16_t> reload_phase_age_ms; // local residence + actual per-row source age, not wire
};
struct Presentation {
    npc_scene::View living;Clock::time_point received;census::View roster;
    std::optional<npc_scene::HostImage> host;
    std::shared_ptr<const DetailProjection> detail;
    std::shared_ptr<const DeathProjection> death;
    std::shared_ptr<const PartyProjection> party;
};
inline census::Scope scope(const nr::Scope& role){return {role.token,role.grant,role.world,role.actor_sequence,role.identity};}
inline bool same_grant(const nr::Frame& a,const nr::Frame& b){
    return nr::valid(a)&&nr::valid(b)&&a.op==nr::Op::grant&&b.op==nr::Op::grant&&a.sequence==b.sequence&&
        a.solved==b.solved&&native_guest_motion::exact_scope(a.scope,b.scope);
}
inline bool follows_grant(const nr::Frame& a,const nr::Frame& b){
    return nr::valid(a)&&nr::valid(b)&&a.op==nr::Op::grant&&b.op==nr::Op::grant&&b.sequence>=a.sequence&&
        a.solved.role==b.solved.role&&b.solved.step>=a.solved.step&&nr::follows(a.scope,b.scope)&&
        (a.sequence!=b.sequence||same_grant(a,b));
}
struct Frame {
    Op op;bootstrap::Token checkpoint;std::uint64_t request{},serial{};
    nr::Frame role;std::optional<census::Frame> roster;
    npc_scene::Rows living;std::optional<npc_scene::HostActor> host;Digest tag{};
    party_gait::HostAnimation host_animation{};party_gadget::Host host_gadgets{};
};
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.checkpoint)||f.checkpoint==f.role.scope.token||!f.request||!f.serial||
       !nr::valid(f.role)||f.role.op!=nr::Op::grant||!party_gait::valid(f.host_animation)||!party_gadget::valid(f.host_gadgets))return false;
    if(f.op==Op::subscribe)return !f.roster&&f.living.empty()&&!f.host&&!f.host_animation.known()&&!f.host_gadgets.known();
    if(f.op!=Op::snapshot||!f.roster||f.serial>UINT32_MAX||!census::valid(*f.roster)||
       f.roster->op!=census::Op::snapshot||f.roster->sequence!=f.serial||f.living.size()>max_living||
       !native_npc_identity::same_owner(f.roster->scope,scope(f.role.scope))||
       f.roster->scope.actor_sequence!=f.role.scope.actor_sequence)return false;
    if(!f.roster->complete)return f.living.empty()&&!f.host&&!f.host_animation.known()&&!f.host_gadgets.known();
    if((f.host&&!npc_scene::valid_host(*f.host))||(!f.host&&(f.host_animation.known()||f.host_gadgets.known())))return false;
    const auto& rows=f.roster->rows;std::uint64_t previous=0;
    for(const auto& row:f.living){
        if(!npc_scene::valid(row)||row.id<=previous)return false;
        const auto i=std::lower_bound(rows.begin(),rows.end(),row.id,[](const auto& a,std::uint64_t id){return a.first<id;});
        if(i==rows.end()||i->first!=row.id||i->second!=AgentLife::alive)return false;
        previous=row.id;
    }
    return true;
}
inline constexpr unsigned channel(Op op)noexcept{return op==Op::snapshot?checkpoint_transfer::scene_channel:checkpoint_transfer::control_channel;}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+32+8+8+nr::wire::size;
constexpr std::size_t limit=checkpoint_transfer::packet_limit;
constexpr auto max_living_pages=(max_living+npc_scene::page_size-1)/npc_scene::page_size;
static_assert(header+32+2+census::wire::limit+2+63+20+party_gadget::wire::host_width+max_living_pages*(2+44)+max_living*30<=limit,
              "complete scene must fit the dedicated checkpoint packet bound");
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='Y'&&(d[2]==1||d[2]==2||d[2]==3||d[2]==4);}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    const bool gadget_wire=f.host_gadgets.known();const bool animated=gadget_wire||f.host_animation.known();
    const auto compact=f.op==Op::snapshot?census::wire::encode_compact(*f.roster):Bytes{};
    const bool compact_wire=!compact.empty();
    Bytes b{'O','Y',std::uint8_t(compact_wire?4:gadget_wire?3:animated?2:1),std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put(b,f.request,8);c::put(b,f.serial,8);
    const auto role=nr::wire::encode(f.role);if(role.size()!=nr::wire::size)return {};b.insert(b.end(),role.begin(),role.end());
    auto append=[&](const Bytes& part){if(part.empty()||part.size()>UINT16_MAX)return false;c::put(b,part.size(),2);b.insert(b.end(),part.begin(),part.end());return true;};
    if(f.op==Op::snapshot){
        // OY4 adds one explicit host optional-field mask. The compact
        // roster must save more than that byte, so the existing full
        // worst-case signed packet bound and independent lanes are intact.
        if(compact_wire)b.push_back(std::uint8_t((animated?1u:0u)|(gadget_wire?2u:0u)));
        if(!append(compact_wire?compact:census::wire::encode(*f.roster))||
           !append(npc_scene::wire::host_encode({f.role.scope.token,f.roster->sequence,f.host})))return {};
        if(animated){
            b.push_back(std::uint8_t(f.host_animation.gait));b.push_back(std::uint8_t(f.host_animation.direction));
            b.push_back(party_gait::pack(f.host_animation.torso));c::put(b,f.host_animation.held,8);
            c::put(b,f.host_animation.held_model,8);b.push_back(f.host_animation.addons);
        }
        if(gadget_wire)party_gadget::wire::host_put(b,f.host_gadgets);
        for(std::size_t offset=0;;offset+=npc_scene::page_size){
            const auto count=std::min<std::size_t>(npc_scene::page_size,f.living.size()-offset);
            npc_scene::Page page{f.role.scope.token,f.roster->sequence,std::uint16_t(f.living.size()),std::uint16_t(offset),
                npc_scene::Rows(f.living.begin()+offset,f.living.begin()+offset+count)};
            if(!append(npc_scene::wire::encode(page)))return {};
            if(offset+count==f.living.size())break;
        }
    }
    return b.size()+32<=limit?std::move(b):Bytes{};
}
inline Bytes encode(const Frame& f){auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header+32||n>limit||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4-32};const auto checkpoint=r.token();const auto request=r.get(8),serial=r.get(8);
    const auto role=nr::wire::decode(r.d,nr::wire::size);if(!role)return {};
    r.d+=nr::wire::size;r.n-=nr::wire::size;Frame f{Op(d[3]),checkpoint,request,serial,*role};
    auto take=[&]()->std::optional<c::Reader>{if(r.n<2)return {};const auto size=r.get(2);if(!size||size>r.n)return {};
        c::Reader part{r.d,std::size_t(size)};r.d+=size;r.n-=size;return part;};
    if(f.op==Op::snapshot){
        const bool compact_wire=d[2]==4;
        bool animated=d[2]>=2;bool gadget_wire=d[2]==3;
        if(compact_wire){
            if(!r.n)return {};
            const auto flags=r.get(1);
            if((flags&~3ull)||flags==2)return {};
            animated=(flags&1u)!=0;gadget_wire=(flags&2u)!=0;
        }
        const auto roster_part=take();if(!roster_part)return {};
        f.roster=compact_wire?census::wire::decode_compact(roster_part->d,roster_part->n):
            census::wire::decode(roster_part->d,roster_part->n);
        if(!f.roster)return {};
        const auto host_part=take();if(!host_part)return {};const auto host=npc_scene::wire::host_decode(host_part->d,host_part->n);
        if(!host||!(host->token==f.role.scope.token)||host->sequence!=f.serial)return {};f.host=host->actor;
        if(animated){
            if(r.n<20||!f.host)return {};
            f.host_animation.gait=party_gait::Gait(r.get(1));f.host_animation.direction=Direction(r.get(1));
            const auto torso=party_gait::unpack(std::uint8_t(r.get(1)));if(!torso)return {};f.host_animation.torso=*torso;
            f.host_animation.held=r.get(8);f.host_animation.held_model=r.get(8);f.host_animation.addons=std::uint8_t(r.get(1));
        }
        if(gadget_wire){const auto gadgets=party_gadget::wire::host_get(r);if(!gadgets)return {};f.host_gadgets=*gadgets;}
        std::optional<unsigned> size;
        do {
            const auto part=take();if(!part)return {};const auto page=npc_scene::wire::decode(part->d,part->n);
            if(!page||!(page->token==f.role.scope.token)||page->sequence!=f.serial||page->size>max_living||
               page->offset!=f.living.size()||(size&&*size!=page->size))return {};
            size=page->size;f.living.insert(f.living.end(),page->rows.begin(),page->rows.end());
        }while(f.living.size()<*size);
    }
    if(r.n)return {};
    std::copy(d+n-32,d+n,f.tag.begin());if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};
    return f;
}
}
// Even a newer authenticated generation cannot resurrect a retired/dead
// slot, forget its high-water token, or combine a partial roster with poses.
class Mirror final {
    std::array<std::pair<std::uint64_t,AgentLife>,max_campaign_agents> slots_{};
    std::optional<nr::Frame> role_;std::optional<Presentation> shown_;std::uint64_t sequence_{};
public:
    std::uint64_t sequence()const noexcept{return sequence_;}
    bool apply(const Frame& f,std::uint64_t level,Clock::time_point now){
        if(!valid(f)||f.op!=Op::snapshot||f.roster->level!=level||f.serial<=sequence_||
           (role_&&!follows_grant(*role_,f.role))||(shown_&&now<shown_->received))return false;
        auto next=slots_;
        if(f.roster->complete){
            std::bitset<max_campaign_agents> seen;
            for(const auto& row:f.roster->rows){const auto k=campaign_agent_slot(row.first);const auto& old=slots_[k];
                if(row.first<old.first||(row.first==old.first&&row.second<old.second))return false;
                next[k]=row;seen.set(k);}
            for(std::size_t k=0;k<slots_.size();++k)if(slots_[k].first&&!seen.test(k))return false;
        }
        Presentation fresh{std::make_shared<const npc_scene::Image>(npc_scene::Image{std::uint32_t(f.serial),f.living}),now,
            std::make_shared<const census::Frame>(*f.roster),{}};
        if(f.host)fresh.host=npc_scene::HostImage{std::uint32_t(f.serial),*f.host,now,period,f.host_animation,f.host_gadgets};
        slots_=next;role_=f.role;shown_=std::move(fresh);sequence_=f.serial;return true;
    }
    std::optional<Presentation> fresh(Clock::time_point now)const{
        if(!shown_||!shown_->roster->complete||now<shown_->received||now-shown_->received+
           std::chrono::milliseconds(shown_->roster->source_age_ms)>=std::chrono::milliseconds(census::ttl_ms))return {};
        return shown_;
    }
};
}
