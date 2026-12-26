#pragma once
#include "xrPhysics/IPHWorld.h"
#include "xrServerEntities/clsid_game.h"

// Contact geometry only. Both xrGame and xrPhysics use this exact stock
// native/alias mapping; it does not grant CSE, AI, gameplay, or script calls.
namespace oxrmp {
struct HostContactClass {
    CLASS_ID stock{},alias{};
    bool matches(CLASS_ID actual)const noexcept{return stock&&actual&&(actual==stock||actual==alias);}
};
inline HostContactClass host_contact_class(OXRMPHostContactKind kind)noexcept{
    switch(kind){
    case OXRMPHostContactKind::stalker:return {CLSID_AI_STALKER,xray::make_clsid("AI_STL_S")};
    case OXRMPHostContactKind::boar:return {CLSID_AI_BOAR,xray::make_clsid("SM_BOARW")};
    case OXRMPHostContactKind::flesh:return {CLSID_AI_FLESH,xray::make_clsid("SM_FLESH")};
    case OXRMPHostContactKind::blind_dog:return {CLSID_AI_DOG_RED,xray::make_clsid("SM_DOG_S")};
    case OXRMPHostContactKind::zombie:return {CLSID_AI_ZOMBIE,xray::make_clsid("SM_ZOMBI")};
    case OXRMPHostContactKind::snork:return {CLSID_AI_SNORK,xray::make_clsid("SM_SNORK")};
    case OXRMPHostContactKind::pseudodog:return {CLSID_AI_DOG_BLACK,xray::make_clsid("SM_P_DOG")};
    case OXRMPHostContactKind::fracture:return {CLSID_AI_FRACTURE,xray::make_clsid("SM_IZLOM")};
    case OXRMPHostContactKind::tushkano:return {CLSID_AI_TUSHKANO,xray::make_clsid("SM_TUSHK")};
    default:return {};
    }
}
}
