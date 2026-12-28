#pragma once
#include "oxrmp/remote_native_scene.hpp"

namespace oxrmp::remote_live_scene::death {
// OF: one complete independently authenticated read-only death/corpse
// presentation for an exact OY parent. No actor, damage or death trigger.
namespace nc=native_combat;namespace np=native_npc_perception;namespace cp=corpse_pose;
constexpr std::size_t max_dying=6,max_corpses=3;
constexpr std::uint16_t corpse_ttl_ms=1200;
enum class Op:std::uint8_t {subscribe=1,snapshot=2};
struct Frame {
    Op op;bootstrap::Token checkpoint;std::uint64_t request{},serial{};std::uint32_t scene{};
    nr::Frame role;std::optional<nc::Frame> dying;
    std::vector<DeathPhase> phases;cp::Rows corpses;Digest tag{};
};
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.checkpoint)||f.checkpoint==f.role.scope.token||!f.request||!f.serial||!f.scene||
       !nr::valid(f.role)||f.role.op!=nr::Op::grant)return false;
    if(f.op==Op::subscribe)return !f.dying&&f.phases.empty()&&f.corpses.empty();
    if(f.op!=Op::snapshot||f.serial>UINT32_MAX||!f.dying||f.dying->op!=nc::Op::timed_snapshot||
       !nc::valid(*f.dying)||f.dying->sequence!=f.serial||f.dying->rows.size()>max_dying||
       !native_npc_identity::same_owner(f.dying->scope,scope(f.role.scope))||
       f.dying->scope.actor_sequence!=f.role.scope.actor_sequence||
       f.phases.size()!=f.dying->rows.size()||f.corpses.size()>max_corpses)return false;
    std::bitset<max_campaign_agents> used;
    for(std::size_t i=0;i<f.phases.size();++i){
        const auto& row=f.dying->rows[i];const auto key=campaign_agent_slot(row.id);
        if(used.test(key)||!remote_live_scene::valid(NativeDeathSample{row,f.phases[i]}))return false;
        used.set(key);
    }
    std::uint64_t prior=0;
    for(const auto& row:f.corpses){const auto key=campaign_agent_slot(row.id);
        if(!cp::valid(row)||row.id<=prior||used.test(key))return false;used.set(key);prior=row.id;}
    return true;
}
inline constexpr unsigned channel(Op op)noexcept{return op==Op::snapshot?checkpoint_transfer::death_channel:checkpoint_transfer::control_channel;}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+32+8+8+4+nr::wire::size;
constexpr std::size_t limit=checkpoint_transfer::packet_limit;
static_assert(header+32+2+nc::wire::header+max_dying*(nc::wire::width+2+np::wire::part_width+1)+
    1+max_corpses*(2+cp::wire::header+cp::wire::row_header+cp::max_bones*cp::wire::bone_width)<=limit,
    "Whole bounded death/corpse projection fits the dedicated packet");
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='F'&&d[2]==1;}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','F',1,std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put(b,f.request,8);c::put(b,f.serial,8);c::put(b,f.scene,4);
    const auto role=nr::wire::encode(f.role);if(role.size()!=nr::wire::size)return {};b.insert(b.end(),role.begin(),role.end());
    if(f.op==Op::snapshot){
        auto append=[&](const Bytes& part){if(part.empty()||part.size()>UINT16_MAX)return false;
            c::put(b,part.size(),2);b.insert(b.end(),part.begin(),part.end());return true;};
        if(!append(nc::wire::encode(*f.dying)))return {};
        for(const auto& p:f.phases){np::wire::put_cycle(b,p.cycle);b.push_back(p.parts);}
        b.push_back(std::uint8_t(f.corpses.size()));
        for(std::size_t i=0;i<f.corpses.size();++i){
            const cp::Page page{f.role.scope.token,f.role.scope.grant,std::uint32_t(f.serial),
                std::uint8_t(f.corpses.size()),std::uint8_t(i),f.corpses[i]};
            if(!append(cp::wire::encode(page)))return {};
        }
    }
    return b.size()+32<=limit?std::move(b):Bytes{};
}
inline Bytes encode(const Frame& f){auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header+32||n>limit||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4-32};const auto checkpoint=r.token();const auto request=r.get(8),serial=r.get(8);const auto scene=std::uint32_t(r.get(4));
    const auto role=nr::wire::decode(r.d,nr::wire::size);if(!role)return {};r.d+=nr::wire::size;r.n-=nr::wire::size;
    Frame f{Op(d[3]),checkpoint,request,serial,scene,*role};
    if(f.op==Op::snapshot){
        const auto take=[&]()->std::optional<c::Reader>{if(r.n<2)return {};const auto size=r.get(2);if(!size||size>r.n)return {};
            c::Reader part{r.d,std::size_t(size)};r.d+=size;r.n-=size;return part;};
        const auto combat=take();if(!combat)return {};f.dying=nc::wire::decode(combat->d,combat->n);
        if(!f.dying||f.dying->rows.size()>max_dying)return {};
        for(std::size_t i=0;i<f.dying->rows.size();++i){
            std::optional<np::CreatureCycle> cycle;
            if(!np::wire::read_cycle(r,cycle,false,false)||!cycle||!r.n)return {};
            f.phases.push_back({*cycle,visual_overlay::PartMask(r.get(1))});
        }
        if(!r.n)return {};const auto count=r.get(1);if(count>max_corpses)return {};
        for(std::size_t i=0;i<count;++i){
            const auto part=take();if(!part)return {};const auto page=cp::wire::decode(part->d,part->n);
            if(!page||!page->row||!(page->token==f.role.scope.token)||page->grant!=f.role.scope.grant||
               page->sequence!=f.serial||page->total!=count||page->index!=i)return {};
            f.corpses.push_back(*page->row);
        }
    }
    if(r.n)return {};
    std::copy(d+n-32,d+n,f.tag.begin());if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};
    return f;
}
}
class Mirror final{
    struct Receipt{Frame frame;Clock::time_point received;};
    std::optional<Receipt> current_;
    std::array<std::optional<Receipt>,2> pending_{};
    std::uint64_t serial_{};std::array<std::uint64_t,max_campaign_agents> settled_{};
    bool stage(Receipt&& r){
        const auto& f=r.frame;const auto owner=scope(f.role.scope);
        for(auto& slot:pending_)if(slot&&!native_npc_identity::same_owner(owner,scope(slot->frame.role.scope)))slot.reset();
        auto slot=std::find_if(pending_.begin(),pending_.end(),[&](const auto& p){return p&&p->frame.scene==f.scene;});
        if(slot==pending_.end()){
            slot=std::find_if(pending_.begin(),pending_.end(),[](const auto& p){return !p;});
            if(slot==pending_.end()){
                slot=std::min_element(pending_.begin(),pending_.end(),[](const auto& a,const auto& b){return a->frame.scene<b->frame.scene;});
                if(f.scene<(*slot)->frame.scene)return true;
            }
        }else if(!same_grant((*slot)->frame.role,f.role))return false;
        // The separate OF and OY lanes can deliver future observations of
        // N and N+1 before OY N. Keep both receipts with their real clocks,
        // never allow either to publish any body without its own parent.
        *slot=std::move(r);return true;
    }
    bool install(const Receipt& r,const Presentation& image){
        const auto& f=r.frame;
        if(!image.roster||!image.roster->complete||image.roster->sequence!=f.scene||
           !native_npc_identity::same_owner(image.roster->scope,scope(f.role.scope))||
           image.roster->scope.actor_sequence!=f.role.scope.actor_sequence)return false;
        for(const auto& row:f.dying->rows)if(census::life(image.roster,row.id)!=AgentLife::dead)return false;
        for(const auto& row:f.corpses)if(census::life(image.roster,row.id)!=AgentLife::dead)return false;
        // A genuine settled corpse permanently precludes an older dying
        // clip for this exact incarnation, even after visual withdrawal.
        for(const auto& row:f.corpses){auto& slot=settled_[campaign_agent_slot(row.id)];slot=(std::max)(slot,row.id);}
        current_=r;return true;
    }
public:
    std::uint64_t sequence()const noexcept{return serial_;}
    bool receive(const Frame& f,const std::optional<Presentation>& image,std::uint32_t scene,Clock::time_point now){
        if(!valid(f)||f.op!=Op::snapshot||f.serial<=serial_)return false;
        Receipt r{f,now};
        if(f.scene==scene&&image){if(!install(r,*image))return false;}
        else if(f.scene>scene){
            if(image&&image->roster&&!native_npc_identity::same_owner(image->roster->scope,scope(f.role.scope)))return false;
            if(!stage(std::move(r)))return false;
        }
        serial_=f.serial;return true;
    }
    bool on_scene(const std::optional<Presentation>& image,std::uint32_t scene,Clock::time_point now){
        if(!image||!image->roster||!image->roster->complete){current_.reset();pending_={};return true;}
        if(current_&&!native_npc_identity::same_owner(image->roster->scope,scope(current_->frame.role.scope)))current_.reset();
        for(auto& slot:pending_){
            if(!slot)continue;
            if(!native_npc_identity::same_owner(image->roster->scope,scope(slot->frame.role.scope))){slot.reset();continue;}
            if(slot->frame.scene>scene)continue;
            auto receipt=std::move(*slot);slot.reset();
            if(receipt.frame.scene==scene&&now>=receipt.received&&now-receipt.received<std::chrono::milliseconds(corpse_ttl_ms)&&
               !install(receipt,*image))return false;
        }
        return true;
    }
    std::shared_ptr<const DeathProjection> fresh(const Presentation& image,Clock::time_point now)const{
        if(!current_||!image.roster||!image.roster->complete||now<current_->received||
           !native_npc_identity::same_owner(image.roster->scope,scope(current_->frame.role.scope)))return {};
        const auto age=std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-current_->received).count());
        if(age>=corpse_ttl_ms)return {};
        const auto& f=current_->frame;DeathProjection out;out.serial=f.serial;
        cp::Rows corpses;
        for(const auto& row:f.corpses)if(census::life(image.roster,row.id)==AgentLife::dead)corpses.push_back(row);
        out.corpses=std::make_shared<const cp::Received>(cp::Received{f.role.scope.token,f.role.scope.grant,std::uint32_t(f.serial),std::move(corpses)});
        out.dying=visual_overlay::Frame{f.role.scope.token,f.role.scope.grant,std::uint32_t(f.serial),{}};
        for(std::size_t i=0;i<f.dying->rows.size();++i){
            const auto& row=f.dying->rows[i];const auto known_age=age+f.dying->source_age_ms[i];
            if(known_age>=np::cycle_ttl_ms||census::life(image.roster,row.id)!=AgentLife::dead||
               row.id<=settled_[campaign_agent_slot(row.id)])continue;
            if(auto overlay=nc::overlay(row)){out.dying->rows.push_back(*overlay);
                out.phases.emplace(row.id,DeathPresentation{f.phases[i],std::uint32_t(f.serial),std::uint16_t(known_age)});}
        }
        return std::make_shared<const DeathProjection>(std::move(out));
    }
};
}
