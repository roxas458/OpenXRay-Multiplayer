#pragma once
#include "alife_space.h"
#include "managed_zone_damage.hpp"
namespace oxrmp::managed_zone_damage {
// Only single-pulse, no-wound HP/power domains share the current worn
// receipt. Radiation/telepathic have distinct durable effects and stay
// outside this ordinary bone-0 lane; the original field path is distinct.
inline bool worn_condition_type(ALife::EHitType type)noexcept{
    return type==ALife::eHitTypeBurn||type==ALife::eHitTypeLightBurn||type==ALife::eHitTypeChemicalBurn||type==ALife::eHitTypeShock||type==ALife::eHitTypeStrike;
}
inline std::optional<Kind> from_stock(ALife::EHitType type)noexcept{
    switch(type){
    case ALife::eHitTypeBurn:return Kind::burn;
    case ALife::eHitTypeLightBurn:return Kind::light_burn;
    case ALife::eHitTypeChemicalBurn:return Kind::chemical_burn;
    case ALife::eHitTypeShock:return Kind::shock;
    case ALife::eHitTypeRadiation:return Kind::radiation;
    case ALife::eHitTypeTelepatic:return Kind::telepatic;
    case ALife::eHitTypeStrike:return Kind::strike;
    default:return {};
    }
}
inline bool stock_field_type(ALife::EHitType type)noexcept{
    const auto kind=from_stock(type);return kind&&field_kind(*kind);
}
inline std::optional<ALife::EHitType> stock_type(Kind kind)noexcept{
    switch(kind){
    case Kind::burn:return ALife::eHitTypeBurn;
    case Kind::light_burn:return ALife::eHitTypeLightBurn;
    case Kind::chemical_burn:return ALife::eHitTypeChemicalBurn;
    case Kind::shock:return ALife::eHitTypeShock;
    case Kind::radiation:return ALife::eHitTypeRadiation;
    case Kind::telepatic:return ALife::eHitTypeTelepatic;
    case Kind::strike:return ALife::eHitTypeStrike;
    }
    return {};
}
}
