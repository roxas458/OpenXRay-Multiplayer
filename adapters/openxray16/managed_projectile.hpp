#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
namespace oxrmp::managed_projectile {
// Values copied from one actual stock ObjectHit, at the exact managed body
// step. This is purely local: no wire format, requested damage or actor pointer.
struct Impact {std::uint64_t serial{},step{};std::uint16_t bone{},material{};float power{},ap{};std::array<float,3> direction{};std::uint64_t order{};};
inline bool valid(const Impact& x)noexcept{
    const auto& d=x.direction;const float norm=d[0]*d[0]+d[1]*d[1]+d[2]*d[2];
    return x.serial&&x.step&&x.bone<64&&x.material!=UINT16_MAX&&std::isfinite(x.power)&&x.power>0.f&&x.power<=1000.f&&
        std::isfinite(x.ap)&&x.ap>=0.f&&x.ap<=1000.f&&std::isfinite(norm)&&std::abs(norm-1.f)<=.01f;
}
constexpr std::size_t capacity=64;
struct Batch {std::array<Impact,capacity> hits{};std::size_t count{};};
class Queue final {
    Batch batch_;std::uint64_t last_{};
public:
    bool pending()const noexcept{return batch_.count!=0;}
    bool ready()const noexcept{return batch_.count<capacity;}
    void clear()noexcept{batch_.count=0;} // high-water is never reset on a gap
    bool push(const Impact& hit,std::uint64_t solved)noexcept{
        if(!ready()||!valid(hit)||hit.serial<=last_||hit.step!=solved||(pending()&&batch_.hits[0].step!=solved))return false;
        batch_.hits[batch_.count++]=hit;last_=hit.serial;return true;
    }
    std::optional<Batch> take(std::uint64_t after,std::uint64_t through)noexcept{
        if(!pending()||through<=after||batch_.hits[0].step!=after)return {};
        const auto out=batch_;clear();return out;
    }
};
}
