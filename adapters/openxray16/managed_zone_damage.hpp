#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
namespace oxrmp::managed_zone_damage {
// This type is local-only. It is not a wire event, requested hit type, or a
// host-independent anomaly simulation. Only the original no-wound stock
// condition hit domains are admitted; radiation needs durable metabolism and
// telepathic pulses need separately durable native psychic health.
enum class Kind:std::uint8_t {burn=1,light_burn,chemical_burn,shock,radiation,telepatic,strike};
// CRadioactiveZone is an actual stock class, not a damage type. CoP uses
// the same per-contact field recipe for these four exact no-wound domains.
inline bool field_kind(Kind k)noexcept{return k==Kind::radiation||k==Kind::telepatic||k==Kind::chemical_burn||k==Kind::light_burn;}
// Exact living actor movement response from pinned stock ApplyHit. The
// strike/burn/shock branches stop only ground/wall velocity; they do NOT
// apply the supplied physics impulse (Explosion/Wound are different).
inline bool stops_ground_motion(Kind k)noexcept{return k==Kind::burn||k==Kind::shock||k==Kind::strike;}
struct Impact {std::uint64_t serial{},step{},order{};Kind type{};std::uint16_t bone{};float power{};std::array<float,3> direction{};bool secondary{},field{};std::uint8_t count=1;};
inline bool valid(const Impact& x)noexcept{
    const auto& d=x.direction;const auto norm=d[0]*d[0]+d[1]*d[1]+d[2]*d[2];
    if(!x.serial||!x.step||!x.order||x.type<Kind::burn||x.type>Kind::strike||
       !std::isfinite(x.power)||x.power>1000.f||!std::isfinite(norm))return false;
    if(x.field)return field_kind(x.type)&&!x.secondary&&x.bone==UINT16_MAX&&x.count>=1&&x.count<=3&&x.power>0.f&&d[0]==0.f&&d[1]==0.f&&d[2]==0.f;
    return x.count==1&&x.bone==0&&x.power>(x.secondary?0.f:.01f)&&std::abs(norm-1.f)<=.01f;
}
// Exact stock CRadioactiveZone::Affect per-contact clock. Called only
// after its actual shared phase callback/geometry has already been proved.
// This helper cannot generate a real receipt on its own or invoke a timer.
struct FieldPlan {float affected{},dose{};std::uint8_t count{};};
inline std::optional<FieldPlan> field_plan(float affected,float now,float power,float stock_eps)noexcept{
    constexpr float one=.1f;
    if(!std::isfinite(affected)||!std::isfinite(now)||affected<0.f||now<affected||!std::isfinite(power)||power<0.f||power>1000.f||
       !std::isfinite(stock_eps)||stock_eps<=0.f)return {};
    if(affected+one>now)return FieldPlan{affected,0.f,0};
    const float earliest=now-(one*3);
    if(affected<earliest)affected=earliest;
    if(affected>now)affected=now;
    if(power<stock_eps)return FieldPlan{now,0.f,0};
    FieldPlan p{affected,power*one,0};
    if(!std::isfinite(p.dose)||p.dose<=0.f)return {};
    while(p.affected+one<now){
        const float next=p.affected+one;
        if(p.count==3||next<=p.affected)return {}; // bounded original clamp, no floating-point infinite loop
        ++p.count;p.affected=next;
    }
    return p;
}
constexpr std::size_t capacity=64;
struct Batch {std::array<Impact,capacity> hits{};std::size_t count{};};
class Queue final {
    Batch batch_;std::uint64_t last_{};
public:
    bool pending()const noexcept{return batch_.count!=0;}
    bool ready()const noexcept{return batch_.count<capacity;}
    void clear()noexcept{batch_.count=0;}
    bool push(const Impact& hit,std::uint64_t solved)noexcept{
        if(!ready()||!valid(hit)||hit.serial<=last_||hit.step!=solved||(pending()&&(batch_.hits[0].step!=solved||
           hit.order<=batch_.hits[batch_.count-1].order)))return false;
        batch_.hits[batch_.count++]=hit;last_=hit.serial;return true;
    }
    std::optional<Batch> take(std::uint64_t after,std::uint64_t through)noexcept{
        if(!pending()||through<=after||batch_.hits[0].step!=after)return {};
        const auto out=batch_;clear();return out;
    }
};
}
