#pragma once
#include "managed_stock_local.hpp"
#include "managed_medusa_recipe.hpp"
#include "managed_stock_jacket.hpp"
#include "ElectricBall.h"
#include "GraviArtifact.h"
#include <type_traits>
#include <cstdio>

namespace oxrmp::managed_supply {
namespace medusa_native {
using cartridge_recipe::Reader;
inline constexpr CLASS_ID native_class=xray::make_clsid("SCRPTART"); // retained CElectricBall variant
inline constexpr CLASS_ID cop_class=CLSID_ARTEFACT; // actual native CGraviArtefact / CSE_ALifeItemArtefact
struct Config {
    CLASS_ID class_id{};std::string model,hud,immunity,absorption,particles;
    std::array<float,ALife::eHitTypeMax> hit{},protection{};
    std::array<float,5> restore{};
    std::array<float,3> color{};
    float weight{},extra{},inertion{},light_range{},jump_height{};
    u32 cost{},animation{},rank{};u16 slot{};
    bool lights{},using_condition{},ruck{},sprint{},spawn_zone{},script_binding{};
    bool operator==(const Config& b)const{
        return std::tie(class_id,model,hud,immunity,absorption,particles,hit,protection,restore,color,weight,extra,inertion,light_range,jump_height,
            cost,animation,rank,slot,lights,using_condition,ruck,sprint,spawn_zone,script_binding)==std::tie(b.class_id,b.model,b.hud,b.immunity,b.absorption,b.particles,b.hit,
            b.protection,b.restore,b.color,b.weight,b.extra,b.inertion,b.light_range,b.jump_height,b.cost,b.animation,b.rank,b.slot,b.lights,b.using_condition,b.ruck,b.sprint,b.spawn_zone,b.script_binding);
    }
};
inline bool load_table(const Reader& r,const char* section,std::array<float,ALife::eHitTypeMax>& values,bool protection){
    if(!r.ini||!r.ini->section_exist(section))return false;
    constexpr std::pair<ALife::EHitType,const char*> keys[]{{ALife::eHitTypeBurn,"burn_immunity"},{ALife::eHitTypeStrike,"strike_immunity"},
        {ALife::eHitTypeShock,"shock_immunity"},{ALife::eHitTypeWound,"wound_immunity"},{ALife::eHitTypeRadiation,"radiation_immunity"},
        {ALife::eHitTypeTelepatic,"telepatic_immunity"},{ALife::eHitTypeChemicalBurn,"chemical_burn_immunity"},
        {ALife::eHitTypeExplosion,"explosion_immunity"},{ALife::eHitTypeFireWound,"fire_wound_immunity"}};
    values.fill(1.f);for(const auto& key:keys){
        const auto v=r.number(section,key.second,protection?-100.f:0.f,100.f);if(!v)return false;values[key.first]=*v;
    }
    if(r.present(section,"physic_strike_wound_immunity")){
        const auto v=r.number(section,"physic_strike_wound_immunity",protection?-100.f:0.f,100.f);if(!v)return false;
        values[ALife::eHitTypePhysicStrike]=*v;
    }
    values[ALife::eHitTypeLightBurn]=values[ALife::eHitTypeBurn];return true;
}
inline std::optional<Config> config(){
    const Reader r;const auto* s=medusa_recipe::section;
    if(!r.ini||!g_object_factory||GMLib.GetLibraryVersion()<GAMEMTL_VERSION_CS)return {};
    const bool gravi=r.cls(s,cop_class);
    const auto* binder=r.text(s,"script_binding");const bool bound=binder&&*binder;
    if((!gravi&&!r.cls(s,native_class))||
       (item_script_policy::protected_section(r.ini,s)&&(!gravi||!bound||std::strcmp(binder,"bind_artefact.bind")))||
       r.present(s,"story_id")||r.present(s,"custom_data")||!r.expected(s,"quest_item",false,false)||
       !r.expected(s,"can_take",true,true)||!r.expected(s,"can_trade",true,true)||
       !r.expected(s,"belt",true,false)||!r.expected(s,"can_be_controlled",true,false))return {};
    for(const char* key:{"use1_functor","use2_functor","use3_functor","use4_functor","use1_action_functor","use2_action_functor","use3_action_functor","use4_action_functor"})
        if(r.present(s,key))return {};
    Config c;c.class_id=gravi?cop_class:native_class;c.script_binding=bound;
    c.spawn_zone=r.ini->line_exist("artefact_spawn_zones",s);
    // Original CoP passive Medusa retains the actual stock activation
    // metadata, but never enters an active slot/belt or runs ActivateItem.
    if(!gravi&&c.spawn_zone)return {};
    if(gravi){const auto jump=r.number(s,"jump_height",0.f,5.f);if(!jump)return {};c.jump_height=*jump;}
    const auto* visual=r.text(s,"visual"),*immune=r.text(s,"immunities_sect"),*absorb=r.text(s,"hit_absorbation_sect");
    if(!visual||!immune||!*immune||xr_strlen(immune)>128||!absorb||!*absorb||xr_strlen(absorb)>128||
       !r.ini->section_exist(immune)||!r.ini->section_exist(absorb))return {};
    c.model=normalize_model(visual);c.immunity=immune;c.absorption=absorb;
    if(c.model.empty()||!load_table(r,immune,c.hit,false)||!load_table(r,absorb,c.protection,true))return {};
    if(const auto* hud=r.text(s,"hud")){if(!*hud||xr_strlen(hud)>128||!r.ini->section_exist(hud))return {};c.hud=hud;}
    if(const auto* particles=r.text(s,"particles")){if(xr_strlen(particles)>160)return {};c.particles=particles;}
    const auto weight=r.number(s,"inv_weight",.001f,35.f);const auto cost=r.natural(s,"cost",1,10000000),animation=r.natural(s,"animation_slot",0,64);
    const auto rank=r.natural(s,"af_rank",1,1);
    const auto* raw_slot=r.text(s,"slot");
    const auto no_slot=raw_slot&&!std::strcmp(guest_actor::body_config::detail::space(raw_slot),"-1")&&r.ini->r_u32(s,"slot")==UINT32_MAX;
    const auto slot=(!raw_slot||no_slot)?std::optional<u32>(UINT32_MAX):r.natural(s,"slot",ARTEFACT_SLOT-1,ARTEFACT_SLOT-1);
    const auto condition=r.flag(s,"use_condition",false),ruck=r.flag(s,"default_to_ruck",true),sprint=r.flag(s,"sprint_allowed",true),lights=r.flag(s,"lights_enabled");
    if(!weight||!cost||!animation||!rank||!slot||!condition||!ruck||!sprint||!lights)return {};
    c.weight=*weight;c.cost=*cost;c.animation=*animation;c.rank=*rank;c.slot=*slot==UINT32_MAX?NO_ACTIVE_SLOT:u16(*slot+1);
    c.using_condition=*condition;c.ruck=*ruck;c.sprint=*sprint;c.lights=*lights;
    const auto extra=r.present(s,"additional_inventory_weight")?r.number(s,"additional_inventory_weight",-100.f,100.f):std::optional<float>(0.f);
    const auto inertion=r.present(s,"control_inertion_factor")?r.number(s,"control_inertion_factor",.01f,100.f):std::optional<float>(1.f);
    if(!extra||!inertion||(r.present(s,"condition")&&!r.number(s,"condition",1.f,1.f)))return {};
    c.extra=*extra;c.inertion=*inertion;
    constexpr const char* rates[]{"health_restore_speed","radiation_restore_speed","satiety_restore_speed","power_restore_speed","bleeding_restore_speed"};
    for(unsigned n=0;n<c.restore.size();++n){const auto v=r.number(s,rates[n],-100.f,100.f);if(!v)return {};c.restore[n]=*v;}
    if(c.lights){
        const auto* raw=r.text(s,"trail_light_color");char tail{};
        const auto range=r.number(s,"trail_light_range",.001f,100.f);
        if(!raw||xr_strlen(raw)>128||!range||std::sscanf(raw,"%f,%f,%f %c",&c.color[0],&c.color[1],&c.color[2],&tail)!=3)return {};
        for(float v:c.color)if(!std::isfinite(v)||v<0.f||v>100.f)return {};c.light_range=*range;
    }
    return c;
}
inline bool mesh_exists(const Config& c){
    if(FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return false;
    string_path file;return FS.exist(file,"$game_meshes$",(c.model+".ogf").c_str());
}
inline bool native_entity(const CSE_ALifeItem& base,const Config& c){
    const auto* e=dynamic_cast<const CSE_ALifeItemArtefact*>(&base);
    return e&&typeid(*e)==typeid(CSE_ALifeItemArtefact)&&e->m_tClassID==c.class_id&&e->s_name.c_str()&&
        !std::strcmp(e->s_name.c_str(),medusa_recipe::section)&&e->m_fCondition==1.f&&e->m_fAnomalyValue==100.f&&
        e->m_fMass==c.weight&&e->m_dwCost==c.cost&&e->get_visual()&&normalize_model(e->get_visual())==c.model&&e->m_upgrades.empty();
}
inline bool numeric_exact(CArtefact& a,const Config& c){
    auto& item=static_cast<CInventoryItem&>(a);
    if(a.GetClassId()!=c.class_id)return false;
    if(c.class_id==cop_class){
        const auto* gravi=dynamic_cast<const CGraviArtefact*>(&a);
        if(!gravi||gravi->OXRMP_PassiveJumpHeight()!=c.jump_height)return false;
    }else if(!dynamic_cast<const CElectricBall*>(&a))return false;
    if(item.GetCondition()!=1.f||item.Weight()!=c.weight||item.Cost()!=c.cost||item.BaseSlot()!=c.slot||
       item.IsUsingCondition()!=c.using_condition||item.RuckDefault()!=c.ruck||item.IsSprintAllowed()!=c.sprint||
       item.GetControlInertionFactor()!=c.inertion||a.GetAfRank()!=c.rank||a.m_bCanSpawnZone!=c.spawn_zone||a.AdditionalInventoryWeight()!=c.extra||
       std::array<float,5>{a.GetHealthPower(),a.GetRadiationPower(),a.GetSatietyPower(),a.GetPowerPower(),a.GetBleedingPower()}!=c.restore)return false;
    for(u32 n=0;n<ALife::eHitTypeMax;++n){const auto type=static_cast<ALife::EHitType>(n);
        if(item.GetHitImmunity(type)!=c.hit[n]||a.m_ArtefactHitImmunities.GetHitImmunity(type)!=c.protection[n])return false;}
    return true;
}
}
template<class Base> class LocalMedusa final:public Base,public LocalUnit {
    const CInifile* settings_{pSettings};const IGame_Persistent* persistent_{g_pGamePersistent};
    const std::thread::id thread_{std::this_thread::get_id()};
    medusa_native::Config config_;IRender* renderer_{};IRenderVisual* model_{};
    explicit LocalMedusa(medusa_native::Config c):config_(std::move(c)){}
    bool context()const noexcept{return settings_==pSettings&&persistent_==g_pGamePersistent&&thread_==std::this_thread::get_id()&&jacket_native::context();}
    u16 flags()const noexcept{return u16(this->FCanTake|this->FCanTrade|this->Fbelt|this->Fruck|(config_.using_condition?this->FUsingCondition:0)|
        (config_.ruck?this->FRuckDefault:0)|(config_.sprint?this->FAllowSprint:0));}
    bool resources_exact(){
        const auto current=medusa_native::config();
        if(!current||!(*current==config_)||!ordinary_flags()||!medusa_native::numeric_exact(*this,config_)||
           this->m_activationObj||this->m_detectorObj||this->m_pTrailLight||this->m_bLightsEnabled!=config_.lights||this->m_CarringBoneID!=UINT16_MAX||
           this->m_ready_to_destroy||this->RenderHud()||this->IsPending()||this->GetState()!=this->eHidden||this->GetNextState()!=this->eHidden||this->m_current_motion_def||
           this->m_animation_slot!=config_.animation||(config_.particles.empty()?this->m_sParticlesName.size()!=0:this->m_sParticlesName!=config_.particles.c_str())||
           (config_.lights&&(this->m_fTrailLightRange!=config_.light_range||this->m_TrailLightColor.r!=config_.color[0]||
             this->m_TrailLightColor.g!=config_.color[1]||this->m_TrailLightColor.b!=config_.color[2])))return false;
        return config_.hud.empty()?!this->hud_sect.size():this->hud_sect==config_.hud.c_str();
    }
    bool prepare(){
        if(!context()||this->Visual()||this->H_Parent()||this->m_pInventory||this->getReady()||this->m_activationObj||this->m_detectorObj)return false;
        this->GetClassId()=config_.class_id;this->setID(UINT16_MAX);this->cName_set(medusa_recipe::section);this->cNameSect_set(medusa_recipe::section);
        this->CHudItemObject::_construct();this->m_section_id=medusa_recipe::section;this->m_ready_to_destroy=false;
        this->CInventoryItem::m_flags.assign(flags());this->m_can_trade=true;this->m_weight=config_.weight;this->m_cost=config_.cost;this->SetCondition(1.f);
        this->m_ItemCurrPlace.base_slot_id=config_.slot;this->m_fControlInertionFactor=config_.inertion;
        this->m_animation_slot=config_.animation;this->hud_sect=config_.hud.empty()?nullptr:config_.hud.c_str();
        this->RenderHud(FALSE);this->SetState(this->eHidden);this->SetNextState(this->eHidden);this->SetPending(FALSE);this->m_CarringBoneID=UINT16_MAX;
        this->CHitImmunity::LoadImmunities(config_.immunity.c_str(),pSettings);
        this->OXRMP_LoadPassiveArtefactParameters(medusa_recipe::section); // actual original stock numeric loader
        if constexpr(std::is_same_v<Base,CGraviArtefact>) this->m_fJumpHeight=config_.jump_height;
        if(!resources_exact()||!medusa_native::mesh_exists(config_))return false;
        auto* renderer=GEnv.Render;IRenderVisual* visual=renderer->model_Create(config_.model.c_str());
        struct Guard{IRender* owner;IRenderVisual*& ptr;~Guard(){if(ptr)owner->model_Delete(ptr);}} guard{renderer,visual};
        if(!visual||!jacket_native::model_intact(*visual)||!context()||renderer!=GEnv.Render)return false;
        const shared_str name(config_.model.c_str());renderer_=renderer;model_=visual;visual=nullptr;
        this->renderable.visual=model_;this->renderable.invisible=true;this->NameVisual=name;return true;
    }
public:
    ~LocalMedusa()override{
        if(this->m_pInventory||this->H_Parent()||this->getReady()||this->is_spawned()||this->processing_enabled()||this->m_activationObj||this->m_detectorObj||this->m_pTrailLight)std::terminate();
        if(model_){if(!context()||renderer_!=GEnv.Render||this->Visual()!=model_||this->cNameVisual()!=config_.model.c_str()||!jacket_native::model_intact(*model_))std::terminate();
            renderer_->model_Delete(this->renderable.visual);if(this->renderable.visual)std::terminate();this->NameVisual=nullptr;model_=nullptr;}
    }
    CInventoryItem& item()override{return *this;}
    CGameObject& object()override{return static_cast<CGameObject&>(*this);}
    bool ordinary_flags()const override{return this->CInventoryItem::m_flags.get()==flags();}
    void parent(IGameObject* p)override{this->Parent=p;}
    bool ActivateItem()override{return false;}
    void DeactivateItem()override{}
    bool Action(u16,u32)override{return false;}
    static std::unique_ptr<LocalUnit> create(const personal::Item& row){
        if(!medusa_recipe::item(row)||!jacket_native::context())return {};
        const auto c=medusa_native::config();if(!c)return {};
        if(c->class_id!=(std::is_same_v<Base,CGraviArtefact>?medusa_native::cop_class:medusa_native::native_class))return {};
        auto item=std::unique_ptr<LocalMedusa>(new LocalMedusa(*c));
        return item->prepare()?std::unique_ptr<LocalUnit>(std::move(item)):nullptr;
    }
    std::optional<personal::Item> exact(const CSE_ALifeItem& e,u16 logical){
        if(!logical||!context()||!resources_exact()||!model_||renderer_!=GEnv.Render||this->Visual()!=model_||!this->renderable.invisible||
           this->cNameVisual()!=config_.model.c_str()||!jacket_native::model_intact(*model_)||!medusa_native::native_entity(e,config_)||this->ID()!=e.ID||
           this->getReady()||this->is_spawned()||this->processing_enabled()||this->GetCForm()||this->physics_shell()||this->spatial.node_ptr||this->CurrSlot()!=NO_ACTIVE_SLOT)return {};
        if(this->m_pInventory){
            const auto* owner=dynamic_cast<const CActor*>(this->H_Parent());
            if(!owner||owner==g_actor||&owner->inventory()!=this->m_pInventory||this->CurrPlace()!=eItemPlaceRuck||
               std::count(this->m_pInventory->m_ruck.begin(),this->m_pInventory->m_ruck.end(),static_cast<CInventoryItem*>(this))!=1||
               std::count(this->m_pInventory->m_belt.begin(),this->m_pInventory->m_belt.end(),static_cast<CInventoryItem*>(this)))return {};
        }else if(this->H_Parent()||this->CurrPlace()!=eItemPlaceUndefined)return {};
        return personal::Item{logical,personal::Kind::medusa,1,1000,0};
    }
};
inline std::unique_ptr<LocalUnit> create_medusa_local(const personal::Item& row){
    const auto c=medusa_native::config();if(!c)return {};
    return c->class_id==medusa_native::cop_class?LocalMedusa<CGraviArtefact>::create(row):LocalMedusa<CElectricBall>::create(row);
}
inline CSE_ALifeItem* create_medusa_entity(const personal::Item& row){
    if(!medusa_recipe::item(row))return nullptr;const auto cfg=medusa_native::config();if(!cfg)return nullptr;
    auto* e=xr_new<CSE_ALifeItemArtefact>(medusa_recipe::section);if(!e)return nullptr;e->init();
    if(!medusa_native::native_entity(*e,*cfg)){xr_delete(e);return nullptr;}return e;
}
inline std::optional<personal::Item> medusa_exact(LocalUnit& local,const CSE_ALifeItem& e,u16 logical){
    if(auto* a=dynamic_cast<LocalMedusa<CGraviArtefact>*>(&local))return a->exact(e,logical);
    auto* a=dynamic_cast<LocalMedusa<CElectricBall>*>(&local);return a?a->exact(e,logical):std::nullopt;
}
}
