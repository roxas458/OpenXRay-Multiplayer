#pragma once
#include "oxrmp/native_npc_identity.hpp"
#include "oxrmp/visual_overlay.hpp"
#include "oxrmp/observer_scene.hpp"
#include <map>

namespace oxrmp::native_combat {
// OV9: closed, explicitly subscribed actual native render observations.
// This wire contains no requests for fire/aim/reload, stock packets, hits,
// damage, ammo, sound names, asset paths, or actor spawn. Subject IDs are
// separate render/canonical domains, never native stock IDs.
using Scope=native_npc_identity::Scope;
using native_npc_identity::same_owner;
using Stock=visual_overlay::StockState;
using Kind=visual_overlay::Kind;
constexpr std::size_t max_rows=12;
constexpr std::uint16_t source_ttl_ms=400,view_ttl_ms=500,shot_ttl_ms=350;
constexpr std::size_t shot_queue_limit=64;
enum class Domain:std::uint8_t {host,npc,companion};
struct Row {
    Domain domain{};std::uint64_t id{},birth{},role{},step{},model{},held{};Stock stock{};
    std::uint8_t addons{};std::array<std::int32_t,3> cm{};std::int16_t yaw{};
    auto key()const{return std::tie(domain,id);}
    bool operator==(const Row& x)const{return std::tie(domain,id,birth,role,step,model,held,stock,addons,cm,yaw)==
        std::tie(x.domain,x.id,x.birth,x.role,x.step,x.model,x.held,x.stock,x.addons,x.cm,x.yaw);}
};
using Rows=std::vector<Row>;
// Timed render-only heartbeats need not retransmit stationary companions
// for every physics step. The decoder still receives the true newer step
// on the next heartbeat; no row age is renewed by this comparison.
inline bool same_visual_state(const Rows& previous,const Rows& current){
    if(previous.size()!=current.size())return false;
    for(std::size_t n=0;n<current.size();++n){
        auto prior=previous[n];const auto& next=current[n];
        if(prior.domain==Domain::companion&&next.domain==Domain::companion&&prior.stock.kind==Kind::idle&&next.stock.kind==Kind::idle){
            if(next.step<prior.step)return false;
            prior.step=next.step;
        }
        if(!(prior==next))return false;
    }
    return true;
}
namespace wire {
constexpr std::size_t header=87,width=84,legacy_limit=header+max_rows*(width+2);
constexpr std::size_t phase_mask_width=2,phase_width=6,phase_limit=legacy_limit+phase_mask_width+max_rows*phase_width;
constexpr std::size_t mount_mask_width=2,mount_width=19,mount_limit=1199,limit=mount_limit;
static_assert(max_rows<=phase_mask_width*8&&max_rows<=mount_mask_width*8&&phase_limit<=limit&&limit<1200,
    "All OV9 snapshot formats remain one bounded scene receipt");
inline std::size_t mounted_row_size(const Row& r)noexcept{
    return width+2+(r.stock.reload_phase?phase_width:0)+(r.stock.weapon_mount?mount_width:0);
}
}
inline bool valid(const Row& r){
    if(r.domain>Domain::companion||!r.model||r.stock.kind>Kind::aim||r.stock.health>1000||r.addons>7||
       r.yaw<-18000||r.yaw>18000||!std::all_of(r.cm.begin(),r.cm.end(),[](auto n){return n>=-100000000&&n<=100000000;}))return false;
    if(r.stock.reload_phase&&(!visual_overlay::valid(*r.stock.reload_phase)||r.stock.kind!=Kind::reload||!r.stock.clip||r.domain!=Domain::npc))return false;
    if(r.stock.weapon_mount&&(!visual_overlay::valid(*r.stock.weapon_mount)||r.domain!=Domain::npc||!r.held||r.stock.kind==Kind::death))return false;
    if((r.domain==Domain::host&&r.id)||(r.domain!=Domain::host&&!r.id))return false;
    if(r.domain==Domain::companion){if(!r.birth||!r.role||!r.step||r.stock.kind==Kind::death)return false;}
    else if(r.birth||r.role||r.step)return false;
    if(r.stock.kind==Kind::death)return r.domain==Domain::npc&&!r.stock.health&&!r.held&&!r.stock.held_model&&!r.addons&&!r.stock.zoom&&r.stock.clip;
    if(!r.stock.health||bool(r.held)!=bool(r.stock.held_model)||(!r.held&&(r.addons||r.stock.zoom)))return false;
    if(r.stock.kind==Kind::idle)return !r.stock.clip;
    if(!r.held)return false;
    // Real action state may exist without an active/locally matched clip. It
    // must not synthesize an animation or new firing/reload event.
    return r.stock.kind!=Kind::aim||r.stock.zoom;
}
// Observations are bounded to the recipient's current verified native body.
// The renderer admits bodies within 150m; a 10m margin covers the camera
// eye and interpolation. Active nearby combat cannot be displaced by low-ID
// distant actors. Keep the existing host/managed-peer priority within range.
inline Rows recipient_rows(Rows rows,const std::array<std::int32_t,3>& own,bool mounted=false){
    const auto distance=[&](const Row& row){double sq=0.;for(unsigned axis=0;axis<3;++axis){const auto d=double(row.cm[axis])-own[axis];sq+=d*d;}return sq;};
    rows.erase(std::remove_if(rows.begin(),rows.end(),[&](const Row& row){return distance(row)>16000.*16000.;}),rows.end());
    const auto rank=[&](const Row& row){return std::tuple(row.domain==Domain::npc,row.stock.kind==Kind::idle,distance(row),row.key());};
    std::sort(rows.begin(),rows.end(),[&](const Row& a,const Row& b){return rank(a)<rank(b);});
    if(rows.size()>max_rows)rows.resize(max_rows);
    if(mounted){
        // Keep the nearest ranked whole source prefix; never silently
        // discard an observed back mount while keeping a fake hand row.
        std::size_t bytes=wire::header+wire::phase_mask_width+wire::mount_mask_width,keep=0;
        for(const auto& row:rows){const auto size=wire::mounted_row_size(row);
            if(size>wire::mount_limit-bytes)break;bytes+=size;++keep;
        }
        rows.resize(keep);
    }
    std::sort(rows.begin(),rows.end(),[](const Row& a,const Row& b){return a.key()<b.key();});
    return rows;
}
inline std::optional<Row> from_world(const visual_overlay::Row& r){
    if(!visual_overlay::valid(r)||!r.actual||(r.held&&!r.addons_known))return {};
    Row out{r.id?Domain::npc:Domain::host,r.id,0,0,0,r.model,r.held,*r.actual,r.addons,r.cm,r.yaw};
    if((r.kind==Kind::death)!=(out.stock.kind==Kind::death))return {};
    return valid(out)?std::optional<Row>(out):std::nullopt;
}
// Native host-only source. The Endpoint independently matches its actual
// unretired subject role/grant/solved body and exact native actor identity.
// Not a serializable player row or a client-authored event.
struct ManagedSample {
    observer_control::Lease lease;native_guest_actor::Observation actor;
    std::uint64_t step{},model{},held{};Stock stock{};std::uint8_t addons{};
    std::uint16_t native_item{}; // actual local active item only; never appears in OV9 Row
};
inline std::optional<visual_overlay::Row> overlay(const Row& r){
    if(!valid(r))return {};
    visual_overlay::Row out{r.id,r.model,r.held,r.stock.clip,r.cm,r.yaw,r.stock.kind,bool(r.held),r.addons,r.stock};
    if(!r.stock.clip)out.kind=Kind::idle; // no inferred animation: real prop only
    return out; // local renderer only; legacy valid()/wire rejects Kind::aim
}
enum class Op:std::uint8_t {subscribe=1,snapshot=2,withdraw=3,subscribe_timed=4,timed_snapshot=5,subscribe_shots=6,shot_receipt=7,subscribe_shots_latest=8,latest_shot_receipt=9,subscribe_reload_phase=10,reload_phase_snapshot=11,subscribe_weapon_mount=12,weapon_mount_snapshot=13};
inline bool subscription(Op op){return op==Op::subscribe||op==Op::subscribe_timed||op==Op::subscribe_shots||op==Op::subscribe_shots_latest||op==Op::subscribe_reload_phase||op==Op::subscribe_weapon_mount;}
inline bool weapon_mount_snapshot(Op op){return op==Op::weapon_mount_snapshot;}
inline bool reload_phase_snapshot(Op op){return op==Op::reload_phase_snapshot||weapon_mount_snapshot(op);}
inline bool timed_snapshot(Op op){return op==Op::timed_snapshot||reload_phase_snapshot(op);}
// Six independent read-only negotiation lanes. Sending a packet is not
// an observed host capability. A current timed image subsumes legacy base;
// an actual latest receipt subsumes the reliable fallback, but no snapshot
// alone proves shot presentation was requested. Never retry a shot itself.
class SubscribeRetry final{
    struct Attempt{unsigned count{};std::uint64_t at{};};
    std::array<Attempt,6> attempts_{};unsigned seen_{};bool retired_{};
    static constexpr unsigned lane(Op op){
        return op==Op::subscribe?0u:op==Op::subscribe_timed?1u:op==Op::subscribe_shots_latest?2u:op==Op::subscribe_shots?3u:op==Op::subscribe_reload_phase?4u:op==Op::subscribe_weapon_mount?5u:6u;
    }
public:
    bool due(Op op,std::uint64_t now)const noexcept{
        const auto i=lane(op);if(retired_||i>=attempts_.size()||(seen_&(1u<<i)))return false;
        const auto& a=attempts_[i];return a.count<4&&(!a.count||(now>=a.at&&now-a.at>=700));
    }
    void sent(Op op,std::uint64_t now)noexcept{
        if(!due(op,now))return;auto& a=attempts_[lane(op)];++a.count;a.at=now;
    }
    void observe(Op accepted)noexcept{
        if(retired_)return;
        switch(accepted){
            case Op::snapshot:seen_|=1u;break;
            case Op::timed_snapshot:seen_|=3u;break;
            case Op::reload_phase_snapshot:seen_|=19u;break;
            case Op::weapon_mount_snapshot:seen_|=51u;break;
            case Op::shot_receipt:seen_|=8u;break;
            case Op::latest_shot_receipt:seen_|=12u;break;
            case Op::withdraw:retired_=true;break;
            default:break;
        }
    }
};
struct Frame {Op op;Scope scope;std::uint32_t sequence{};Rows rows;std::vector<std::uint16_t> source_age_ms{};std::uint16_t local_residence_ms{};};
inline bool valid(const Frame& f){
    if(!native_npc_identity::valid(f.scope)||f.local_residence_ms>=view_ttl_ms||(!reload_phase_snapshot(f.op)&&f.local_residence_ms))return false;
    if(subscription(f.op))return !f.sequence&&f.rows.empty()&&f.source_age_ms.empty();
    if(f.op==Op::withdraw)return f.sequence&&f.rows.empty()&&f.source_age_ms.empty();
    if((f.op!=Op::snapshot&&!timed_snapshot(f.op))||!f.sequence||f.rows.size()>max_rows)return false;
    if(timed_snapshot(f.op)){
        if(f.source_age_ms.size()!=f.rows.size()||std::any_of(f.source_age_ms.begin(),f.source_age_ms.end(),[](auto n){return n>=source_ttl_ms;}))return false;
    }else if(!f.source_age_ms.empty())return false;
    std::size_t mounted_bytes=wire::header+wire::phase_mask_width+wire::mount_mask_width;
    for(std::size_t i=0;i<f.rows.size();++i){const auto& r=f.rows[i];if(!valid(r)||(r.stock.reload_phase&&!reload_phase_snapshot(f.op))||
        (r.stock.weapon_mount&&!weapon_mount_snapshot(f.op))||(i&&!(f.rows[i-1].key()<r.key()))||(r.domain==Domain::companion&&r.id==f.scope.grant))return false;
        if(weapon_mount_snapshot(f.op)){mounted_bytes+=wire::mounted_row_size(r);if(mounted_bytes>wire::mount_limit)return false;}
    }
    return true;
}
// A separate actual stock projectile creation receipt. No impact, direction,
// damage, ammo, trigger, native object ID or stock fire packet is transported.
// First implementation admits only ordinary stock story/NPC sources.
struct Shot {Domain domain{};std::uint64_t id{},serial{},model{},held{},held_model{},clip{};
    std::uint8_t addons{};std::array<std::int32_t,3> cm{};std::uint16_t source_age_ms{};};
using ShotRows=std::vector<Shot>;
// An optional disposable presentation receipt names the precise timed
// snapshot from which its active held/clip state can be rendered. Zero
// keeps the deployed reliable observation byte-for-byte unchanged.
struct ShotReceipt {Scope scope;Shot shot;std::uint32_t snapshot_sequence{};};
inline bool valid(const Shot& shot){
    return (shot.domain==Domain::host||shot.domain==Domain::npc)&&((shot.domain==Domain::host)==(shot.id==0))&&
        shot.serial&&shot.model&&shot.held==section_id("wpn_pm")&&shot.held_model&&shot.addons<=7&&shot.source_age_ms<shot_ttl_ms&&
        std::all_of(shot.cm.begin(),shot.cm.end(),[](auto n){return n>=-100000000&&n<=100000000;});
}
inline bool valid(const ShotReceipt& event){return native_npc_identity::valid(event.scope)&&valid(event.shot);}
// Even a genuine shot cannot invent an animation: only an actual observed
// clip which still agrees with the exact current held model and fire state.
inline bool shot_subject(const Row& row,const Shot& shot){
    return valid(row)&&valid(shot)&&row.domain==shot.domain&&row.id==shot.id&&row.model==shot.model&&row.held==shot.held&&
        row.stock.held_model==shot.held_model&&row.addons==shot.addons&&row.stock.kind==Kind::fire&&(!shot.clip||row.stock.clip==shot.clip);
}
inline bool matches_shot(const Row& row,const Shot& shot){return shot.clip&&shot_subject(row,shot);}

inline std::uint64_t matching_shot(const Row* row,const ShotRows& shots){
    std::uint64_t serial=0;if(row)for(const auto& shot:shots)if(matches_shot(*row,shot))serial=(std::max)(serial,shot.serial);return serial;
}
namespace wire {
namespace c=bootstrap::wire::codec;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==9;}
inline Bytes encode(const Frame& f){
    if(!valid(f)||f.local_residence_ms)return {};
    const auto& s=f.scope;Bytes b{'O','V',9,std::uint8_t(f.op)};c::put_token(b,s.token);c::put(b,s.grant,8);c::put(b,s.world,4);c::put(b,s.actor_sequence,4);c::put(b,f.sequence,4);
    c::put(b,s.identity.id,2);c::put(b,s.identity.native_client,4);c::put(b,s.identity.birth,8);for(auto x:s.identity.member)c::put(b,x,8);
    c::put(b,f.rows.size(),1);
    for(const auto& r:f.rows){c::put(b,std::uint8_t(r.domain),1);for(auto v:{r.id,r.birth,r.role,r.step,r.model,r.held,r.stock.held_model,r.stock.clip})c::put(b,v,8);
        for(auto v:r.cm){c::put(b,std::uint32_t(v),4);}
        c::put(b,std::uint16_t(r.yaw),2);c::put(b,r.stock.health,2);c::put(b,std::uint8_t(r.stock.kind),1);c::put(b,r.addons,1);c::put(b,r.stock.zoom?1:0,1);}
    if(timed_snapshot(f.op))for(const auto age:f.source_age_ms)c::put(b,age,2);
    if(reload_phase_snapshot(f.op)){
        std::uint16_t present=0;
        for(std::size_t i=0;i<f.rows.size();++i)if(f.rows[i].stock.reload_phase)present|=std::uint16_t(1u<<i);
        c::put(b,present,phase_mask_width);
        for(const auto& row:f.rows)if(row.stock.reload_phase){const auto& p=*row.stock.reload_phase;
            c::put(b,p.at_ms,2);c::put(b,p.total_ms,2);
            c::put(b,std::uint16_t(p.speed_milli|((p.part-1u)<<13)),2);
        }
    }
    if(weapon_mount_snapshot(f.op)){
        std::uint16_t present=0;
        for(std::size_t i=0;i<f.rows.size();++i)if(f.rows[i].stock.weapon_mount)present|=std::uint16_t(1u<<i);
        c::put(b,present,mount_mask_width);
        for(const auto& row:f.rows)if(row.stock.weapon_mount){const auto& m=*row.stock.weapon_mount;
            c::put(b,m.rig,8);c::put(b,m.offset,8);c::put(b,m.right,1);c::put(b,m.support,1);c::put(b,m.strapped?1:0,1);
        }
    }
    return b.size()<=limit?std::move(b):Bytes{};
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>limit||d[3]<1||d[3]>13||d[3]==7||d[3]==9)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}},std::uint32_t(r.get(4)),{}};
    auto& i=f.scope.identity;i.id=std::uint16_t(r.get(2));i.native_client=std::uint32_t(r.get(4));i.birth=r.get(8);for(auto& x:i.member)x=r.get(8);
    const bool timed=timed_snapshot(f.op),phased=reload_phase_snapshot(f.op),mounted=weapon_mount_snapshot(f.op);
    const auto count=r.get(1);if(count>max_rows)return {};
    const auto base=count*(width+(timed?2:0));
    if((!phased&&r.n!=base)||(phased&&r.n<base+phase_mask_width+(mounted?mount_mask_width:0)))return {};
    for(std::size_t n=0;n<count;++n){Row x;x.domain=Domain(r.get(1));x.id=r.get(8);x.birth=r.get(8);x.role=r.get(8);x.step=r.get(8);x.model=r.get(8);x.held=r.get(8);x.stock.held_model=r.get(8);x.stock.clip=r.get(8);
        for(auto& p:x.cm){const auto u=r.get(4);p=std::int32_t(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}const auto yaw=r.get(2);x.yaw=std::int16_t(yaw<=INT16_MAX?int(yaw):int(yaw)-65536);
        x.stock.health=std::uint16_t(r.get(2));x.stock.kind=Kind(r.get(1));x.addons=std::uint8_t(r.get(1));const auto zoom=r.get(1);if(zoom>1)return {};x.stock.zoom=zoom!=0;f.rows.push_back(x);}
    if(timed)for(std::size_t i=0;i<count;++i)f.source_age_ms.push_back(std::uint16_t(r.get(2)));
    if(phased){
        const auto mask=r.get(phase_mask_width);
        if(mask>>count)return {};
        for(std::size_t i=0;i<count;++i)if(mask&(1u<<i)){
            if(r.n<phase_width)return {};
            visual_overlay::ReloadPhase p;
            p.at_ms=std::uint16_t(r.get(2));p.total_ms=std::uint16_t(r.get(2));const auto packed=r.get(2);
            if(packed&0x8000u)return {};
            p.speed_milli=std::uint16_t(packed&0x1fffu);p.part=std::uint8_t((packed>>13)+1u);
            if(!visual_overlay::valid(p))return {};
            f.rows[i].stock.reload_phase=p;
        }
    }
    if(mounted){
        if(r.n<mount_mask_width)return {};
        const auto mask=r.get(mount_mask_width);if(mask>>count)return {};
        for(std::size_t i=0;i<count;++i)if(mask&(1u<<i)){
            if(r.n<mount_width)return {};
            visual_overlay::WeaponMount m{r.get(8),r.get(8),std::uint8_t(r.get(1)),std::uint8_t(r.get(1)),false};
            const auto back=r.get(1);if(back>1)return {};m.strapped=back!=0;
            if(!visual_overlay::valid(m))return {};
            f.rows[i].stock.weapon_mount=m;
        }
    }
    return !r.n&&valid(f)?std::optional<Frame>(std::move(f)):std::nullopt;
}
constexpr std::size_t shot_size=header-5+64; // common scope, no frame sequence/count, one exact event
constexpr std::size_t latest_shot_size=shot_size+4;
inline bool latest_shot_prefix(const std::uint8_t* d,std::size_t n){return prefix(d,n)&&n>=4&&d[3]==std::uint8_t(Op::latest_shot_receipt);}
inline bool shot_prefix(const std::uint8_t* d,std::size_t n){return latest_shot_prefix(d,n)||(prefix(d,n)&&n>=4&&d[3]==std::uint8_t(Op::shot_receipt));}
inline Bytes encode(const ShotReceipt& event){
    if(!valid(event))return {};
    const auto& s=event.scope;const auto& shot=event.shot;Bytes b{'O','V',9,std::uint8_t(event.snapshot_sequence?Op::latest_shot_receipt:Op::shot_receipt)};
    c::put_token(b,s.token);c::put(b,s.grant,8);c::put(b,s.world,4);c::put(b,s.actor_sequence,4);
    c::put(b,s.identity.id,2);c::put(b,s.identity.native_client,4);c::put(b,s.identity.birth,8);for(auto x:s.identity.member)c::put(b,x,8);
    c::put(b,std::uint8_t(shot.domain),1);for(auto x:{shot.id,shot.serial,shot.model,shot.held,shot.held_model,shot.clip})c::put(b,x,8);
    c::put(b,shot.addons,1);for(auto x:shot.cm)c::put(b,std::uint32_t(x),4);c::put(b,shot.source_age_ms,2);
    if(event.snapshot_sequence)c::put(b,event.snapshot_sequence,4);
    return b.size()==(event.snapshot_sequence?latest_shot_size:shot_size)?b:Bytes{};
}
inline std::optional<ShotReceipt> shot(const std::uint8_t* d,std::size_t n){
    const bool latest=latest_shot_prefix(d,n);
    if(!shot_prefix(d,n)||n!=(latest?latest_shot_size:shot_size))return {};
    c::Reader r{d+4,n-4};ShotReceipt event{{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}},{}};
    auto& owner=event.scope.identity;owner.id=std::uint16_t(r.get(2));owner.native_client=std::uint32_t(r.get(4));owner.birth=r.get(8);for(auto& x:owner.member)x=r.get(8);
    auto& shot=event.shot;shot.domain=Domain(r.get(1));shot.id=r.get(8);shot.serial=r.get(8);shot.model=r.get(8);shot.held=r.get(8);shot.held_model=r.get(8);shot.clip=r.get(8);
    shot.addons=std::uint8_t(r.get(1));for(auto& x:shot.cm){const auto u=r.get(4);x=std::int32_t(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}
    shot.source_age_ms=std::uint16_t(r.get(2));if(latest){event.snapshot_sequence=std::uint32_t(r.get(4));if(!event.snapshot_sequence)return {};}
    return !r.n&&valid(event)?std::optional<ShotReceipt>(event):std::nullopt;
}
}
using View=std::shared_ptr<const Frame>;
inline const Row* match(const View& view,Domain domain,std::uint64_t id,std::uint64_t model){
    if(!view||!model)return nullptr;
    const auto key=std::tie(domain,id);const auto it=std::lower_bound(view->rows.begin(),view->rows.end(),key,[](const Row& r,const auto& k){return r.key()<k;});
    return it!=view->rows.end()&&it->key()==key&&it->model==model?&*it:nullptr;
}
// Only the exact already published timed snapshot can display a disposable
// event. A reliable snapshot may arrive after its unrelated unreliable
// event; keep numeric readback hidden until that exact anchor is current.
// A newer snapshot, expired row, changed holder/clip or withdrawn source
// cannot revive an earlier discharge even if the same model later reappears.
inline bool anchored_shot(const View& view,const ShotReceipt& event){
    if(!event.snapshot_sequence)return true; // deployed legacy reliable readback
    if(!view||!timed_snapshot(view->op)||event.snapshot_sequence!=view->sequence||
       !same_owner(event.scope,view->scope)||event.scope.actor_sequence!=view->scope.actor_sequence)return false;
    const auto* row=match(view,event.shot.domain,event.shot.id,event.shot.model);
    return row&&shot_subject(*row,event.shot);
}
inline View empty_timed(const View& view){
    if(!view||!timed_snapshot(view->op)||!valid(*view))return {};
    if(view->rows.empty())return view;
    return std::make_shared<const Frame>(Frame{view->op,view->scope,view->sequence,{},{}});
}
// Preserve the known age of the actual source before it entered ENet. This
// does not estimate an unknown one-way transit time. A delayed reliable
// repair cannot grant a wholly new 500 ms presentation lifetime. Preserve
// an explicit empty timed view on expiry: falling back to the separate old
// ON animation cache would otherwise replay the very observation we hid.
inline View presentation(const View& view,std::uint64_t elapsed_ms){
    if(!view||!valid(*view))return {};
    if(!timed_snapshot(view->op))return elapsed_ms<view_ttl_ms?view:View{};
    const auto fresh_age=[&](std::uint16_t age){return elapsed_ms<std::uint64_t(view_ttl_ms)-age;};
    // Keep old projection allocation behavior. A phased row needs the
    // actual local residence even if all rows are still fresh.
    const bool phase=reload_phase_snapshot(view->op)&&std::any_of(view->rows.begin(),view->rows.end(),[](const auto& row){return bool(row.stock.reload_phase);});
    if(!phase&&std::all_of(view->source_age_ms.begin(),view->source_age_ms.end(),fresh_age))return view;
    Frame fresh{view->op,view->scope,view->sequence,{},{}};
    if(phase&&elapsed_ms<view_ttl_ms)fresh.local_residence_ms=std::uint16_t(elapsed_ms);
    for(std::size_t i=0;i<view->rows.size();++i)if(fresh_age(view->source_age_ms[i])){
        fresh.rows.push_back(view->rows[i]);fresh.source_age_ms.push_back(view->source_age_ms[i]);
    }
    return std::make_shared<const Frame>(std::move(fresh));
}
// A phase belongs to the exact current snapshot row and its original
// source age; presentation adds local residence, never guessed transit.
inline std::optional<std::uint16_t> reload_phase_age(const View& view,const Row* current){
    if(!view||!current||!reload_phase_snapshot(view->op)||!valid(*view))return {};
    for(std::size_t i=0;i<view->rows.size();++i)if(&view->rows[i]==current&&current->stock.reload_phase){
        const auto age=unsigned(view->source_age_ms[i])+view->local_residence_ms;
        if(age<view_ttl_ms)return std::uint16_t(age);
    }
    return {};
}
inline std::optional<visual_overlay::Row> renderer_overlay(const View& view,const Row* current){
    if(!current)return {};
    auto result=overlay(*current);
    if(result)if(const auto age=reload_phase_age(view,current)){
        result->reload_phase_sequence=view->sequence;result->reload_phase_age_ms=*age;
    }
    return result;
}
inline std::optional<visual_overlay::Frame> timed_deaths(const View& view){
    if(!view||!timed_snapshot(view->op)||!valid(*view))return {};
    visual_overlay::Frame deaths{view->scope.token,view->scope.grant,view->sequence,{}};
    for(const auto& row:view->rows)if(row.domain==Domain::npc&&row.stock.kind==Kind::death){
        if(auto exact=overlay(row))deaths.rows.push_back(std::move(*exact));
    }
    return deaths; // even an empty timed projection suppresses legacy fallback
}
class Mirror final {
    struct Subject{std::uint64_t birth{},role{},step{};};
    View view_;std::optional<Scope> scope_;std::uint32_t sequence_{};bool retired_=false,timed_=false,phased_=false,mounted_=false;
    std::map<std::uint64_t,Subject> subjects_; // bounded across transient withdrawals of rows
public:
    bool apply(const native_guest_actor::View& own,const Frame& f){
        if(retired_||!valid(f)||f.local_residence_ms||subscription(f.op)||(timed_&&f.op==Op::snapshot)||(phased_&&!reload_phase_snapshot(f.op)&&f.op!=Op::withdraw)||(mounted_&&!weapon_mount_snapshot(f.op)&&f.op!=Op::withdraw)||f.sequence<=sequence_||!native_npc_identity::matches(own,f.scope)||
           (scope_&&(!same_owner(*scope_,f.scope)||f.scope.actor_sequence<scope_->actor_sequence)))return false;
        auto next=subjects_;for(const auto& r:f.rows)if(r.domain==Domain::companion){const auto it=next.find(r.id);
            if(it!=next.end()&&(it->second.birth!=r.birth||it->second.role!=r.role||r.step<it->second.step))return false;
            if(it==next.end()&&next.size()>=256)return false;
            next[r.id]={r.birth,r.role,r.step};}
        subjects_=std::move(next);scope_=f.scope;sequence_=f.sequence;timed_=timed_||timed_snapshot(f.op);phased_=phased_||reload_phase_snapshot(f.op);mounted_=mounted_||weapon_mount_snapshot(f.op);
        if(f.op==Op::withdraw){
            // Explicit timed retirement also owns the empty presentation;
            // do not let an independent legacy cache recreate the clip.
            if(timed_)view_=std::make_shared<const Frame>(Frame{mounted_?Op::weapon_mount_snapshot:phased_?Op::reload_phase_snapshot:Op::timed_snapshot,f.scope,f.sequence,{},{}});
            else view_.reset();
            retired_=true;
        }else view_=std::make_shared<const Frame>(f);
        return true;
    }
    bool timed()const noexcept{return timed_;}
    bool phased()const noexcept{return phased_;}
    bool mounted()const noexcept{return mounted_;}
    std::uint32_t sequence()const noexcept{return sequence_;}
    const View& view()const noexcept{return view_;}
};
}
