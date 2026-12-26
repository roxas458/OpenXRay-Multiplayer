#pragma once
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "managed_zone_hooks.hpp"
#include "Actor.h"
#include "MosquitoBald.h"
#include "HairsZone.h"
#include "RadioactiveZone.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "xrServerEntities/clsid_game.h"
#include <optional>
#include <typeinfo>

namespace oxrmp::managed_zone_stock {
// Closed original stock class pairs. A visual hairs anomaly is not a
// CMosquitoBald, a generic visual/restrictor, a campfire or a moving zone.
enum class Family {common,hairs,radiation};
inline std::optional<Family> family(CCustomZone& zone){
    if(typeid(zone)==typeid(CMosquitoBald))return Family::common;
    if(typeid(zone)==typeid(CHairsZone)&&(zone.GetClassId()==CLSID_Z_BFUZZ||zone.GetClassId()==CLSID_Z_RUSTYH)&&
       zone.Visual()&&zone.Visual()->dcast_PKinematicsAnimated())return Family::hairs;
    if(typeid(zone)==typeid(CRadioactiveZone)&&(zone.GetClassId()==CLSID_Z_RADIO||zone.GetClassId()==xray::make_clsid("ZS_RADIO"))&&
       zone.GetHitType()==ALife::eHitTypeRadiation)return Family::radiation;
    return {};
}
inline bool entity_matches(CCustomZone& zone,const CSE_ALifeAnomalousZone& entity){
    const auto kind=family(zone);
    return kind&&entity.m_tClassID==zone.GetClassId()&&
        (*kind==Family::hairs?typeid(entity)==typeid(CSE_ALifeZoneVisual):typeid(entity)==typeid(CSE_ALifeAnomalousZone));
}
inline bool pulse(CCustomZone& zone,u32 frame,bool secondary,managed_zone_native::StockPulse& out){
    const auto kind=family(zone);if(!kind)return false;
    if(*kind==Family::hairs)return !secondary&&zone.OXRMP_ManagedPrimaryPulse(frame,out);
    if(*kind==Family::radiation)return !secondary&&zone.OXRMP_ManagedPrimaryPulse(frame,out);
    auto& common=static_cast<CMosquitoBald&>(zone);
    return secondary?common.OXRMP_ManagedSecondaryPulse(frame,out):common.OXRMP_ManagedBlowout(frame,out);
}
inline bool contact(CCustomZone& zone,CActor& actor,bool awaken_hairs,float actual_speed){
    const auto kind=family(zone);if(!kind)return false;
    if(*kind==Family::hairs)return static_cast<CHairsZone&>(zone).OXRMP_ManagedHairsContact(actor,awaken_hairs,actual_speed);
    if(*kind==Family::radiation)return !awaken_hairs&&zone.OXRMP_ManagedActivationReady(false)&&zone.OXRMP_ManagedTouch(actor);
    return !awaken_hairs&&static_cast<CMosquitoBald&>(zone).OXRMP_ManagedActiveContact(actor);
}
inline bool power(CCustomZone& zone,CActor& actor,bool secondary,Fvector& dir,float& value,float& impulse){
    const auto kind=family(zone);if(!kind)return false;
    if(*kind==Family::hairs)return !secondary&&static_cast<CHairsZone&>(zone).OXRMP_HairsHit(actor,dir,value,impulse);
    if(*kind==Family::radiation)return false; // distinct per-contact stock field recipe below
    auto& common=static_cast<CMosquitoBald&>(zone);
    return secondary?common.OXRMP_SecondaryHit(actor,dir,value,impulse):common.OXRMP_PrimaryHit(actor,dir,value,impulse);
}
inline std::optional<float> radiation_power(CCustomZone& zone,const CActor& target){
    const auto kind=family(zone);
    if(!kind||*kind!=Family::radiation)return {};
    // Source already proved the exact single-sphere shape, where the
    // original CRadioactiveZone::nearest_shape_radius returns Radius().
    return static_cast<CRadioactiveZone&>(zone).OXRMP_FieldPower(target,zone.Radius());
}
}
#endif
