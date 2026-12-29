#pragma once
#include "oxrmp/remote_native_scene.hpp"
#include <array>

namespace oxrmp::remote_live_scene::detail {
// OD: one bounded, only host-authored slice of an exact complete OY image.
// Existing typed OV3/9/10 codecs are used, never a generic inner dispatcher.
namespace names=native_npc_identity;namespace combat=native_combat;namespace cycles=native_npc_perception;
constexpr std::size_t page_size=8;
constexpr auto max_pages=(max_living+page_size-1)/page_size;
static_assert(max_pages==checkpoint_transfer::detail_channels,"One independent lane per page of the exact host scene bound");
constexpr std::size_t lane(std::uint64_t serial)noexcept{return serial?(serial-1)%max_pages:0;}
// Nearest page is always offered first. The remaining bounded pages rotate
// after a busy queue limits a publication, rather than starving farther NPCs.
constexpr std::size_t page_rank(std::size_t order,std::size_t start,std::size_t count)noexcept{
    return !order||count<=1?0:1+((start-1)+(order-1))%(count-1);
}
constexpr std::uint16_t name_ttl_ms=1400;
enum class Op:std::uint8_t {subscribe=1,snapshot=2};
struct Frame {
    Op op;bootstrap::Token checkpoint;std::uint64_t request{},serial{};std::uint32_t scene{};
    nr::Frame role;std::uint64_t host_model{}; // actual OY host visual or absent; no invented actor
    std::optional<names::Page> identity;
    std::optional<combat::Frame> gear;
    std::optional<cycles::Frame> motion;
    Digest tag{};
};
inline bool exact(const names::Scope& a,const nr::Scope& b){return names::same_owner(a,scope(b))&&a.actor_sequence==b.actor_sequence;}
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.checkpoint)||f.checkpoint==f.role.scope.token||!f.request||!f.serial||!f.scene||
       !nr::valid(f.role)||f.role.op!=nr::Op::grant)return false;
    if(f.op==Op::subscribe)return !f.host_model&&!f.identity&&!f.gear&&!f.motion;
    if(f.op!=Op::snapshot||f.serial>UINT32_MAX||!f.identity||!f.gear||!f.motion||
       f.identity->op!=names::Op::snapshot_community||!names::shape(*f.identity)||f.identity->offset||
       f.identity->size!=f.identity->rows.size()||f.identity->size>page_size||
       f.gear->op!=combat::Op::weapon_mount_snapshot||!combat::valid(*f.gear)||f.gear->local_residence_ms||
       f.motion->op!=cycles::Op::sight_snapshot||!cycles::valid(*f.motion)||
       f.identity->sequence!=f.serial||f.gear->sequence!=f.serial||f.motion->sequence!=f.serial||
       !exact(f.identity->scope,f.role.scope)||!exact(f.gear->scope,f.role.scope)||!exact(f.motion->scope,f.role.scope))return false;
    std::uint64_t prior=0;
    for(const auto& row:f.identity->rows){if(!names::valid(row)||row.id<=prior)return false;prior=row.id;}
    const auto member=[&](std::uint64_t id,std::uint64_t model){const auto& rows=f.identity->rows;
        const auto i=std::lower_bound(rows.begin(),rows.end(),id,[](const auto& a,std::uint64_t b){return a.id<b;});
        return i!=rows.end()&&i->id==id&&i->model==model?&*i:static_cast<const names::Row*>(nullptr);};
    for(const auto& row:f.gear->rows){
        if(row.stock.kind==visual_overlay::Kind::death||row.domain==combat::Domain::companion||
           (row.domain==combat::Domain::host?(!f.host_model||row.model!=f.host_model):!member(row.id,row.model)))return false;
    }
    for(const auto& row:f.motion->rows){
        const auto* name=member(row.id,row.model);
        if(!name||row.engagement!=cycles::Engagement::unknown||row.visible||
           (row.cycle&&name->kind!=(row.cycle->part?AgentKind::stalker:AgentKind::mutant))||
           ((!row.extra.empty()||row.sight)&&name->kind!=AgentKind::stalker))return false;
    } // actual cycle only, not inferred target/AI
    return true;
}
inline constexpr unsigned channel(Op op,std::uint64_t serial)noexcept{return op==Op::snapshot?checkpoint_transfer::detail_channel+lane(serial):checkpoint_transfer::control_channel;}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+32+8+8+4+nr::wire::size;
constexpr std::size_t limit=checkpoint_transfer::packet_limit;
static_assert(header+32+8+6+names::wire::header+page_size*(names::wire::community_row_fixed+names::name_limit)+
    combat::wire::limit+cycles::wire::limit<=limit,"A complete typed detail slice remains bounded");
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='D'&&d[2]==1;}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','D',1,std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put(b,f.request,8);c::put(b,f.serial,8);c::put(b,f.scene,4);
    const auto role=nr::wire::encode(f.role);if(role.size()!=nr::wire::size)return {};b.insert(b.end(),role.begin(),role.end());
    if(f.op==Op::snapshot){
        c::put(b,f.host_model,8);
        const auto append=[&](const Bytes& part){if(part.empty()||part.size()>UINT16_MAX)return false;
            c::put(b,part.size(),2);b.insert(b.end(),part.begin(),part.end());return true;};
        if(!append(names::wire::encode(*f.identity))||!append(combat::wire::encode(*f.gear))||!append(cycles::wire::encode(*f.motion)))return {};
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
        if(r.n<8)return {};f.host_model=r.get(8);
        const auto take=[&]()->std::optional<c::Reader>{if(r.n<2)return {};const auto size=r.get(2);if(!size||size>r.n)return {};
            c::Reader part{r.d,std::size_t(size)};r.d+=size;r.n-=size;return part;};
        const auto np=take();if(!np)return {};f.identity=names::wire::decode(np->d,np->n);
        const auto cp=take();if(!cp)return {};f.gear=combat::wire::decode(cp->d,cp->n);
        const auto mp=take();if(!mp)return {};f.motion=cycles::wire::decode(mp->d,mp->n);
    }
    if(r.n)return {};
    std::copy(d+n-32,d+n,f.tag.begin());if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};
    return f;
}
}
inline bool member(const Presentation& image,std::uint64_t id,std::uint64_t model){
    if(!image.living||!image.roster||!image.roster->complete||!model)return false;
    if(!id)return image.host&&image.host->actor.model==model;
    if(census::life(image.roster,id)!=AgentLife::alive)return false;
    const auto& rows=image.living->rows;
    const auto i=std::lower_bound(rows.begin(),rows.end(),id,[](const auto& a,std::uint64_t b){return a.id<b;});
    return i!=rows.end()&&i->id==id&&i->model==model;
}
class Mirror final{
    // One entry chooses one exact received typed page; missing gear/cycles
    // are explicit and replace older observations for that body. No merging
    // incompatible wire frames into fabricated oversized OV9/10 snapshots.
    struct Entry {
        std::uint64_t model{};std::optional<names::Row> name;
        combat::View gear;cycles::View motion;Clock::time_point received;std::uint64_t serial{};
    };
    std::map<std::uint64_t,Entry> entries_;std::uint64_t sequence_{};
    std::array<std::uint64_t,max_pages> lane_seen_{};
    struct Pending{Frame frame;Clock::time_point received;};
    struct Future{
        std::uint32_t scene{};names::Scope owner{};
        std::array<std::optional<Pending>,max_pages> rows{};
    };
    // Two actual future OY generations may overlap on independent OD
    // lanes, e.g. a delayed parent and a newer complete detail page.
    // Preserve the newer two only; never infer or recreate a missing OY.
    std::array<Future,2> pending_{};
    bool stage(const Frame& f,Clock::time_point now){
        for(auto& bank:pending_)if(bank.scene&&!names::same_owner(bank.owner,f.identity->scope))bank={};
        auto bank=std::find_if(pending_.begin(),pending_.end(),[&](const auto& b){return b.scene==f.scene;});
        if(bank==pending_.end()){
            bank=std::find_if(pending_.begin(),pending_.end(),[](const auto& b){return !b.scene;});
            if(bank==pending_.end()){
                bank=std::min_element(pending_.begin(),pending_.end(),[](const auto& a,const auto& b){return a.scene<b.scene;});
                if(f.scene<bank->scene)return true; // bounded, obsolete even before an actual parent
            }
            *bank={};bank->scene=f.scene;bank->owner=f.identity->scope;
        }
        if(!exact(bank->owner,f.role.scope))return false;
        bank->rows[lane(f.serial)]=Pending{f,now};return true;
    }
    void prune(const std::optional<Presentation>& image){
        for(auto i=entries_.begin();i!=entries_.end();)if(!image||!member(*image,i->first,i->second.model))i=entries_.erase(i);else ++i;
    }
    bool install(const Frame& f,const Presentation& image,Clock::time_point received){
        if(!image.roster||image.roster->sequence!=f.scene||!exact(image.roster->scope,f.role.scope))return false;
        for(const auto& name:f.identity->rows)if(!member(image,name.id,name.model))return false;
        if(f.host_model&&!member(image,0,f.host_model))return false;
        for(const auto& row:f.gear->rows){
            if(!row.id){
                if(!image.host||image.host->actor.cm!=row.cm||image.host->actor.yaw!=row.yaw)return false;
            }else{
                const auto& poses=image.living->rows;
                const auto p=std::lower_bound(poses.begin(),poses.end(),row.id,[](const auto& a,std::uint64_t id){return a.id<id;});
                if(p==poses.end()||p->id!=row.id||p->model!=row.model||p->cm!=row.cm||p->yaw!=row.yaw)return false;
            }
        }
        const auto gear=std::make_shared<const combat::Frame>(*f.gear);
        const auto motion=std::make_shared<const cycles::Frame>(*f.motion);
        const auto current=[&](std::uint64_t id){const auto previous=entries_.find(id);
            return previous==entries_.end()||previous->second.serial<f.serial;};
        // Independent pages can cross. A lower exact ordinal may contribute
        // different rows, but never replace a newer row or refresh its age.
        for(const auto& name:f.identity->rows)if(current(name.id))
            entries_[name.id]=Entry{name.model,name,gear,motion,received,f.serial};
        if(f.host_model&&current(0))entries_[0]=Entry{f.host_model,{},gear,{},received,f.serial};
        return true;
    }
public:
    std::uint64_t sequence()const noexcept{return sequence_;}
    bool seen(std::uint64_t serial)const noexcept{return !serial||serial<=lane_seen_[lane(serial)];}
    // Each OD page has its own sequence lane. Another page's completed
    // fragment cannot displace this one, either in ENet or this mirror.
    // Keep two future OY generations and at most one exact packet per
    // generation/lane; no row appears before its matching complete parent,
    // survives a changed owner or gains new age.
    bool receive(const Frame& f,const std::optional<Presentation>& image,std::uint32_t scene,Clock::time_point now){
        if(!valid(f)||f.op!=Op::snapshot||seen(f.serial))return false;
        if(f.scene==scene&&image){
            prune(image);if(!install(f,*image,now))return false;
        }else if(f.scene>scene){
            if(image&&image->roster&&!names::same_owner(image->roster->scope,f.identity->scope))return false;
            if(!stage(f,now))return false;
        }
        // Old/unavailable parent does not refresh presentation. Consume the
        // exact lane's ordinal while remembering the highest overall receipt.
        lane_seen_[lane(f.serial)]=f.serial;sequence_=(std::max)(sequence_,f.serial);return true;
    }
    bool on_scene(const std::optional<Presentation>& image,std::uint32_t scene,Clock::time_point now){
        prune(image);
        if(!image||!image->roster||!image->roster->complete){pending_={};return true;}
        for(auto& bank:pending_){
            if(!bank.scene)continue;
            if(!names::same_owner(bank.owner,image->roster->scope)){bank={};continue;}
            if(bank.scene>scene)continue;
            auto pending=std::move(bank.rows);const auto generation=bank.scene;bank={};
            if(generation==scene)for(const auto& row:pending){
                if(!row||now<row->received||now-row->received>=std::chrono::milliseconds(name_ttl_ms))continue;
                if(!install(row->frame,*image,row->received))return false;
            }
        }
        return true;
    }
    bool apply(const Frame& f,const Presentation& image,Clock::time_point now){
        return image.roster&&receive(f,image,image.roster->sequence,now);
    }
    std::shared_ptr<const DetailProjection> fresh(const Presentation& image,Clock::time_point now)const{
        if(!image.roster||!sequence_)return {};
        DetailProjection out;out.serial=sequence_;
        auto ids=std::make_shared<names::Image>(names::Image{image.roster->scope,image.roster->sequence,{}});
        for(const auto& [id,row]:entries_){
            if(!member(image,id,row.model)||now<row.received)continue;
            const auto age=std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-row.received).count());
            if(age<name_ttl_ms&&row.name)ids->rows.push_back(*row.name);
            if(age<combat::view_ttl_ms&&row.gear){
                const auto shown=combat::presentation(row.gear,age);
                if(combat::match(shown,id?combat::Domain::npc:combat::Domain::host,id,row.model))out.combat.emplace(id,shown);
            }
            if(row.motion&&age+row.motion->source_age_ms<cycles::cycle_ttl_ms&&cycles::match(row.motion,id,row.model))
                out.cycles.emplace(id,CyclePresentation{row.motion,std::uint16_t(age+row.motion->source_age_ms)});
        }
        out.names=std::move(ids);return std::make_shared<const DetailProjection>(std::move(out));
    }
};
}
