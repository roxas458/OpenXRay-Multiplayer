#pragma once
#include "oxrmp/remote_native_scene.hpp"
#include "oxrmp/native_solved_body.hpp"
#include <set>

namespace oxrmp::remote_live_scene::party {
// Only actual host-owned independently solved admitted remote bodies.
// No new actor, peer-selected pose, Ready, combat event or death command.
namespace ns=native_solved_body;namespace os=observer_scene;namespace nc=native_combat;namespace pn=native_player_names;
constexpr std::size_t max_others=bootstrap::max_managed_guests-1;
constexpr auto period=std::chrono::milliseconds(100);
constexpr std::uint16_t source_ttl_ms=400,view_ttl_ms=1000;
struct Source {
    observer_control::Lease lease;personal::Binding member;lifetime::Mark role;
    nr::Frame acknowledged;native_guest_actor::Observation actor;ns::NativeSample solved;
    std::uint64_t model{};Direction direction=Direction::forward;
    std::optional<nc::ManagedSample> gear;Clock::time_point at;
    native_pm_presentation::Cue action{};
    party_gait::Gait gait=party_gait::Gait::unknown;
    party_gait::Torso torso{};party_gadget::Mount detector{};
    std::optional<visual_overlay::ReloadPhase> reload_phase{};
    std::uint64_t community{}; // exact current native actor CharacterInfo, never a submitted nickname
};
inline bool valid(const Source& s){
    if(!s.lease.alive()||!s.role.alive()||!native_guest_actor::valid(s.actor)||!nr::valid(s.acknowledged)||
       s.acknowledged.op!=nr::Op::grant||!observer_action::matches(s.member,s.lease.offer())||
       !(s.actor.offer==s.lease.offer().token)||!(s.acknowledged.scope.token==s.actor.offer)||
       s.actor.member!=s.member.player()||s.actor.world!=s.lease.world()||s.acknowledged.scope.world!=s.actor.world||
       !(s.acknowledged.scope.identity==native_guest_actor::game_identity(s.actor))||
       !nr::valid(s.solved.solved)||s.solved.solved.role!=s.acknowledged.solved.role||
       s.solved.solved.step<s.acknowledged.solved.step||!ns::valid(s.solved.sample,s.solved.solved.step)||
       !(s.solved.sample.body==s.actor.body)||s.solved.sample.pitch!=s.actor.pitch||!s.model||
       s.direction>Direction::right||!party_gait::matches(s.gait,s.solved.sample.moving,s.direction,
        s.solved.sample.stance!=ns::Stance::standing,s.solved.sample.stance==ns::Stance::low,
        s.solved.sample.grounded,s.solved.sample.at_wall))return false;
    if(!party_gait::valid(s.torso)||!party_gadget::detector(s.detector))return false;
    if(s.detector.present()&&(!s.gear||s.gear->held||s.gear->native_item))return false;
    if(s.torso.hold!=party_gait::Hold::unknown&&(!s.gear||
       s.torso.crouch!=(s.solved.sample.stance!=ns::Stance::standing)||
       s.gear->stock.kind!=nc::Kind::idle||s.gear->stock.clip||s.gear->stock.zoom||
       (s.torso.hold==party_gait::Hold::empty)!=!s.gear->held))return false;
    if(!native_pm_presentation::valid(s.action)||(s.action.serial&&(!s.gear||s.gear->held!=native_pm_presentation::held_section(s.action)||
       s.gear->stock.held_model!=s.action.held_model||!native_pm_presentation::matches_visual_addons(s.action,s.gear->addons))))return false;
    if(s.reload_phase&&(!s.gear||s.gear->stock.kind!=nc::Kind::reload||s.gear->stock.zoom||
       !native_pm_presentation::valid_reload_phase(s.action,s.gear->stock.clip,s.reload_phase)))return false;
    if(s.gear){
        const auto& g=*s.gear;
        if(!g.lease.same_lifetime(s.lease)||!native_guest_actor::same_identity(g.actor,s.actor)||
           !(g.actor.body==s.actor.body)||g.actor.pitch!=s.actor.pitch||g.step!=s.solved.solved.step||
           g.model!=s.model||g.stock.health!=s.actor.body.health||bool(g.native_item)!=bool(g.held)||
           g.native_item==UINT16_MAX||g.native_item==s.actor.id)return false;
    }
    return true;
}
enum class Op:std::uint8_t {subscribe=1,snapshot=2};
using Stamp=PartyVisualStamp;
struct Frame {
    Op op;bootstrap::Token checkpoint;std::uint64_t request{},serial{};nr::Frame role;
    std::uint16_t source_age_ms{};bool complete{};
    std::optional<os::Frame> poses;std::optional<nc::Frame> gear;
    std::optional<pn::Frame> names;std::vector<Stamp> stamps;
    Digest tag{};
    native_pm_presentation::Cue own_action{};
};
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.checkpoint)||f.checkpoint==f.role.scope.token||!f.request||!f.serial||
       !nr::valid(f.role)||f.role.op!=nr::Op::grant||!f.names||!pn::valid(*f.names)||
       !native_pm_presentation::valid(f.own_action))return false;
    auto acknowledged=f.names->ack;acknowledged.op=nr::Op::grant;
    if(!same_grant(acknowledged,f.role))return false;
    if(f.op==Op::subscribe)return f.names->op==pn::Op::subscribe&&!f.source_age_ms&&!f.complete&&!f.poses&&!f.gear&&f.stamps.empty()&&!f.own_action.serial;
    if(f.op!=Op::snapshot||f.serial>UINT32_MAX||f.source_age_ms>=source_ttl_ms||
       !f.poses||!os::valid(*f.poses)||!f.gear||!nc::valid(*f.gear)||f.gear->op!=nc::Op::timed_snapshot||
       (f.names->op!=pn::Op::snapshot&&f.names->op!=pn::Op::snapshot_community)||f.names->sequence!=f.serial||f.poses->sequence!=f.serial||f.gear->sequence!=f.serial||
       !(f.poses->token==f.role.scope.token)||f.poses->grant!=f.role.scope.grant||
       !native_npc_identity::same_owner(f.gear->scope,scope(f.role.scope))||f.gear->scope.actor_sequence!=f.role.scope.actor_sequence||
       f.poses->rows.size()>max_others||f.stamps.size()!=f.poses->rows.size()||
       (!f.complete&&(!f.poses->rows.empty()||!f.gear->rows.empty()||f.source_age_ms||f.own_action.serial)))return false;
    std::set<std::uint8_t> slots;std::set<std::uint64_t> births,roles;
    for(std::size_t n=0;n<f.stamps.size();++n){const auto& s=f.stamps[n];const auto& pose=f.poses->rows[n];
        if(!party_gait::matches(s.gait,pose.moving,pose.direction)||!party_gait::valid(s.torso)||!party_gadget::detector(s.detector)||
        (s.gait!=party_gait::Gait::unknown&&s.torso.hold!=party_gait::Hold::unknown&&party_gait::crouched(s.gait)!=s.torso.crouch)||s.slot<2||s.slot>bootstrap::max_managed_guests+1||!s.birth||!s.role||!s.step||
        s.birth==f.role.scope.identity.birth||s.role==f.role.solved.role||!native_pm_presentation::valid(s.action)||
        !slots.insert(s.slot).second||!births.insert(s.birth).second||!roles.insert(s.role).second)return false;}
    const auto index=[&](std::uint64_t id,std::uint64_t model)->std::optional<std::size_t>{
        for(std::size_t i=0;i<f.poses->rows.size();++i)if(f.poses->rows[i].visual==id&&f.poses->rows[i].model==model)return i;
        return {};};
    for(std::size_t i=0;i<f.gear->rows.size();++i){
        const auto& row=f.gear->rows[i];const auto key=index(row.id,row.model);
        if(row.domain!=nc::Domain::companion||!key)return false;
        const auto& pose=f.poses->rows[*key];const auto& stamp=f.stamps[*key];
        if(row.birth!=stamp.birth||row.role!=stamp.role||row.step!=stamp.step||row.cm!=pose.cm||row.yaw!=pose.yaw||
           f.gear->source_age_ms[i]>f.source_age_ms)return false;
    }
    for(std::size_t n=0;n<f.stamps.size();++n)if(f.stamps[n].torso.hold!=party_gait::Hold::unknown){
        const auto& torso=f.stamps[n].torso;
        const auto gear=std::find_if(f.gear->rows.begin(),f.gear->rows.end(),[&](const auto& g){return g.id==f.poses->rows[n].visual;});
        if(gear==f.gear->rows.end()||gear->stock.kind!=nc::Kind::idle||gear->stock.clip||gear->stock.zoom||
           (torso.hold==party_gait::Hold::empty)!=!gear->held)return false;
    }
    for(std::size_t n=0;n<f.stamps.size();++n)if(f.stamps[n].detector.present()){
        const auto gear=std::find_if(f.gear->rows.begin(),f.gear->rows.end(),[&](const auto& g){return g.id==f.poses->rows[n].visual;});
        if(gear==f.gear->rows.end()||gear->held)return false;
    }
    for(std::size_t n=0;n<f.stamps.size();++n)if(f.stamps[n].action.serial){
        const auto& cue=f.stamps[n].action;
        const auto gear=std::find_if(f.gear->rows.begin(),f.gear->rows.end(),[&](const auto& g){return g.id==f.poses->rows[n].visual;});
        if(gear==f.gear->rows.end()||gear->held!=native_pm_presentation::held_section(cue)||gear->stock.held_model!=cue.held_model||!native_pm_presentation::matches_visual_addons(cue,gear->addons))return false;
        if(gear->stock.kind!=nc::Kind::idle&&gear->stock.kind!=(cue.kind==native_pm_presentation::Kind::fire?nc::Kind::fire:nc::Kind::reload))return false;
    }
    for(std::size_t n=0;n<f.stamps.size();++n)if(f.stamps[n].reload_phase){
        const auto& stamp=f.stamps[n];
        const auto gear=std::find_if(f.gear->rows.begin(),f.gear->rows.end(),[&](const auto& g){return g.id==f.poses->rows[n].visual;});
        if(gear==f.gear->rows.end()||gear->stock.kind!=nc::Kind::reload||gear->stock.zoom||
           !native_pm_presentation::valid_reload_phase(stamp.action,gear->stock.clip,stamp.reload_phase))return false;
    }
    for(const auto& name:f.names->rows)if(name.visual&&!index(name.visual,name.model))return false;
    return f.names->rows.size()<=max_others+1;
}
inline constexpr unsigned channel(Op op)noexcept{return op==Op::snapshot?checkpoint_transfer::party_channel:checkpoint_transfer::control_channel;}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+32+8+8+nr::wire::size;
constexpr std::size_t cue_width=20,typed_cue_width=cue_width+2,stamp_width=25+cue_width,limit=1199;
constexpr std::size_t reload_phase_width=7; // one presence byte and original compact values
static_assert(header+32+3+6+pn::wire::header+pn::name_limit+(max_others+1)*(pn::wire::community_row_header+pn::name_limit)+
    os::wire::header+max_others*os::wire::row_size+nc::wire::header+max_others*(nc::wire::width+2)+max_others*(stamp_width+4+party_gadget::wire::mount_width+reload_phase_width)+typed_cue_width<=limit,
    "Whole companion view must remain within the bounded OG wire image");
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='G'&&(d[2]==2||d[2]==3||d[2]==4||d[2]==5||d[2]==6||d[2]==7);}
inline void cue_put(Bytes& out,const native_pm_presentation::Cue& cue,bool typed){
    c::put(out,cue.serial,8);c::put(out,cue.held_model,8);out.push_back(std::uint8_t(cue.kind));
    c::put(out,cue.age_ms,2);out.push_back(cue.empty_reload?1:0);if(typed)c::put(out,std::uint16_t(cue.section),2);
}
inline std::optional<native_pm_presentation::Cue> cue_get(c::Reader& r,bool typed){
    if(r.n<(typed?typed_cue_width:cue_width))return {};
    native_pm_presentation::Cue cue{r.get(8),r.get(8),native_pm_presentation::Kind(r.get(1)),std::uint16_t(r.get(2))};
    const auto flag=r.get(1);if(flag>1)return {};cue.empty_reload=flag!=0;
    if(typed)cue.section=native_weapon::Section(r.get(2));
    return native_pm_presentation::valid(cue)?std::optional<native_pm_presentation::Cue>{cue}:std::nullopt;
}
inline void reload_phase_put(Bytes& out,const std::optional<visual_overlay::ReloadPhase>& phase){
    out.push_back(phase?1u:0u);
    if(!phase){c::put(out,0,6);return;}
    c::put(out,phase->at_ms,2);c::put(out,phase->total_ms,2);
    c::put(out,std::uint16_t(phase->speed_milli|((phase->part-1u)<<13)),2);
}
inline bool reload_phase_get(c::Reader& in,std::optional<visual_overlay::ReloadPhase>& out){
    if(in.n<reload_phase_width)return false;
    const auto present=in.get(1),at=in.get(2),total=in.get(2),packed=in.get(2);
    if(present>1)return false;
    if(!present){out.reset();return !at&&!total&&!packed;}
    if(packed&0x8000u)return false;
    visual_overlay::ReloadPhase phase{std::uint16_t(at),std::uint16_t(total),std::uint16_t(packed&0x1fffu),std::uint8_t((packed>>13)+1u)};
    if(!visual_overlay::valid(phase))return false;
    out=phase;return true;
}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    const bool phase_wire=std::any_of(f.stamps.begin(),f.stamps.end(),[](const auto& stamp){return stamp.reload_phase.has_value();});
    const bool gadget_wire=phase_wire||std::any_of(f.stamps.begin(),f.stamps.end(),[](const auto& stamp){return stamp.detector.present();});
    const bool torso_wire=gadget_wire||std::any_of(f.stamps.begin(),f.stamps.end(),[](const auto& stamp){return stamp.torso.hold!=party_gait::Hold::unknown;});
    const bool gait_wire=torso_wire||std::any_of(f.stamps.begin(),f.stamps.end(),[](const auto& stamp){return stamp.gait!=party_gait::Gait::unknown;});
    const bool typed=gait_wire||f.own_action.section!=native_weapon::Section::none||std::any_of(f.stamps.begin(),f.stamps.end(),[](const auto& stamp){return stamp.action.section!=native_weapon::Section::none;});
    Bytes b{'O','G',std::uint8_t(phase_wire?7:gadget_wire?6:torso_wire?5:gait_wire?4:typed?3:2),std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put(b,f.request,8);c::put(b,f.serial,8);
    const auto role=nr::wire::encode(f.role);if(role.size()!=nr::wire::size)return {};b.insert(b.end(),role.begin(),role.end());
    const auto append=[&](const Bytes& part){if(part.empty()||part.size()>UINT16_MAX)return false;
        c::put(b,part.size(),2);b.insert(b.end(),part.begin(),part.end());return true;};
    if(!append(pn::wire::encode(*f.names)))return {};
    if(f.op==Op::snapshot){
        c::put(b,f.source_age_ms,2);b.push_back(f.complete?1u:0u);
        if(!append(os::wire::encode(*f.poses))||!append(nc::wire::encode(*f.gear)))return {};
        for(const auto& s:f.stamps){b.push_back(s.slot);c::put(b,s.birth,8);c::put(b,s.role,8);c::put(b,s.step,8);cue_put(b,s.action,typed);if(gait_wire)b.push_back(std::uint8_t(s.gait));if(torso_wire)b.push_back(party_gait::pack(s.torso));if(gadget_wire)party_gadget::wire::mount_put(b,s.detector);if(phase_wire)reload_phase_put(b,s.reload_phase);}
        cue_put(b,f.own_action,typed);
    }
    return b.size()+32<=limit?std::move(b):Bytes{};
}
inline Bytes encode(const Frame& f){auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header+32||n>limit||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4-32};const auto checkpoint=r.token();const auto request=r.get(8),serial=r.get(8);
    const auto role=nr::wire::decode(r.d,nr::wire::size);if(!role)return {};r.d+=nr::wire::size;r.n-=nr::wire::size;
    Frame f{Op(d[3]),checkpoint,request,serial,*role};
    const auto take=[&]()->std::optional<c::Reader>{if(r.n<2)return {};const auto size=r.get(2);if(!size||size>r.n)return {};
        c::Reader part{r.d,std::size_t(size)};r.d+=size;r.n-=size;return part;};
    const auto names=take();if(!names)return {};f.names=pn::wire::decode(names->d,names->n);
    if(f.op==Op::snapshot){
        if(r.n<3)return {};f.source_age_ms=std::uint16_t(r.get(2));const auto complete=r.get(1);if(complete>1)return {};f.complete=complete!=0;
        const auto poses=take();if(!poses)return {};f.poses=os::wire::decode(poses->d,poses->n);
        const auto gear=take();if(!gear)return {};f.gear=nc::wire::decode(gear->d,gear->n);
        const bool phase_wire=d[2]==7;const bool gadget_wire=d[2]>=6;const bool torso_wire=d[2]>=5;const bool gait_wire=d[2]>=4;const bool typed=d[2]>=3;
        if(!f.poses||f.poses->rows.size()>max_others||r.n!=(stamp_width+(typed?2:0)+(gait_wire?1:0)+(torso_wire?1:0)+(gadget_wire?party_gadget::wire::mount_width:0)+(phase_wire?reload_phase_width:0))*f.poses->rows.size()+(typed?typed_cue_width:cue_width))return {};
        for(std::size_t i=0;i<f.poses->rows.size();++i){
            Stamp stamp{std::uint8_t(r.get(1)),r.get(8),r.get(8),r.get(8)};
            const auto cue=cue_get(r,typed);if(!cue)return {};stamp.action=*cue;if(gait_wire)stamp.gait=party_gait::Gait(r.get(1));
            if(torso_wire){const auto torso=party_gait::unpack(std::uint8_t(r.get(1)));if(!torso)return {};stamp.torso=*torso;}
            if(gadget_wire){const auto detector=party_gadget::wire::mount_get(r);if(!detector)return {};stamp.detector=*detector;}if(phase_wire&&!reload_phase_get(r,stamp.reload_phase))return {};f.stamps.push_back(stamp);
        }
        const auto own=cue_get(r,typed);if(!own)return {};f.own_action=*own;
    }
    if(r.n)return {};
    std::copy(d+n-32,d+n,f.tag.begin());if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};
    return f;
}
}
class Mirror final{
    struct Subject{std::uint64_t visual{},birth{},role{},step{};native_pm_presentation::Cue action{};
        std::optional<visual_overlay::ReloadPhase> phase;std::uint64_t phase_clip{};};
    static bool follows_action(const native_pm_presentation::Cue& old,const native_pm_presentation::Cue& newer){
        if(!newer.serial)return true; // explicit withdrawal retains highwater
        return newer.serial>old.serial||(newer.serial==old.serial&&newer.held_model==old.held_model&&
            newer.kind==old.kind&&newer.empty_reload==old.empty_reload&&newer.section==old.section&&newer.age_ms>=old.age_ms);
    }
    std::array<Subject,bootstrap::max_managed_guests> seen_{};
    std::optional<Frame> frame_;Clock::time_point received_{};native_pm_presentation::Cue own_action_seen_{};
public:
    std::uint64_t sequence()const noexcept{return frame_?frame_->serial:0;}
    bool apply(const Frame& f,Clock::time_point now){
        if(!valid(f)||f.op!=Op::snapshot||f.serial<=sequence()||
           (frame_&&(now<received_||!follows_grant(frame_->role,f.role))))return false;
        auto next=seen_;
        if(!follows_action(own_action_seen_,f.own_action))return false;
        for(std::size_t i=0;i<f.stamps.size();++i){
            const auto& stamp=f.stamps[i];const auto id=f.poses->rows[i].visual;auto& slot=next[stamp.slot-2];
            if(id<slot.visual||(id==slot.visual&&(stamp.birth!=slot.birth||stamp.role!=slot.role||stamp.step<slot.step))||
               (slot.visual&&id>slot.visual&&(stamp.birth==slot.birth||stamp.role==slot.role)))return false;
            for(std::size_t k=0;k<next.size();++k)if(k!=std::size_t(stamp.slot-2)&&next[k].visual==id)return false;
            if(id==slot.visual&&!follows_action(slot.action,stamp.action))return false;
            const auto prior=id==slot.visual?slot.action:native_pm_presentation::Cue{};
            const bool same_action=id==slot.visual&&(!stamp.action.serial||stamp.action.serial==prior.serial);
            auto phase=same_action?slot.phase:std::nullopt;
            auto phase_clip=phase?slot.phase_clip:0;
            if(stamp.reload_phase){
                const auto gear=std::find_if(f.gear->rows.begin(),f.gear->rows.end(),[&](const auto& row){return row.id==id;});
                if(gear==f.gear->rows.end()||
                   (phase&&(phase_clip!=gear->stock.clip||phase->total_ms!=stamp.reload_phase->total_ms||
                        phase->part!=stamp.reload_phase->part||phase->at_ms>stamp.reload_phase->at_ms)))return false;
                phase=stamp.reload_phase;phase_clip=gear->stock.clip;
            }
            slot={id,stamp.birth,stamp.role,stamp.step,stamp.action.serial?stamp.action:prior,phase,phase_clip};
        }
        seen_=next;if(f.own_action.serial)own_action_seen_=f.own_action;frame_=f;received_=now;return true;
    }
    std::shared_ptr<const PartyProjection> fresh(Clock::time_point now)const{
        if(!frame_||now<received_)return {};
        const auto elapsed=std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-received_).count());
        if(elapsed+frame_->source_age_ms>=view_ttl_ms)return {};
        PartyProjection p;p.serial=frame_->serial;p.names=std::make_shared<const pn::Frame>(*frame_->names);
        if(frame_->complete){p.own_action=frame_->own_action;p.poses=os::TimedFrame{*frame_->poses,received_,frame_->source_age_ms,period};
            p.gear=nc::presentation(std::make_shared<const nc::Frame>(*frame_->gear),elapsed);
            for(std::size_t i=0;i<frame_->stamps.size();++i){
                const auto id=frame_->poses->rows[i].visual;
                auto stamp=frame_->stamps[i];
                if(stamp.torso.hold!=party_gait::Hold::unknown&&!nc::match(p.gear,nc::Domain::companion,id,frame_->poses->rows[i].model))
                    stamp.torso={}; // independent expired gear never sustains an old hold
                if(stamp.detector.present()&&!nc::match(p.gear,nc::Domain::companion,id,frame_->poses->rows[i].model))
                    stamp.detector={};
                if(stamp.reload_phase){
                    const auto model=frame_->poses->rows[i].model;
                    const auto source=std::find_if(frame_->gear->rows.begin(),frame_->gear->rows.end(),[&](const auto& row){return row.id==id&&row.model==model;});
                    const auto* fresh=nc::match(p.gear,nc::Domain::companion,id,model);
                    if(!fresh||source==frame_->gear->rows.end())stamp.reload_phase.reset();
                    else{
                        const auto index=std::size_t(source-frame_->gear->rows.begin());
                        const auto age=elapsed+frame_->gear->source_age_ms[index];
                        if(age>=nc::view_ttl_ms)stamp.reload_phase.reset();
                        else p.reload_phase_age_ms.emplace(id,std::uint16_t(age));
                    }
                }
                p.slots.emplace(id,stamp.slot);p.stamps.emplace(id,stamp);
            }}
        return std::make_shared<const PartyProjection>(std::move(p));
    }
};
// Renderer-only augmentation from the very same authenticated OG snapshot.
// Never promote a phase from a copied, stale, separate ordinary OV9 row.
inline std::optional<visual_overlay::Row> companion_overlay(const PartyProjection& party,const nc::Row* current){
    if(!party.gear||!nc::valid(*party.gear)||!current||current->domain!=nc::Domain::companion)return {};
    const auto exact=std::find_if(party.gear->rows.begin(),party.gear->rows.end(),[&](const auto& row){return &row==current;});
    if(exact==party.gear->rows.end())return {};
    const auto index=std::size_t(exact-party.gear->rows.begin());
    auto out=nc::overlay(*current);
    if(!out||!out->actual)return out;
    const auto stamp=party.stamps.find(current->id);const auto age=party.reload_phase_age_ms.find(current->id);
    if(stamp!=party.stamps.end()&&age!=party.reload_phase_age_ms.end()&&stamp->second.birth==current->birth&&
       stamp->second.role==current->role&&stamp->second.step==current->step&&stamp->second.reload_phase&&
       current->stock.kind==nc::Kind::reload&&current->held==native_pm_presentation::held_section(stamp->second.action)&&
       current->stock.held_model==stamp->second.action.held_model&&native_pm_presentation::matches_visual_addons(stamp->second.action,current->addons)&&
       native_pm_presentation::valid_reload_phase(stamp->second.action,current->stock.clip,stamp->second.reload_phase)&&
       party.serial&&party.serial==party.gear->sequence&&party.serial<=UINT32_MAX&&index<party.gear->source_age_ms.size()&&
       age->second>=party.gear->source_age_ms[index]&&age->second<nc::view_ttl_ms){
        out->actual->reload_phase=stamp->second.reload_phase;
        out->reload_phase_sequence=std::uint32_t(party.serial);out->reload_phase_age_ms=age->second;
    }
    return out;
}

}
