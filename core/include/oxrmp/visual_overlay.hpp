#pragma once
#include "oxrmp/npc_scene.hpp"
#include <cctype>
#include <cmath>
#include <memory>

namespace oxrmp::visual_overlay {
// Explicit movement-only controlled scene + render-only visual observations.
// The existing NPS1..9 protocols and all gameplay/action gates are unchanged.
constexpr std::uint32_t capability=0x4e505341; // NPSA
constexpr std::size_t max_rows=16; // unchanged legacy ON packet bound
constexpr std::size_t max_source_rows=max_campaign_agents+1; // local actual census plus story actor, never the wire
enum class Kind:std::uint8_t {idle,fire,reload,death,aim}; // aim is OV9/local only, legacy wire rejects it
// These are stock LOCAL animation labels, never a peer-provided name.
inline std::string clip_name(std::string_view input){
    if(input.empty()||input.size()>96)return {};
    std::string out;out.reserve(input.size());for(unsigned char c:input){
        if(c>='A'&&c<='Z')c=static_cast<unsigned char>(c-'A'+'a');
        if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'))return {};
        out.push_back(static_cast<char>(c));
    }
    return out;
}
inline bool clip_kind(std::string_view name,Kind kind){
    const auto s=clip_name(name);if(s.empty()||kind==Kind::idle)return false;
    const auto words="_"+s+"_";
    const bool fire=words.find("_attack_")!=std::string::npos||words.find("_fire_")!=std::string::npos;
    const bool reload=words.find("_reload_")!=std::string::npos;
    const bool death=words.find("_death_")!=std::string::npos||words.find("_dead_")!=std::string::npos||words.find("_die_")!=std::string::npos;
    // Pinned ActorAnimation loads stock zoom from torso *_aim_0; *_aim_1/2/3
    // are ordinary unzoomed idle/walk/run. Do not label their transition blend
    // as a true aimed clip merely because the weapon entered zoom.
    if(kind==Kind::aim)return !fire&&!reload&&!death&&s.size()>=6&&s.compare(s.size()-6,6,"_aim_0")==0;
    if(unsigned(fire)+unsigned(reload)+unsigned(death)!=1)return false;
    return (kind==Kind::fire&&fire)||(kind==Kind::reload&&reload)||(kind==Kind::death&&death);
}
inline std::uint64_t clip_id(std::string_view name,Kind kind){
    if(!clip_kind(name,kind))return 0;
    return model_id(clip_name(name)); // same bounded local fingerprint algorithm, separate clip domain
}
// Exact native observation attached locally to legacy host/NPC capture. The
// existing ON v2/v3 serializers deliberately ignore it; only OV9 carries it.
// Exactly one observed finite reload on a stock base-channel authored part.
// No animation event, gameplay time, peer trigger or inferred ammo state.
struct ReloadPhase {
    std::uint16_t at_ms{},total_ms{},speed_milli{};std::uint8_t part{}; // actual local partition + 1
    bool operator==(const ReloadPhase& b)const{return std::tie(at_ms,total_ms,speed_milli,part)==std::tie(b.at_ms,b.total_ms,b.speed_milli,b.part);}
};
inline bool valid(const ReloadPhase& p){return p.total_ms>=34&&p.total_ms<=60000&&p.at_ms<=p.total_ms&&p.speed_milli<=8000&&p.part>=1&&p.part<=4;}
inline std::optional<ReloadPhase> capture_reload_phase(float at,float total,float speed,std::uint8_t part){
    if(!std::isfinite(at)||!std::isfinite(total)||!std::isfinite(speed)||at<0.f||total<.034f||total>60.f||at>total||speed<0.f||speed>8.f)return {};
    ReloadPhase p{std::uint16_t(std::lround(at*1000.f)),std::uint16_t(std::lround(total*1000.f)),std::uint16_t(std::lround(speed*1000.f)),part};
    return valid(p)?std::optional<ReloadPhase>(p):std::nullopt;
}
// Only visual correction towards the known native finite phase, never
// rewind/replay a local cycle or guess unmeasured one-way network transit.
inline std::optional<float> advance_reload_phase(const ReloadPhase& p,float usable,float local,std::uint16_t known_age){
    if(!valid(p)||known_age>=500||!std::isfinite(usable)||usable<=0.f||!std::isfinite(local)||local<0.f||local>usable+.001f)return {};
    const auto at=float(p.at_ms)/1000.f;
    if(at>usable+.001f)return {};
    const float advanced=(std::min)(usable,at+float(p.speed_milli)*float(known_age)/1000000.f);
    return (std::max)(local,advanced);
}
// Actual native chosen body anchors and loaded attachment-offset
// fingerprint. No path, transform, actor ID, gameplay attachment or item
// mutation comes from a remote packet.
struct WeaponMount {
    std::uint64_t rig{},offset{};std::uint8_t right{},support{};bool strapped{};
    bool operator==(const WeaponMount& b)const{return std::tie(rig,offset,right,support,strapped)==std::tie(b.rig,b.offset,b.right,b.support,b.strapped);}
};
inline bool valid(const WeaponMount& m){return m.rig&&m.offset&&m.right<64&&m.support<64&&m.right!=m.support;}
struct StockState {
    Kind kind=Kind::idle;std::uint64_t clip{},held_model{};std::uint16_t health{};bool zoom{};std::optional<ReloadPhase> reload_phase{};std::optional<WeaponMount> weapon_mount{};
    bool operator==(const StockState& b)const{return std::tie(kind,clip,held_model,health,zoom,reload_phase,weapon_mount)==std::tie(b.kind,b.clip,b.held_model,b.health,b.zoom,b.reload_phase,b.weapon_mount);}
};
// id=0 is the host body, a positive id is an existing canonical campaign NPC.
// No player/AI/native entity IDs, weapon state writes, sound or hit decisions.
struct Row {
    std::uint64_t id{},model{},held{},clip{};
    std::array<std::int32_t,3> cm{};
    std::int16_t yaw{};
    Kind kind=Kind::idle;
    bool addons_known=false;std::uint8_t addons=0; // actual stock attached state only
    std::optional<StockState> actual{}; // local-only, never sent by legacy ON
    std::uint32_t reload_phase_sequence{};std::optional<std::uint16_t> reload_phase_age_ms{}; // local presentation only
};
inline bool valid(const Row& r){
    if(!r.model||r.yaw < -18000||r.yaw>18000||r.kind<Kind::idle||r.kind>Kind::death||r.addons>7||
       (r.addons_known&&!r.held)||(!r.addons_known&&r.addons))return false;
    for(auto x:r.cm)if(x < -100000000||x>100000000)return false;
    if(r.kind==Kind::idle)return !r.clip&&r.held; // only actual visible held item
    if(r.kind==Kind::death)return r.id&&r.clip&&!r.held; // native NPC observed in actual death cycle
    return r.clip&&r.held;
}
struct Frame {bootstrap::Token token;std::uint64_t grant{};std::uint32_t sequence{};std::vector<Row> rows;};
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.token)||!f.grant||!f.sequence||f.rows.size()>max_rows)return false;
    bool first=true;std::uint64_t prev=0;
    for(const auto& r:f.rows){if(!valid(r)||(!first&&r.id<=prev))return false;prev=r.id;first=false;}
    return true;
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::uint8_t version=2; // grant-bound experimental ON/type5; old v1 is refused
constexpr std::size_t header=49,width=47;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='N'&&d[2]==version&&d[3]==5;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    Bytes out{'O','N',version,5};c::put_token(out,f.token);c::put(out,f.grant,8);c::put(out,f.sequence,4);out.push_back(std::uint8_t(f.rows.size()));
    for(const auto& r:f.rows){c::put(out,r.id,8);c::put(out,r.model,8);c::put(out,r.held,8);c::put(out,r.clip,8);
        for(auto x:r.cm)c::put(out,std::uint32_t(x),4);
        c::put(out,std::uint16_t(r.yaw),2);out.push_back(static_cast<std::uint8_t>(r.kind));}
    return out;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>header+max_rows*width||(n-header)%width)return {};
    c::Reader r{d+4,n-4};Frame f{r.token(),r.get(8),std::uint32_t(r.get(4)),{}};
    const auto count=r.get(1);if(count>max_rows||r.n!=count*width)return {};
    for(std::size_t i=0;i<count;++i){
        Row row;row.id=r.get(8);row.model=r.get(8);row.held=r.get(8);row.clip=r.get(8);
        for(auto& x:row.cm){auto u=r.get(4);x=static_cast<std::int32_t>(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}
        const auto yaw=r.get(2);row.yaw=static_cast<std::int16_t>(yaw<=INT16_MAX?int(yaw):int(yaw)-65536);
        row.kind=static_cast<Kind>(r.get(1));f.rows.push_back(row);
    }
    return valid(f)?std::optional<Frame>(std::move(f)):std::nullopt;
}
// ON/type5 v3 is accepted only after explicit OV5 native subscription. Old
// NPSA/NPSD peers still see byte-identical v2 rows with unknown add-on state.
constexpr std::uint8_t extended_version=3;
constexpr std::size_t extended_width=width+2;
inline bool prefix_extended(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='N'&&d[2]==extended_version&&d[3]==5;}
inline Bytes encode_extended(const Frame& f){
    const auto legacy=encode(f);if(legacy.empty())return {};
    Bytes out(legacy.begin(),legacy.begin()+header);out[2]=extended_version;
    for(std::size_t i=0;i<f.rows.size();++i){const auto at=legacy.begin()+header+i*width;out.insert(out.end(),at,at+width);
        out.push_back(f.rows[i].addons_known?1:0);out.push_back(f.rows[i].addons);}
    return out;
}
inline std::optional<Frame> decode_extended(const std::uint8_t* d,std::size_t n){
    if(!prefix_extended(d,n)||n<header||n>header+max_rows*extended_width||(n-header)%extended_width)return {};
    const auto count=d[header-1];if(count>max_rows||n!=header+count*extended_width)return {};
    Bytes legacy(d,d+header);legacy[2]=version;
    for(std::size_t i=0;i<count;++i){const auto at=d+header+i*extended_width;legacy.insert(legacy.end(),at,at+width);}
    auto out=decode(legacy.data(),legacy.size());if(!out)return {};
    for(std::size_t i=0;i<count;++i){const auto at=d+header+i*extended_width+width;
        if(at[0]>1)return {};
        out->rows[i].addons_known=at[0]!=0;out->rows[i].addons=at[1];}
    return valid(*out)?std::move(out):std::nullopt;
}

}
class Mirror{
    std::shared_ptr<const Frame> current_;
public:
    bool apply(const bootstrap::Token& bound,std::uint64_t own,Frame frame){
        if(!(frame.token==bound)||!own||frame.grant!=own||!valid(frame)||
           (current_&&frame.sequence<=current_->sequence))return false;
        current_=std::make_shared<const Frame>(std::move(frame));return true;
    }
    const std::shared_ptr<const Frame>& view()const{return current_;}
};
// Local-only resolver contract. The opaque index comes from this installed
// model's cycle map and must match its own safe native ID lookup. A duplicate
// or ambiguous match is refused, even if a hostile hash happened to collide.
class LocalClipMatch {
    std::optional<std::uint32_t> found_;bool invalid_=false;
public:
    void offer(std::uint64_t token,Kind kind,std::string_view name,std::uint32_t index,std::uint32_t resolved){
        if(!token||clip_id(name,kind)!=token)return;
        if(index==UINT32_MAX||index!=resolved||found_){invalid_=true;return;}
        found_=index;
    }
    std::optional<std::uint32_t> value()const{return invalid_?std::nullopt:found_;}
};
// Changes only when observed action identity changes, not for each network
// refresh. Animation callbacks/stock weapon state are never invoked.
class Playback {
    Kind kind_=Kind::idle;std::uint64_t clip_{};
public:
    bool accept(Kind kind,std::uint64_t clip){
        if(kind_==kind&&clip_==clip)return false;
        kind_=kind;clip_=clip;return true;
    }
    bool clear(){return accept(Kind::idle,0);}
};

