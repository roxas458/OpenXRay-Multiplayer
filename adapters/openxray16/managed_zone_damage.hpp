#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
namespace oxrmp::managed_zone_damage {
// This type is local-only. It is not a wire event, requested hit type, or a
// host-independent anomaly simulation. Only four actual no-wound stock
// condition hit domains have the narrow private HP/power provider.
enum class Kind:std::uint8_t {burn=1,light_burn,chemical_burn,shock};
struct Impact {std::uint64_t serial{},step{},order{};Kind type{};std::uint16_t bone{};float power{};std::array<float,3> direction{};bool secondary{};};
inline bool valid(const Impact& x)noexcept{
    const auto& d=x.direction;const auto norm=d[0]*d[0]+d[1]*d[1]+d[2]*d[2];
    return x.serial&&x.step&&x.order&&x.bone==0&&x.type>=Kind::burn&&x.type<=Kind::shock&&
        std::isfinite(x.power)&&x.power>(x.secondary?0.f:.01f)&&x.power<=1000.f&&std::isfinite(norm)&&std::abs(norm-1.f)<=.01f;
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
