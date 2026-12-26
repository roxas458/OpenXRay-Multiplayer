#pragma once
#include "oxrmp/personal_profile.hpp"
#include "oxrmp/dropin_bootstrap.hpp"
#include <algorithm>
#include <optional>

namespace oxrmp::personal_apply {
// A sidecar, audit, fixture result, or guest who happens to own the same gear
// cannot establish script-free guest isolation in OpenXRay's live simulator.
inline constexpr bool native_isolation_available() noexcept{return false;}
class NativeReceipt final {
    NativeReceipt()=delete;
public:
    NativeReceipt(const NativeReceipt&)=delete;
    NativeReceipt& operator=(const NativeReceipt&)=delete;
};
enum class Issue {none,unavailable,not_guest,wrong_actor,not_quiescent,over_limit,ownership,
                  unknown_section,protected_item,unsupported_state,identity,profile,interrupted,closed};
inline const char* text(Issue e) noexcept{
    switch(e){
    case Issue::none:return "representable client inventory (not an admission receipt)";
    case Issue::not_guest:return "not a shared campaign guest";
    case Issue::wrong_actor:return "not the local ready guest actor";
    case Issue::not_quiescent:return "inventory is changing";
    case Issue::over_limit:return "inventory exceeds personal schema bounds";
    case Issue::ownership:return "local inventory ownership/placement not proven";
    case Issue::unknown_section:return "item outside the supported catalog";
    case Issue::protected_item:return "quest, scripted, named or protected item present";
    case Issue::unsupported_state:return "item or equipment state is not representable";
    case Issue::identity:return "campaign/member/target checkpoint mismatch";
    case Issue::profile:return "missing or invalid personal profile";
    case Issue::interrupted:return "isolated preparation interrupted";
    case Issue::closed:return "personal preparation already consumed";
    default:return "unavailable";
    }
}
enum class Place:unsigned char {ruck,hand,outfit,detector};
inline std::optional<personal::Kind> kind(std::string_view s)noexcept{
    using K=personal::Kind;
    constexpr std::array<std::pair<std::string_view,K>,10> names{{
        {"medkit",K::medkit},{"bandage",K::bandage},{"antirad",K::antirad},{"bread",K::bread},{"kolbasa",K::sausage},
        {"conserva",K::tin},{"wpn_pm",K::pm},{"ammo_9x18_fmj",K::ammo9x18},{"novice_outfit",K::jacket},{"detector_simple",K::echo}
    }};
    for(const auto& row:names)if(row.first==s)return row.second;
    return {};
}
struct Audit {Issue issue=Issue::unavailable;personal::State observation{};};
// Only local game code may supply these facts. Raw object IDs are used to detect
// duplicate entries in this scan, NOT written to a profile or accepted from a peer.
struct Row {
    std::uint16_t local=UINT16_MAX;
    std::string_view section;
    Place place=Place::ruck;
    std::uint16_t units{},condition{};
    std::uint8_t rounds{};
};
inline Audit assemble(std::uint16_t health,std::vector<Row> rows){
    if(rows.size()>personal::capacity)return {Issue::over_limit,{}};
    std::sort(rows.begin(),rows.end(),[](const Row& x,const Row& y){return x.local<y.local;});
    personal::State out;out.health=health;
    for(std::size_t n=0;n<rows.size();++n){
        const auto& r=rows[n];
        if(r.local==UINT16_MAX||(n&&r.local==rows[n-1].local))return {Issue::ownership,{}};
        const auto type=kind(r.section);if(!type)return {Issue::unknown_section,{}};
        const auto id=static_cast<std::uint16_t>(n+1);
        auto slot=[&](std::uint16_t& dst){if(dst)return false;dst=id;return true;};
        switch(r.place){
        case Place::ruck:break;
        case Place::hand:if(!slot(out.hand))return {Issue::ownership,{}};break;
        case Place::outfit:if(!slot(out.outfit))return {Issue::ownership,{}};break;
        case Place::detector:if(!slot(out.detector))return {Issue::ownership,{}};break;
        default:return {Issue::unsupported_state,{}};
        }
        out.items.push_back({id,*type,r.units,r.condition,r.rounds});
    }
    if(!personal::valid(out))return {Issue::unsupported_state,{}};
    return {Issue::none,std::move(out)};
}
// An audit is read-only. This separate typed domain models a *detached*, unpublished
// guest replica, not a loaded CActor or a raw ALife byte buffer. There is deliberately
// no callback that creates, gives, removes, or equips an engine object.
struct Ticket{
    Profile target;
    bootstrap::BaselineId base{};
    personal::Guid campaign{},player{};
    std::uint64_t session{};
};
inline bool same(const Ticket& a,const Ticket& b){
    return a.session==b.session&&a.base==b.base&&a.campaign==b.campaign&&a.player==b.player&&
           a.target.game==b.target.game&&a.target.protocol==b.target.protocol&&a.target.manifest==b.target.manifest&&
           a.target.adapter==b.target.adapter;
}
inline bool bound(const Ticket& t,const personal::Binding& b){
    return t.session&&bootstrap::valid_base(t.target,t.base)&&b.manifest()==t.target.manifest&&
           b.campaign()==t.campaign&&b.player()==t.player;
}
class FixtureReceipt final {
    Ticket ticket_;std::uint32_t revision_;
    FixtureReceipt(const Ticket& t,std::uint32_t rev):ticket_(t),revision_(rev){}
    friend class Detached;
public:
    bool matches(const Ticket& t,std::uint32_t revision)const{return same(ticket_,t)&&revision_==revision;}
};
enum class Step { clear_inherited,stage_item,stage_loadout,verify };
class Detached final {
    Ticket ticket_;Audit before_;std::optional<FixtureReceipt> done_;bool staging_{};
public:
    Detached(Ticket t,Audit inherited):ticket_(std::move(t)),before_(std::move(inherited)){}
    const personal::State& state()const{return before_.observation;}
    const std::optional<FixtureReceipt>& receipt()const{return done_;}
    template<class Allow> Issue apply(const Ticket& t,const personal::Binding& b,const personal::Bytes& sidecar,Allow allow){
        if(done_||staging_)return Issue::closed;
        struct Guard{bool& flag;~Guard(){flag=false;}} guard{staging_};
        staging_=true;
        if(!same(t,ticket_)||!bound(t,b))return Issue::identity;
        if(before_.issue!=Issue::none)return before_.issue;
        if(!personal::valid(before_.observation))return Issue::unsupported_state;
        const auto profile=personal::decode(b,sidecar);if(!profile)return Issue::profile;
        // Never patch the published value or copy a surviving stack, slot or condition.
        // On interruption the entire previous fixture remains intact, with no receipt.
        personal::State next;
        if(!allow(Step::clear_inherited,before_.observation.items.size()))return Issue::interrupted;
        for(const auto& item:profile->state.items){
            if(!allow(Step::stage_item,next.items.size()))return Issue::interrupted;
            next.items.push_back(item);
        }
        if(!allow(Step::stage_loadout,next.items.size()))return Issue::interrupted;
        next.hand=profile->state.hand;next.outfit=profile->state.outfit;next.detector=profile->state.detector;next.health=profile->state.health;next.money=profile->state.money;next.wounds=profile->state.wounds;next.metabolism=profile->state.metabolism;next.psy_health_bits=profile->state.psy_health_bits;next.survival=profile->state.survival;
        if(!allow(Step::verify,next.items.size()))return Issue::interrupted;
        if(!personal::valid(next)||!(next==profile->state))return Issue::profile;
        FixtureReceipt proof(t,profile->revision); // all allocations before publishing
        before_.observation=std::move(next);done_=std::move(proof);return Issue::none;
    }
    Issue apply(const Ticket& t,const personal::Binding& b,const personal::Bytes& sidecar){
        return apply(t,b,sidecar,[](Step,std::size_t){return true;});
    }
};
}
