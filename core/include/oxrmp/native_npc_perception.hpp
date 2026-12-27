#pragma once
#include "oxrmp/native_npc_identity.hpp"
#include "oxrmp/visual_overlay.hpp"
#include "oxrmp/corpse_pose.hpp"
#include <chrono>
namespace oxrmp::native_npc_perception {
// OV10: observed selected target and actual native visual memory only. Never
// a command to force an enemy, rerun AI, damage, or admit a player. A missing
// row is unknown (not proof that an NPC is idle or unable to see anyone).
using Scope=native_npc_identity::Scope;
using native_npc_identity::same_owner;
using Clock=std::chrono::steady_clock;
using native_guest_actor::GameIdentity;
constexpr std::size_t max_rows=32;
constexpr std::uint64_t ttl_ms=1000;
enum class Target:std::uint8_t {none,story,other,managed,unknown};
enum class Engagement:std::uint8_t {none,story,other,self,unknown};
// OV10 cycle extension: actual native base-channel stock animation on an
// alive canonical mutant or exact authored stalker part. A local name hash identifies the installed
// cycle; never a supplied file path, animation event or gameplay command.
struct CreatureCycle {
    std::uint64_t clip{};std::uint16_t at_ms{},total_ms{},speed_milli{};bool stop{};std::uint8_t part{};bool grouped{}; // 0=creature full body, 1..4=actual authored stalker partition; grouped=stock script/global non-head part
    bool operator==(const CreatureCycle& b)const{return std::tie(clip,at_ms,total_ms,speed_milli,stop,part,grouped)==std::tie(b.clip,b.at_ms,b.total_ms,b.speed_milli,b.stop,b.part,b.grouped);}
};
inline bool valid(const CreatureCycle& c){return c.clip&&c.total_ms>=34&&c.total_ms<=60000&&c.at_ms<=c.total_ms&&c.speed_milli<=8000&&c.part<=visual_overlay::part_limit&&(!c.grouped||c.part);}
inline std::uint64_t creature_clip(std::string_view local){const auto name=visual_overlay::clip_name(local);return name.empty()?0:model_id(name);}
inline std::optional<CreatureCycle> capture_cycle(std::uint64_t clip,float at,float total,float speed,bool stop,std::uint8_t part=0,bool grouped=false){
    if(!std::isfinite(at)||!std::isfinite(total)||!std::isfinite(speed)||at<0.f||total<.034f||total>60.f||at>total||speed<0.f||speed>8.f)return {};
    CreatureCycle c{clip,std::uint16_t(std::lround(at*1000.f)),std::uint16_t(std::lround(total*1000.f)),std::uint16_t(std::lround(speed*1000.f)),stop,part,grouped};
    return valid(c)?std::optional<CreatureCycle>(c):std::nullopt;
}
constexpr std::uint16_t cycle_ttl_ms=500; // source age plus local residence; no renewed animation on stale traffic
// Visual-only bounded correction from known source residence plus actual
// observed native speed. The local rig supplies the pinned usable length
// (timeTotal - SAMPLE_SPF - EPS); no guessed network transit or gameplay time.
inline std::optional<float> advance_phase(const CreatureCycle& c,float usable,std::uint16_t known_age_ms){
    if(!valid(c)||!std::isfinite(usable)||usable<=0.f||known_age_ms>=cycle_ttl_ms)return {};
    const float speed=float(c.speed_milli)/1000.f,phase=float(c.at_ms)/1000.f;
    if(phase>usable+.001f||(!c.stop&&speed*.066f>usable))return {};
    const float advanced=(std::min)(usable,phase)+speed*float(known_age_ms)/1000.f;
    return c.stop?(std::min)(usable,advanced):advanced>usable?std::fmod(advanced,usable):advanced;
}
// Only local renderer phase correction; a new authoritative clip still
// starts from its exact known phase. Monotone same finite source phase must
// not rewind an existing action just because a packet's local residence is
// smaller. A genuine lower native sampled source phase (not estimated age)
// identifies a new same-clip playback and may re-anchor it. Ordinary looping
// locomotion is phase-corrected by at most one small native update, avoiding
// abrupt repeated limb jumps at packet jitter. No animation/game callbacks.
struct PhaseCorrection {float phase{};bool exact{};};
inline std::optional<PhaseCorrection> pace_phase(const CreatureCycle& current,const std::optional<CreatureCycle>& prior,
                                                float usable,float local,float desired)noexcept{
    if(!valid(current)||!std::isfinite(usable)||usable<=0.f||!std::isfinite(local)||local<0.f||local>usable+.001f||
       !std::isfinite(desired)||desired<0.f||desired>usable)return {};
    local=(std::min)(usable,local);
    if(!prior||prior->clip!=current.clip||prior->part!=current.part||prior->grouped!=current.grouped||
       prior->stop!=current.stop||prior->total_ms!=current.total_ms)return PhaseCorrection{desired,true};
    if(!valid(*prior))return {};
    if(current.stop){
        const bool source_reset=unsigned(current.at_ms)+2u<prior->at_ms;
        if(source_reset||desired>local)return PhaseCorrection{desired,true};
        return PhaseCorrection{local,false}; // never replay an earlier ordinary finite phase from arrival jitter
    }
    float delta=std::remainder(desired-local,usable); // shortest circular correction
    if(std::abs(std::abs(delta)-usable*.5f)<.000001f)delta=usable*.5f;
    if(std::abs(delta)<=.002f)return PhaseCorrection{local,false};
    const float speed=float(current.speed_milli)/1000.f;
    const float max_correction=(std::min)(usable*.125f,(std::max)(.008f,speed*.033f));
    if(std::abs(delta)<=max_correction)return PhaseCorrection{desired,true};
    float moved=local+std::clamp(delta,-max_correction,max_correction);
    if(moved<0.f)moved+=usable;else if(moved>usable)moved-=usable;
    return PhaseCorrection{moved,false}; // partial correction still gets ordinary stock UpdateTracks
}
// Optional additional ordinary stalker pairs (torso/head). The existing
// primary is still the actual leg/creature cycle for deployed projections.
// Never overlap authored partitions or mix the one full creature with parts.
using ExtraCycles=std::vector<CreatureCycle>;
constexpr std::size_t max_extra_cycles=2;
constexpr std::size_t max_global_extra=3;
// A scripted/global group is the real selected body motion on all actual
// non-head partitions plus one actual ordinary head cycle, not a local
// inference from names or a set of independently authorized body actions.
inline bool valid_group(const CreatureCycle& primary,const ExtraCycles& extra){
    if(!primary.grouped||!primary.part||extra.empty()||extra.size()>max_global_extra)return false;
    unsigned heads=0;
    for(const auto& cycle:extra){
        if(!cycle.grouped){++heads;continue;}
        if(cycle.part<=primary.part||cycle.clip!=primary.clip||cycle.total_ms!=primary.total_ms||cycle.stop!=primary.stop)return false;
    }
    return heads==1;
}
inline bool valid_cycles(const std::optional<CreatureCycle>& primary,const ExtraCycles& extra){
    if((primary&&!valid(*primary))||extra.size()>(primary&&primary->grouped?max_global_extra:max_extra_cycles)||(primary&&!primary->part&&!extra.empty()))return false;
    std::uint8_t last=0;
    for(const auto& cycle:extra){
        if(!valid(cycle)||!cycle.part||cycle.part<=last||(primary&&cycle.part==primary->part)||
           (cycle.grouped&&(!primary||!primary->grouped)))return false;
        last=cycle.part;
    }
    return !primary||!primary->grouped||valid_group(*primary,extra);
}
inline bool has_cycles(const std::optional<CreatureCycle>& primary,const ExtraCycles& extra){return bool(primary)||!extra.empty();}
// Actual stock ordinary sight callback inputs, ordered head/shoulder/spine.
// The complete exact local bind rig fingerprints the source's native bone
// indices. These are additive rotations only, not a received target or AI.
struct SightPose {
    std::uint64_t rig{};std::array<std::uint8_t,3> bones{};std::array<corpse_pose::Q,3> rotations{};
    bool operator==(const SightPose& x)const{return std::tie(rig,bones,rotations)==std::tie(x.rig,x.bones,x.rotations);}
};
inline bool valid(const SightPose& p){
    if(!p.rig)return false;
    for(std::size_t n=0;n<p.bones.size();++n){
        if(p.bones[n]>=corpse_pose::max_bones||!corpse_pose::valid(p.rotations[n]))return false;
        for(std::size_t k=0;k<n;++k)if(p.bones[n]==p.bones[k])return false;
    }
    return true;
}
// Only interpolate between actually observed stock sight offsets. New
// identical snapshots preserve the current segment; no inferred aim, angular
// velocity, network transit or gameplay state is extrapolated.
class SightTrack final {
    SightPose from_{},to_{};Clock::time_point at_{},received_{};std::uint32_t sequence_{};
public:
    bool accept(const SightPose& next,std::uint32_t sequence,Clock::time_point now){
        if(!sequence||!valid(next)||sequence<sequence_||(sequence_&&now<received_))return false;
        if(sequence==sequence_)return next==to_;
        const bool current=sequence_&&now-received_<std::chrono::milliseconds(cycle_ttl_ms)&&
            next.rig==to_.rig&&next.bones==to_.bones;
        if(current&&next==to_){sequence_=sequence;received_=now;return true;}
        const auto previous=current?sample(now):std::nullopt;
        from_=previous?*previous:next;to_=next;at_=now;received_=now;sequence_=sequence;return true;
    }
    std::optional<SightPose> sample(Clock::time_point now)const{
        if(!sequence_||now<at_||now<received_||now-received_>=std::chrono::milliseconds(cycle_ttl_ms))return {};
        const auto t=std::clamp(std::chrono::duration<double>(now-at_).count()/.12,0.,1.);
        SightPose result=to_;for(std::size_t n=0;n<result.rotations.size();++n){
            const auto rotation=corpse_pose::blend_rotation(from_.rotations[n],to_.rotations[n],t);
            if(!rotation)return {};result.rotations[n]=*rotation;
        }
        return result;
    }
};
inline bool valid_sight(const std::optional<CreatureCycle>& primary,const std::optional<SightPose>& sight){
    return !sight||(valid(*sight)&&(!primary||(primary->part&&!primary->grouped)));
}
// Host-only identity; never serialize a selected managed target's raw IDs.
struct HostRow{std::uint64_t id{},model{};Target target{};bool visible{};std::optional<GameIdentity> managed;std::optional<CreatureCycle> cycle{};ExtraCycles extra{};std::optional<SightPose> sight{};};
inline bool valid(const HostRow& r){return r.id&&r.model&&r.target<=Target::unknown&&
    (r.target==Target::managed?(r.managed&&native_guest_actor::valid(*r.managed)):!r.managed)&&
    ((r.target!=Target::none&&r.target!=Target::unknown)||!r.visible)&&
    valid_cycles(r.cycle,r.extra)&&valid_sight(r.cycle,r.sight)&&(r.target!=Target::unknown||has_cycles(r.cycle,r.extra)||r.sight);}
inline std::optional<HostRow> cycle_only(const HostRow& r){
    if(!has_cycles(r.cycle,r.extra)&&!r.sight)return {};HostRow out{r.id,r.model,Target::unknown,false,{},r.cycle,r.extra,r.sight};return valid(out)?std::optional<HostRow>(out):std::nullopt;
}
// The stock manager may retain a selected pointer. Resolve it only against
// the current exact live source set before invoking native visual memory.
// A stale, self or unknown selection is unknown, never an idle row.
template<class Object,class Known,class Visible>
std::optional<HostRow> observe_target(std::uint64_t id,std::uint64_t model,const Object* self,const Object* selected,const Known& known,Visible visible){
    HostRow row{id,model,Target::none,false,{}};
    if(selected){
        if(selected==self)return {};
        const auto found=known.find(selected);if(found==known.end())return {};
        row.target=found->second.target;row.managed=found->second.managed;
        if(row.target==Target::none||!valid(row))return {};
        row.visible=visible(selected);
    }
    return valid(row)?std::optional<HostRow>(row):std::nullopt;
}
using HostRows=std::vector<HostRow>;
struct Row{std::uint64_t id{},model{};Engagement engagement{};bool visible{};std::optional<CreatureCycle> cycle{};ExtraCycles extra{};std::optional<SightPose> sight{};
    bool operator==(const Row& b)const{return std::tie(id,model,engagement,visible,cycle,extra,sight)==std::tie(b.id,b.model,b.engagement,b.visible,b.cycle,b.extra,b.sight);}};
inline bool valid(const Row& r){return r.id&&r.model&&r.engagement<=Engagement::unknown&&
    ((r.engagement!=Engagement::none&&r.engagement!=Engagement::unknown)||!r.visible)&&
    valid_cycles(r.cycle,r.extra)&&valid_sight(r.cycle,r.sight)&&(r.engagement!=Engagement::unknown||has_cycles(r.cycle,r.extra)||r.sight);}
inline Row for_recipient(const HostRow& source,const GameIdentity& own,bool cycles=false,bool stalker=false,bool parts=false,bool global=false,bool sight=false){
    const auto target=source.target==Target::managed?(source.managed&&*source.managed==own?Engagement::self:Engagement::other):Engagement(source.target);
    const bool grouped=source.cycle&&source.cycle->grouped;
    const bool compatible=!grouped||global;
    return {source.id,source.model,target,source.visible,compatible&&cycles&&(!source.cycle||!source.cycle->part||stalker)?source.cycle:std::nullopt,
        compatible&&cycles&&stalker&&parts?source.extra:ExtraCycles{},cycles&&stalker&&sight?source.sight:std::nullopt};
}
using Rows=std::vector<Row>;
enum class Op:std::uint8_t{subscribe=1,snapshot=2,subscribe_cycles=3,cycle_snapshot=4,subscribe_stalker=5,stalker_snapshot=6,subscribe_parts=7,parts_snapshot=8,subscribe_global=9,global_snapshot=10,subscribe_sight=11,sight_snapshot=12};
inline bool subscription(Op op){return op==Op::subscribe||op==Op::subscribe_cycles||op==Op::subscribe_stalker||op==Op::subscribe_parts||op==Op::subscribe_global||op==Op::subscribe_sight;}
inline bool sight_snapshot(Op op){return op==Op::sight_snapshot;}
inline bool global_snapshot(Op op){return op==Op::global_snapshot||sight_snapshot(op);}
inline bool parts_snapshot(Op op){return op==Op::parts_snapshot||global_snapshot(op);}
inline bool stalker_snapshot(Op op){return op==Op::stalker_snapshot||parts_snapshot(op);}
inline bool cycle_snapshot(Op op){return op==Op::cycle_snapshot||stalker_snapshot(op);}
inline bool snapshot(Op op){return op==Op::snapshot||cycle_snapshot(op);}
// Optional read-only negotiation. An enqueued subscription is not an
// acknowledgement: the host may temporarily lack a current own-body source.
// Each supported format gets at most four actual enqueues, spaced 700ms.
// Accepted newer snapshots (including empty ones) subsume lower formats.
inline unsigned subscription_rank(Op op)noexcept{return op==Op::subscribe?1u:op==Op::subscribe_cycles?2u:op==Op::subscribe_stalker?3u:op==Op::subscribe_parts?4u:op==Op::subscribe_global?5u:op==Op::subscribe_sight?6u:0u;}
class SubscribeRetry final{
    struct Attempt{unsigned count{};Clock::time_point at{};};
    std::array<Attempt,6> attempts_{};
public:
    bool due(Op op,unsigned seen,Clock::time_point now)const noexcept{
        const auto rank=subscription_rank(op);if(!rank||rank<=seen)return false;
        const auto& a=attempts_[rank-1];
        return a.count<4&&(!a.count||(now>=a.at&&now-a.at>=std::chrono::milliseconds(700)));
    }
    void sent(Op op,Clock::time_point now)noexcept{
        const auto rank=subscription_rank(op);if(rank&&due(op,0,now)){auto& a=attempts_[rank-1];++a.count;a.at=now;}
    }
};
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=89,width=18,cycle_width=width+15,part_width=15,legacy_limit=header+max_rows*cycle_width,limit=1199;
constexpr std::size_t sight_payload=8+3*(1+8); // exact rig + 3 bone indices/quaternions
static_assert(limit<1200&&legacy_limit<=limit,"OV10 formats remain one bounded scene receipt");
inline std::size_t row_size(Op op,const Row& row)noexcept{
    return cycle_snapshot(op)?cycle_width+(parts_snapshot(op)?1+part_width*row.extra.size():0)+(sight_snapshot(op)?1+(row.sight?sight_payload:0):0):width;
}
}
struct Frame {Op op;Scope scope;std::uint32_t sequence{};std::uint16_t source_age_ms{};Rows rows;};
inline bool valid(const Frame& f){
    if(!native_npc_identity::valid(f.scope))return false;
    if(subscription(f.op))return !f.sequence&&!f.source_age_ms&&f.rows.empty();
    if(!snapshot(f.op)||!f.sequence||f.source_age_ms>=ttl_ms||f.rows.size()>max_rows)return false;
    std::bitset<max_campaign_agents> used;std::uint64_t last=0;std::size_t bytes=wire::header;
    for(const auto& r:f.rows){
        if(!valid(r)||(has_cycles(r.cycle,r.extra)&&f.source_age_ms>=cycle_ttl_ms)||
           (r.cycle&&r.cycle->part&&!stalker_snapshot(f.op))||(!r.extra.empty()&&!parts_snapshot(f.op))||
           (r.cycle&&r.cycle->grouped&&!global_snapshot(f.op))||
           (r.sight&&!sight_snapshot(f.op))||(r.sight&&f.source_age_ms>=cycle_ttl_ms)||
           (f.op==Op::snapshot&&(r.cycle||r.engagement==Engagement::unknown))||r.id<=last||used.test(campaign_agent_slot(r.id)))return false;
        bytes+=wire::row_size(f.op,r);if(bytes>wire::limit)return false;
        used.set(campaign_agent_slot(r.id));last=r.id;
    }
    return true;
}
namespace wire {
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==10;}
inline void put_cycle(Bytes& b,const CreatureCycle& cycle){
    c::put(b,cycle.clip,8);c::put(b,cycle.at_ms,2);c::put(b,cycle.total_ms,2);c::put(b,cycle.speed_milli,2);
    c::put(b,(cycle.stop?1u:0u)|(std::uint8_t(cycle.part)<<1)|(cycle.grouped?16u:0u),1);
}
inline bool read_cycle(c::Reader& r,std::optional<CreatureCycle>& out,bool parts,bool allow_empty,bool global=false){
    if(r.n<part_width)return false;
    CreatureCycle cycle{r.get(8),std::uint16_t(r.get(2)),std::uint16_t(r.get(2)),std::uint16_t(r.get(2)),false};
    const auto flags=r.get(1);if((!parts&&flags>1)||(!global&&flags>9)||(flags&~std::uint64_t(31)))return false;
    cycle.stop=(flags&1)!=0;cycle.part=std::uint8_t((flags>>1)&7);cycle.grouped=(flags&16)!=0;
    if(cycle.clip){if(!valid(cycle))return false;out=cycle;return true;}
    if(!allow_empty||cycle.at_ms||cycle.total_ms||cycle.speed_milli||cycle.stop||cycle.part||cycle.grouped)return false;
    out.reset();return true;
}
inline void put_sight(Bytes& b,const std::optional<SightPose>& sight){
    c::put(b,sight?1:0,1);if(!sight)return;
    c::put(b,sight->rig,8);
    for(std::size_t n=0;n<sight->bones.size();++n){
        c::put(b,sight->bones[n],1);for(auto x:sight->rotations[n])c::put(b,std::uint16_t(x),2);
    }
}
inline bool read_sight(c::Reader& r,std::optional<SightPose>& out){
    if(!r.n)return false;const auto present=r.get(1);
    if(!present){out.reset();return true;}
    if(present!=1||r.n<sight_payload)return false;
    SightPose pose;pose.rig=r.get(8);
    for(std::size_t n=0;n<pose.bones.size();++n){
        pose.bones[n]=std::uint8_t(r.get(1));
        for(auto& x:pose.rotations[n]){const auto u=r.get(2);x=static_cast<std::int16_t>(u<=INT16_MAX?int(u):int(u)-65536);}
    }
    if(!valid(pose))return false;out=pose;return true;
}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    const auto& s=f.scope;Bytes b{'O','V',10,std::uint8_t(f.op)};c::put_token(b,s.token);c::put(b,s.grant,8);c::put(b,s.world,4);c::put(b,s.actor_sequence,4);c::put(b,f.sequence,4);
    c::put(b,s.identity.id,2);c::put(b,s.identity.native_client,4);c::put(b,s.identity.birth,8);for(auto x:s.identity.member)c::put(b,x,8);
    c::put(b,f.source_age_ms,2);c::put(b,f.rows.size(),1);
    for(const auto& r:f.rows){c::put(b,r.id,8);c::put(b,r.model,8);c::put(b,std::uint8_t(r.engagement),1);c::put(b,r.visible?1:0,1);
        if(cycle_snapshot(f.op))put_cycle(b,r.cycle.value_or(CreatureCycle{}));
        if(parts_snapshot(f.op)){c::put(b,r.extra.size(),1);for(const auto& actual:r.extra)put_cycle(b,actual);}
        if(sight_snapshot(f.op))put_sight(b,r.sight);}
    return b.size()<=limit?std::move(b):Bytes{};
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>limit||d[3]<1||d[3]>12)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}},std::uint32_t(r.get(4)),0,{}};
    auto& i=f.scope.identity;i.id=std::uint16_t(r.get(2));i.native_client=std::uint32_t(r.get(4));i.birth=r.get(8);for(auto& x:i.member)x=r.get(8);
    f.source_age_ms=std::uint16_t(r.get(2));const auto count=r.get(1);
    if(count>max_rows)return {};
    if(!parts_snapshot(f.op)&&r.n!=count*(cycle_snapshot(f.op)?cycle_width:width))return {};
    for(std::size_t j=0;j<count;++j){
        if(r.n<width)return {};
        Row row{r.get(8),r.get(8),Engagement(r.get(1)),false};const auto seen=r.get(1);if(seen>1)return {};row.visible=seen!=0;
        if(cycle_snapshot(f.op)&&!read_cycle(r,row.cycle,stalker_snapshot(f.op),true,global_snapshot(f.op)))return {};
        if(parts_snapshot(f.op)){
            if(!r.n)return {};
            const auto extra=r.get(1);if(extra>(global_snapshot(f.op)?max_global_extra:max_extra_cycles)||r.n<extra*part_width)return {};
            for(std::size_t k=0;k<extra;++k){std::optional<CreatureCycle> actual;if(!read_cycle(r,actual,true,false,global_snapshot(f.op))||!actual)return {};row.extra.push_back(*actual);}
        }
        if(sight_snapshot(f.op)&&!read_sight(r,row.sight))return {};
        f.rows.push_back(std::move(row));}
    return !r.n&&valid(f)?std::optional<Frame>(std::move(f)):std::nullopt;
}
}
using View=std::shared_ptr<const Frame>;
inline const Row* match(const View& view,std::uint64_t id,std::uint64_t model){
    if(!view||!id||!model)return nullptr;
    auto i=std::lower_bound(view->rows.begin(),view->rows.end(),id,[](const Row& r,std::uint64_t v){return r.id<v;});
    return i!=view->rows.end()&&i->id==id&&i->model==model?&*i:nullptr;
}
class Mirror final{
    std::array<std::uint64_t,max_campaign_agents> highest_{};View view_;Clock::time_point received_{};std::uint32_t sequence_{};bool cycles_{},stalker_{},parts_{},global_{},sight_{};
public:
    std::uint32_t sequence()const noexcept{return sequence_;}
    unsigned projection_rank()const noexcept{return sight_?6u:global_?5u:parts_?4u:stalker_?3u:cycles_?2u:sequence_?1u:0u;}
    bool apply(const native_guest_actor::View& own,const Frame& f,Clock::time_point now){
        if(!valid(f)||!snapshot(f.op)||(cycles_&&!cycle_snapshot(f.op))||(stalker_&&!stalker_snapshot(f.op))||(parts_&&!parts_snapshot(f.op))||(global_&&!global_snapshot(f.op))||(sight_&&!sight_snapshot(f.op))||f.sequence<=sequence_||!native_npc_identity::matches(own,f.scope)||
           (view_&&(!same_owner(view_->scope,f.scope)||f.scope.actor_sequence<view_->scope.actor_sequence||now<received_)))return false;
        auto next_highest=highest_;
        for(const auto& r:f.rows){auto& highest=next_highest[campaign_agent_slot(r.id)];if(r.id<highest)return false;highest=r.id;}
        auto copy=std::make_shared<const Frame>(f);highest_=next_highest;sequence_=f.sequence;received_=now;cycles_=cycles_||cycle_snapshot(f.op);stalker_=stalker_||stalker_snapshot(f.op);parts_=parts_||parts_snapshot(f.op);global_=global_||global_snapshot(f.op);sight_=sight_||sight_snapshot(f.op);view_=std::move(copy);return true;
    }
    std::optional<std::uint16_t> cycle_age(Clock::time_point now)const{
        if(!cycles_||!view_||!cycle_snapshot(view_->op)||now<received_)return {};
        const auto age=now-received_+std::chrono::milliseconds(view_->source_age_ms);
        if(age>=std::chrono::milliseconds(cycle_ttl_ms))return {};
        return std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(age).count());
    }
    bool fresh_cycles(Clock::time_point now)const{return bool(cycle_age(now));}
    View fresh(Clock::time_point now)const{
        if(!view_||now<received_)return {};
        return now-received_+std::chrono::milliseconds(view_->source_age_ms)<std::chrono::milliseconds(ttl_ms)?view_:View{};
    }
};
}
