#pragma once
#include "managed_stock_local.hpp"
#include "managed_stock_cartridge.hpp"
#include "object_factory.h"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include <memory>
#include <typeinfo>

namespace oxrmp::managed_supply {
namespace ammo_recipe {
// This row is ONE actual stock box, count is its contained cartridges. No
// remote section, amount, item ID or automatic supply grant participates.
inline bool item(const personal::Item& row)noexcept{
    return row.id&&row.kind==personal::Kind::ammo9x18&&row.count&&row.count<=64&&row.condition==1000&&!row.rounds&&!row.condition_bits;
}
inline std::optional<cartridge_recipe::Recipe> read(const personal::Item& row){
    const cartridge_recipe::Reader r;const auto* s=pm_recipe::cartridge;
    if(!item(row)||!g_object_factory||!r.expected(s,"belt",false,false)||!r.expected(s,"use_condition",false,false)||
       !r.expected(s,"default_to_ruck",true,true))return {};
    if(r.present(s,"slot")){
        const auto* raw=r.text(s,"slot");if(!raw||std::strcmp(raw,"-1"))return {};
    }
    if(r.present(s,"condition")){const auto c=r.number(s,"condition",1.f,1.f);if(!c)return {};}
    const auto recipe=cartridge_recipe::read();
    return recipe&&recipe->box_size<=64&&row.count<=recipe->box_size?recipe:std::nullopt;
}
}
// Real stock CWeaponAmmo, privately owned and inactive. Use only its native
// constructor/cross-casts and the independently preflighted stock cartridge
// loader; the full inherited Load/net_Spawn would install unrelated resources.
class LocalAmmo final:public CWeaponAmmo,public LocalUnit {
public:
    LocalAmmo(const personal::Item& row,const cartridge_recipe::Recipe& recipe,const CCartridge& cartridge){
        GetClassId()=recipe.class_id;setID(UINT16_MAX);
        cName_set(pm_recipe::cartridge);cNameSect_set(pm_recipe::cartridge);
        CInventoryItemObject::_construct();m_section_id=pm_recipe::cartridge;m_ready_to_destroy=false;
        CInventoryItem::m_flags.zero();CInventoryItem::m_flags.set(FCanTake|FCanTrade|Fruck|FRuckDefault,TRUE);
        m_weight=recipe.box_weight;m_cost=recipe.box_cost;SetCondition(1.f);
        m_boxSize=recipe.box_size;m_boxCurr=row.count;
        // Actual CWeaponAmmo's fields are derived from the stock loader of
        // the same installed FMJ cartridge, not synthetic projectile data.
        cartridge_param=cartridge.param_s;
        m_tracer=cartridge.m_flags.test(CCartridge::cfTracer);
        m_4to1_tracer=cartridge.m_flags.test(CCartridge::cf4to1Tracer);
    }
    bool ordinary_flags()const override{return CInventoryItem::m_flags.get()==(FCanTake|FCanTrade|Fruck|FRuckDefault);}
    CInventoryItem& item() override{return *this;}
    CGameObject& object() override{return static_cast<CGameObject&>(*this);}
    void parent(IGameObject* p) override{Parent=p;}
    bool exact(const cartridge_recipe::Recipe& recipe)const{
        return !m_ready_to_destroy&&m_boxSize==recipe.box_size&&m_boxCurr&&m_boxCurr<=m_boxSize&&
            GetCondition()==1.f&&BaseSlot()==NO_ACTIVE_SLOT&&CurrSlot()==NO_ACTIVE_SLOT&&
            cartridge_recipe::same_params(cartridge_param,recipe.params)&&
            m_tracer==bool(recipe.flags&CCartridge::cfTracer)&&m_4to1_tracer==bool(recipe.flags&CCartridge::cf4to1Tracer)&&
            CInventoryItem::Weight()==recipe.box_weight&&CInventoryItem::Cost()==recipe.box_cost&&
            CWeaponAmmo::Weight()==recipe.box_weight*(float(m_boxCurr)/float(m_boxSize))&&
            CWeaponAmmo::Cost()==u32(iFloor(recipe.box_cost*float(m_boxCurr)/float(m_boxSize)+.5f));
    }
};
inline std::unique_ptr<LocalUnit> create_ammo_local(const personal::Item& row){
    const auto recipe=ammo_recipe::read(row);if(!recipe)return {};
    CCartridge cartridge;cartridge.Load(pm_recipe::cartridge,0);
    if(!cartridge_recipe::matches(cartridge,*recipe,0))return {};
    auto local=std::make_unique<LocalAmmo>(row,*recipe,cartridge);
    if(!local->exact(*recipe))return {};
    return local;
}
// Constructor creates the real native stock box server entity and defaults
// to a full box. Restore the exact persisted partial count AFTER native init.
inline CSE_ALifeItem* create_ammo_entity(const personal::Item& row){
    const auto recipe=ammo_recipe::read(row);if(!recipe)return nullptr;
    auto* entity=xr_new<CSE_ALifeItemAmmo>(pm_recipe::cartridge);
    if(!entity)return nullptr;
    entity->init();
    if(entity->m_tClassID!=recipe->class_id||entity->m_boxSize!=recipe->box_size||entity->m_fMass!=recipe->box_weight||entity->m_dwCost!=recipe->box_cost||entity->m_fCondition!=1.f){xr_delete(entity);return nullptr;}
    entity->a_elapsed=row.count;return entity;
}
// Snapshot actual local count and native CSE mirror. Source profile rows,
// current loose ammo text and loaded pistol magazine are never a substitute.
inline std::optional<personal::Item> ammo_exact(const LocalUnit& local,const CSE_ALifeItem& entity,u16 logical){
    const auto* box=dynamic_cast<const LocalAmmo*>(&local);const auto* e=dynamic_cast<const CSE_ALifeItemAmmo*>(&entity);
    if(!box||!e||typeid(*e)!=typeid(CSE_ALifeItemAmmo)||!entity.s_name.c_str()||
       std::strcmp(entity.s_name.c_str(),pm_recipe::cartridge)||entity.m_fCondition!=1.f||e->a_elapsed!=box->m_boxCurr)return {};
    personal::Item row{logical,personal::Kind::ammo9x18,box->m_boxCurr,1000,0};
    const auto recipe=ammo_recipe::read(row);
    if(!recipe||entity.m_tClassID!=recipe->class_id||e->m_boxSize!=recipe->box_size||entity.m_fMass!=recipe->box_weight||entity.m_dwCost!=recipe->box_cost||!box->exact(*recipe))return {};
    return row;
}
}