// Renderer-only authored-part planning. Pinned stock animation uses four
// partitions; a full-body motion (BI_NONE) writes every authored partition.
// This helper never invents a clip or invokes any native animation callback.
using PartMask=std::uint8_t;
constexpr unsigned part_limit=4;
constexpr PartMask all_parts=(1u<<part_limit)-1u;
inline PartMask authored_parts(unsigned definition_part,PartMask available){
    available=PartMask(available&all_parts);
    if(definition_part==UINT16_MAX)return available;
    return definition_part<part_limit?PartMask(available&(1u<<definition_part)):PartMask{};
}
struct GearKey {
    std::uint64_t section{},model{};unsigned slot{};bool addons_known{};std::uint8_t addons{};
    bool operator==(const GearKey& x)const{return std::tie(section,model,slot,addons_known,addons)==std::tie(x.section,x.model,x.slot,x.addons_known,x.addons);}
};
struct RenderActionKey {
    Kind kind=Kind::idle;std::uint64_t clip{};GearKey gear{};
    bool operator==(const RenderActionKey& x)const{return kind==x.kind&&clip==x.clip&&gear==x.gear;}
};
inline RenderActionKey presentation_key(const Row* source,unsigned actual_slot){
    if(!source)return {};
    if(source->kind==Kind::death&&source->clip)return {Kind::death,source->clip,{}};
    GearKey gear;
    if(actual_slot&&source->held)gear={source->held,source->actual?source->actual->held_model:0,actual_slot,source->addons_known,source->addons};
    // Unknown/missing exact prop cannot keep its old firing/reload clip.
    if(!gear.section||!source->clip||source->kind==Kind::idle)return {Kind::idle,0,gear};
    return {source->kind,source->clip,gear};
}
class RenderHandover {
    RenderActionKey current_{};
    PartMask active_{};
public:
    bool changed(const RenderActionKey& next)const{return !(current_==next);}
    // Old exact action partitions are retired once at identity transition.
    // A caller first resolves the new local motion and authored mask.
    PartMask replace(const RenderActionKey& next,PartMask resolved){
        if(!changed(next))return 0; // same observed heartbeat cannot retire/restart an action
        const auto retired=active_;current_=next;
        active_=next.kind==Kind::idle||!next.clip?0:PartMask(resolved&all_parts);return retired;
    }
    PartMask active_parts()const{return active_;}
    // Even an authored full-body gait cannot trample a live action part.
    PartMask gait_parts(PartMask requested)const{return PartMask((requested&all_parts)&~active_);}
};
}
