#pragma once
#include <cstdint>
#include <cmath>
namespace oxrmp::managed_ai_attention_native {
// Numeric closed stock mutant intention, not a pointer in EnemyMan. A
// discontinuity clears authorization and a newly armed approach cannot
// receive a hit marker from an earlier playback, even for the same guest.
enum class MeleeSpecies:std::uint8_t {boar=1,blind_dog,zombie,snork,pseudodog,fracture,flesh,tushkano,gigant};
inline bool supported(MeleeSpecies species)noexcept{
    switch(species){
    case MeleeSpecies::boar:case MeleeSpecies::blind_dog:case MeleeSpecies::zombie:
    case MeleeSpecies::snork:case MeleeSpecies::pseudodog:case MeleeSpecies::fracture:
    case MeleeSpecies::flesh:case MeleeSpecies::tushkano:case MeleeSpecies::gigant:return true;
    default:return false;
    }
}
// Exact stock CMeleeChecker uses a strict minimum to start a melee
// action, and a distinct maximum to finish it. This is eligibility for an
// actual animation only; native marker range/field of hit still decides it.
inline bool range_valid(float minimum,float maximum)noexcept{
    return std::isfinite(minimum)&&std::isfinite(maximum)&&minimum>0.f&&minimum<=6.f&&maximum>=minimum&&maximum<=16.f;
}
inline bool strike_reach(float distance,float minimum,float maximum,bool continuing)noexcept{
    return range_valid(minimum,maximum)&&std::isfinite(distance)&&distance>0.f&&
        (continuing?distance<=maximum:distance<minimum);
}
struct MeleeKey {
    std::uint64_t epoch{},birth{},incarnation{},role{};std::uint32_t client{};
    std::uint16_t guest{},npc{};MeleeSpecies species{MeleeSpecies::boar};
    bool active()const noexcept{return epoch&&birth&&incarnation&&role&&client&&guest&&npc&&guest!=npc&&guest!=UINT16_MAX&&npc!=UINT16_MAX&&supported(species);}
    bool same(const MeleeKey& b)const noexcept{return active()&&b.active()&&epoch==b.epoch&&birth==b.birth&&incarnation==b.incarnation&&role==b.role&&client==b.client&&guest==b.guest&&npc==b.npc&&species==b.species;}
};
struct MeleeIntent {
    MeleeKey key{};std::uint64_t generation{};
    bool active()const noexcept{return key.active()&&generation;}
    bool same(const MeleeIntent& b)const noexcept{return active()&&b.active()&&generation==b.generation&&key.same(b.key);}
    void clear()noexcept{key={};}
    bool arm(const MeleeKey& k)noexcept{
        if(!k.active()){clear();return false;}
        if(key.same(k))return true;
        if(generation==UINT64_MAX){clear();return false;}
        ++generation;key=k;return true;
    }
};
struct MeleePlayback {
    MeleeIntent intent;std::uint32_t motion{},started{};std::uint64_t handled{};bool marked{};
    bool consume(unsigned ordinal)noexcept{
        if(!marked||!intent.active()||ordinal>=64)return false;
        const auto bit=std::uint64_t(1)<<ordinal;if(handled&bit)return false;handled|=bit;return true;
    }
};
}
