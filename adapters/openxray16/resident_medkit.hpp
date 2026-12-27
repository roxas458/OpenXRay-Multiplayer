#pragma once
#include "item_script_policy.hpp"
#include "resident_inventory.hpp"
#include "xrServerEntities/clsid_game.h"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "object_factory.h"
#include <cstring>

namespace oxrmp::resident_inventory {
struct SupplyRecipe {personal::Kind kind;const char* section;CLASS_ID cls;};
// Pinned object_factory_register.cpp maps these four native classes to
// CSE_ALifeItem (CMedkit, CAntirad and CFoodItem frontend). No remote section
// string, arbitrary stock ID, or script-defined constructor is accepted.
inline constexpr std::array<SupplyRecipe,6> supply_recipes{{
    {personal::Kind::medkit,"medkit",CLSID_IITEM_MEDKIT},
    {personal::Kind::bandage,"bandage",CLSID_IITEM_BANDAGE},
    {personal::Kind::antirad,"antirad",CLSID_IITEM_ANTIRAD},
    {personal::Kind::bread,"bread",CLSID_IITEM_FOOD},
    {personal::Kind::sausage,"kolbasa",CLSID_IITEM_FOOD},
    {personal::Kind::tin,"conserva",CLSID_IITEM_FOOD}
}};
constexpr bool recipe_order(){for(std::size_t i=0;i<supplies.size();++i)if(supply_recipes[i].kind!=supplies[i])return false;return true;}
static_assert(recipe_order(),"native and personal consumable catalogs must agree");
inline constexpr const SupplyRecipe* recipe(personal::Kind k)noexcept{
    for(const auto& row:supply_recipes)if(row.kind==k)return &row;
    return nullptr;
}
// Actual stock CSE_ALifeItem, but privately held. No F_entity_Create, spawn
// packets, shared ID allocator, owning server client, game-object or Lua.
// This object is a native private resource, NOT a drawable/pickup CInventoryItem.
// Composition matters: stock init() cross-casts sibling public CSE bases;
// deriving privately from CSE_ALifeItem would break that stock dynamic cast.
class NativeSupply final {
    const personal::Kind kind_;
    CSE_ALifeItem item_;
    static inline std::atomic<std::uint64_t> created_{0},live_{0};
    const CInifile* settings_=pSettings;
    explicit NativeSupply(const SupplyRecipe& entry):kind_(entry.kind),item_(entry.section){
        item_.init();item_.m_bALifeControl=false;item_.m_bDirectControl=false;
        item_.m_flags.set(item_.flCanSave|item_.flInteractive|item_.flUsefulForAI|item_.flVisibleForAI,false);
        item_.s_flags.set(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM,false);
        ++created_;++live_;
    }
public:
    ~NativeSupply(){--live_;}
    // Read-only counters for the owner-thread native lifecycle test; never a
    // stock object identifier or a way to resolve an item.
    static std::uint64_t creations()noexcept{return created_.load();}
    static std::uint64_t living()noexcept{return live_.load();}
    NativeSupply(const NativeSupply&)=delete;
    NativeSupply& operator=(const NativeSupply&)=delete;
    personal::Kind kind()const noexcept{return kind_;}
private:
    static bool ordinary_config(const SupplyRecipe* entry, CLASS_ID cls){
        auto* c=pSettings;
        if(!entry||!g_object_factory||item_script_policy::protected_section(c,entry->section))return false;
        const auto* s=entry->section;
        if(!c->line_exist(s,"class")||c->r_clsid(s,"class")!=cls||
           !c->line_exist(s,"inv_weight")||!c->line_exist(s,"cost"))return false;
        auto boolean=[&](const char* name,bool expected){return !c->line_exist(s,name)||c->r_bool(s,name)==expected;};
        const auto weight=c->r_float(s,"inv_weight");
        return std::isfinite(weight)&&weight>0.f&&weight<=35.f&&c->r_u32(s,"cost")>0&&
            boolean("quest_item",false)&&boolean("can_take",true)&&boolean("can_trade",true)&&
            boolean("remove_after_use",true)&&(!c->line_exist(s,"max_uses")||c->r_u32(s,"max_uses")==1)&&
            (!c->line_exist(s,"condition")||c->r_float(s,"condition")==1.f);
    }
public:
    // Public ALife operations deliberately keep their original, direct native
    // factory contract: se_eatable has story/treasure lifecycle callbacks.
    static bool config(personal::Kind kind=personal::Kind::medkit){
        const auto* entry=recipe(kind);return entry&&ordinary_config(entry,entry->cls);
    }
    static constexpr CLASS_ID cop_food=xray::make_clsid("S_FOOD  ");
    // Installed box recipe is only a capability. Actual world admission
    // must reborrow its native server/client identities, original binder,
    // inactive logic and whole retained child roster.
    static std::optional<CLASS_ID> box_class(){
        auto* cfg=pSettings;const char* section="inventory_box";
        if(!cfg||!g_object_factory||!cfg->section_exist(section)||!cfg->line_exist(section,"class")||
           (cfg->line_exist(section,"quest_item")&&cfg->r_bool(section,"quest_item"))||cfg->line_exist(section,"story_id"))return {};
        const auto cls=cfg->r_clsid(section,"class");
        if(cls==CLSID_INVENTORY_BOX)return !item_script_policy::protected_section(cfg,section)?std::optional<CLASS_ID>(cls):std::nullopt;
#ifdef OXRMP_SCRIPT_PAIR_WITNESS_PRESENT
        const auto* binding=cfg->line_exist(section,"script_binding")?cfg->r_string(section,"script_binding"):nullptr;
        if(cls==xray::make_clsid("S_INVBOX")&&g_object_factory->OXRMP_MatchesScriptPair(cls,"CInventoryBox","se_item.se_invbox","inventory_box_s")&&
           binding&&!std::strcmp(binding,"bind_physic_object.init")){
            constexpr const char* forbidden[]{"custom_data","use1_functor","use2_functor","use3_functor","use4_functor",
                "use1_action_functor","use2_action_functor","use3_action_functor","use4_action_functor"};
            for(const auto* key:forbidden)if(cfg->line_exist(section,key))return {};
            return cls;
        }
#endif
        return {};
    }
    // Installed CoP maps six ordinary one-use sections to CFoodItem. This
    // is only the private, unspawned bag: never promote its base CSE as if
    // it were a public Lua se_eatable, never run its ALife callbacks.
    static std::optional<SupplyRecipe> private_identity(personal::Kind kind){
        const auto* base=recipe(kind);auto* c=pSettings;
        if(!base||!c||!g_object_factory||!c->section_exist(base->section)||!c->line_exist(base->section,"class"))return {};
        const auto cls=c->r_clsid(base->section,"class");
        if(cls==base->cls)return *base;
#ifdef OXRMP_SCRIPT_PAIR_WITNESS_PRESENT
        if(cls==cop_food&&g_object_factory->OXRMP_MatchesScriptPair(
            cop_food,"CFoodItem","se_item.se_eatable","obj_food_s"))return SupplyRecipe{kind,base->section,cop_food};
#endif
        return {};
    }
    static std::optional<SupplyRecipe> private_recipe(personal::Kind kind){
        const auto entry=private_identity(kind);
        if(!entry||!ordinary_config(&*entry,entry->cls))return {};
        const auto* s=entry->section;
        if(entry->cls==cop_food&&
           ((pSettings->line_exist(s,"eat_portions_num")&&pSettings->r_s32(s,"eat_portions_num")!=1)||
            (pSettings->line_exist(s,"empty_weight")&&pSettings->r_float(s,"empty_weight")!=0.f)))return {};
        return entry;
    }
    bool detached() const {
        const auto& k=item_;const auto* entry=recipe(kind_);
        if(!entry||settings_!=pSettings||!config(kind_))return false;
        return k.m_tClassID==entry->cls&&k.s_name.c_str()&&!std::strcmp(k.s_name.c_str(),entry->section)&&k.m_self==&k&&
            k.m_fCondition==1.f&&std::isfinite(k.m_fMass)&&k.m_fMass==pSettings->r_float(entry->section,"inv_weight")&&
            k.m_dwCost==pSettings->r_u32(entry->section,"cost")&&k.m_upgrades.empty()&&!k.m_ini_file&&
            (!k.m_ini_string.c_str()||!*k.m_ini_string.c_str())&&k.client_data.empty()&&
            !k.owner&&!k.net_Ready&&!k.m_alife_simulator&&!k.m_bOnline&&!k.m_bALifeControl&&!k.m_bDirectControl&&!k.can_save()&&
            !k.m_flags.is(k.flCanSave)&&!k.s_flags.test(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM)&&
            k.ID==u16(-1)&&k.ID_Parent==u16(-1)&&k.ID_Phantom==u16(-1)&&k.children.empty()&&!k.RespawnTime&&
            k.m_story_id==INVALID_STORY_ID&&k.m_spawn_story_id==INVALID_SPAWN_STORY_ID&&k.m_tSpawnID==ALife::_SPAWN_ID(-1);
    }
    static std::unique_ptr<NativeSupply> create(personal::Kind kind=personal::Kind::medkit){
        const auto* entry=recipe(kind);if(!entry||!config(kind))return {};
        auto item=std::unique_ptr<NativeSupply>(new NativeSupply(*entry));
        return item->detached()?std::move(item):nullptr;
    }
    void place(const Point& p)noexcept{item_.o_Position.set(p[0],p[1],p[2]);item_.State.position=item_.o_Position;}
    Point position()const noexcept{return {item_.o_Position.x,item_.o_Position.y,item_.o_Position.z};}
};
// Explicitly selected richer inventory for a future typed action capability.
// A missing/protected local recipe fails the entire staging of that profile;
// an unsupported non-consumable row remains unchanged, not fabricated.
struct NativeSuppliesCatalog {
    static bool supports(personal::Kind k){return recipe(k)!=nullptr;}
    static bool ready(){return pSettings&&g_object_factory;}
    static std::unique_ptr<NativeSupply> create(personal::Kind k){return NativeSupply::create(k);}
    static bool valid(const NativeSupply& item,personal::Kind k){return supports(k)&&item.kind()==k&&item.detached();}
};
struct NativeMedkitCatalog {
    static bool supports(personal::Kind k){return k==personal::Kind::medkit;}
    static bool ready(){return NativeSupply::config(personal::Kind::medkit);}
    static std::unique_ptr<NativeSupply> create(personal::Kind k){return supports(k)?NativeSupply::create(k):nullptr;}
    static bool valid(const NativeSupply& item,personal::Kind k){return supports(k)&&NativeSuppliesCatalog::valid(item,k);}
};
using NativeMedkit=NativeSupply;
using NativeBook=Book<NativeSupply,NativeMedkitCatalog>; // NPS9 remains medicine-only, wire unchanged
using NativeSuppliesBook=Book<NativeSupply,NativeSuppliesCatalog>;
}
