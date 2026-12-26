#pragma once
#include "managed_stock_local.hpp"
#include "managed_medusa_recipe.hpp"
#include "managed_stock_jacket.hpp"
#include "ElectricBall.h"
#include <cstdio>

namespace oxrmp::managed_supply {
namespace medusa_native {
using cartridge_recipe::Reader;
inline constexpr CLASS_ID native_class=xray::make_clsid("SCRPTART"); // pinned CElectricBall/CSE_ALifeItemArtefact
struct Config {
    std::string model,hud,immunity,absorption,particles;
    std::array<float,ALife::eHitTypeMax> hit{},protection{};
    std::array<float,5> restore{};
    std::array<float,3> color{};
    float weight{},extra{},inertion{},light_range{};
    u32 cost{},animation{},rank{};u16 slot{};
    bool lights{},using_condition{},ruck{},sprint{};
    bool operator==(const Config& b)const{
        return std::tie(model,hud,immunity,absorption,particles,hit,protection,restore,color,weight,extra,inertion,light_range,
            cost,animation,rank,slot,lights,using_condition,ruck,sprint)==std::tie(b.model,b.hud,b.immunity,b.absorption,b.particles,b.hit,
            b.protection,b.restore,b.color,b.weight,b.extra,b.inertion,b.light_range,b.cost,b.animation,b.rank,b.slot,b.lights,b.using_condition,b.ruck,b.sprint);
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
    if(!r.ini||!g_object_factory||GMLib.GetLibraryVersion()<GAMEMTL_VERSION_CS||item_script_policy::protected_section(r.ini,s)||
       !r.cls(s,native_class)||!r.expected(s,"quest_item",false,false)||!r.expected(s,"can_take",true,true)||
       !r.expected(s,"can_trade",true,true)||!r.expected(s,"belt",true,false)||!r.expected(s,"can_be_controlled",true,false)||
       r.ini->line_exist("artefact_spawn_zones",s))return {};
    Config c;const auto* visual=r.text(s,"visual"),*immune=r.text(s,"immunities_sect"),*absorb=r.text(s,"hit_absorbation_sect");
    if(!visual||!immune||!*immune||xr_strlen(immune)>128||!absorb||!*absorb||xr_strlen(absorb)>128||
       !r.ini->section_exist(immune)||!r.ini->section_exist(absorb))return {};
    c.model=normalize_model(visual);c.immunity=immune;c.absorption=absorb;
    if(c.model.empty()||!load_table(r,immune,c.hit,false)||!load_table(r,absorb,c.protection,true))return {};
    if(const auto* hud=r.text(s,"hud")){if(!*hud||xr_strlen(hud)>128||!r.ini->section_exist(hud))return {};c.hud=hud;}
    if(const auto* particles=r.text(s,"particles")){if(xr_strlen(particles)>160)return {};c.particles=particles;}
    const auto weight=r.number(s,"inv_weight",.001f,35.f);const auto cost=r.natural(s,"cost",1,10000000),animation=r.natural(s,"animation_slot",0,64);
    const auto rank=r.natural(s,"af_rank",1,1);
    const auto slot=r.present(s,"slot")?r.natural(s,"slot",ARTEFACT_SLOT-1,ARTEFACT_SLOT-1):std::optional<u32>(UINT32_MAX);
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
    return e&&typeid(*e)==typeid(CSE_ALifeItemArtefact)&&e->m_tClassID==native_class&&e->s_name.c_str()&&
        !std::strcmp(e->s_name.c_str(),medusa_recipe::section)&&e->m_fCondition==1.f&&e->m_fAnomalyValue==100.f&&
        e->m_fMass==c.weight&&e->m_dwCost==c.cost&&e->get_visual()&&normalize_model(e->get_visual())==c.model&&e->m_upgrades.empty();
}
inline bool numeric_exact(CArtefact& a,const Config& c){
    auto& item=static_cast<CInventoryItem&>(a);
    if(item.GetCondition()!=1.f||item.Weight()!=c.weight||item.Cost()!=c.cost||item.BaseSlot()!=c.slot||
       item.IsUsingCondition()!=c.using_condition||item.RuckDefault()!=c.ruck||item.IsSprintAllowed()!=c.sprint||
       item.GetControlInertionFactor()!=c.inertion||a.GetAfRank()!=c.rank||a.m_bCanSpawnZone||a.AdditionalInventoryWeight()!=c.extra||
       std::array<float,5>{a.GetHealthPower(),a.GetRadiationPower(),a.GetSatietyPower(),a.GetPowerPower(),a.GetBleedingPower()}!=c.restore)return false;
    for(u32 n=0;n<ALife::eHitTypeMax;++n){const auto type=static_cast<ALife::EHitType>(n);
        if(item.GetHitImmunity(type)!=c.hit[n]||a.m_ArtefactHitImmunities.GetHitImmunity(type)!=c.protection[n])return false;}
    return true;
}
}
class LocalMedusa final:public CElectricBall,public LocalUnit {
    const CInifile* settings_{pSettings};const IGame_Persistent* persistent_{g_pGamePersistent};
    const std::thread::id thread_{std::this_thread::get_id()};
    medusa_native::Config config_;IRender* renderer_{};IRenderVisual* model_{};
    explicit LocalMedusa(medusa_native::Config c):config_(std::move(c)){}
    bool context()const noexcept{return settings_==pSettings&&persistent_==g_pGamePersistent&&thread_==std::this_thread::get_id()&&jacket_native::context();}
    u16 flags()const noexcept{return u16(FCanTake|FCanTrade|Fbelt|Fruck|(config_.using_condition?FUsingCondition:0)|
        (config_.ruck?FRuckDefault:0)|(config_.sprint?FAllowSprint:0));}
    bool resources_exact(){
        const auto current=medusa_native::config();
        if(!current||!(*current==config_)||!ordinary_flags()||!medusa_native::numeric_exact(*this,config_)||
           m_activationObj||m_detectorObj||m_pTrailLight||m_bLightsEnabled!=config_.lights||m_CarringBoneID!=UINT16_MAX||
           m_ready_to_destroy||RenderHud()||IsPending()||GetState()!=eHidden||GetNextState()!=eHidden||m_current_motion_def||
           m_animation_slot!=config_.animation||(config_.particles.empty()?m_sParticlesName.size()!=0:m_sParticlesName!=config_.particles.c_str())||
           (config_.lights&&(m_fTrailLightRange!=config_.light_range||m_TrailLightColor.r!=config_.color[0]||
             m_TrailLightColor.g!=config_.color[1]||m_TrailLightColor.b!=config_.color[2])))return false;
        return config_.hud.empty()?!hud_sect.size():hud_sect==config_.hud.c_str();
    }
    bool prepare(){
        if(!context()||Visual()||H_Parent()||m_pInventory||getReady()||m_activationObj||m_detectorObj)return false;
        GetClassId()=medusa_native::native_class;setID(UINT16_MAX);cName_set(medusa_recipe::section);cNameSect_set(medusa_recipe::section);
        CHudItemObject::_construct();m_section_id=medusa_recipe::section;m_ready_to_destroy=false;
        CInventoryItem::m_flags.assign(flags());m_can_trade=true;m_weight=config_.weight;m_cost=config_.cost;SetCondition(1.f);
        m_ItemCurrPlace.base_slot_id=config_.slot;m_fControlInertionFactor=config_.inertion;
        m_animation_slot=config_.animation;hud_sect=config_.hud.empty()?nullptr:config_.hud.c_str();
        RenderHud(FALSE);SetState(eHidden);SetNextState(eHidden);SetPending(FALSE);m_CarringBoneID=UINT16_MAX;
        CHitImmunity::LoadImmunities(config_.immunity.c_str(),pSettings);
        OXRMP_LoadPassiveArtefactParameters(medusa_recipe::section); // actual original stock numeric loader
        if(!resources_exact()||!medusa_native::mesh_exists(config_))return false;
        auto* renderer=GEnv.Render;IRenderVisual* visual=renderer->model_Create(config_.model.c_str());
        struct Guard{IRender* owner;IRenderVisual*& ptr;~Guard(){if(ptr)owner->model_Delete(ptr);}} guard{renderer,visual};
        if(!visual||!jacket_native::model_intact(*visual)||!context()||renderer!=GEnv.Render)return false;
        const shared_str name(config_.model.c_str());renderer_=renderer;model_=visual;visual=nullptr;
        renderable.visual=model_;renderable.invisible=true;NameVisual=name;return true;
    }
public:
    ~LocalMedusa()override{
        if(m_pInventory||H_Parent()||getReady()||is_spawned()||processing_enabled()||m_activationObj||m_detectorObj||m_pTrailLight)std::terminate();
        if(model_){if(!context()||renderer_!=GEnv.Render||Visual()!=model_||cNameVisual()!=config_.model.c_str()||!jacket_native::model_intact(*model_))std::terminate();
            renderer_->model_Delete(renderable.visual);if(renderable.visual)std::terminate();NameVisual=nullptr;model_=nullptr;}
    }
    CInventoryItem& item()override{return *this;}
    CGameObject& object()override{return static_cast<CGameObject&>(*this);}
    bool ordinary_flags()const override{return CInventoryItem::m_flags.get()==flags();}
    void parent(IGameObject* p)override{Parent=p;}
    bool ActivateItem()override{return false;}
    void DeactivateItem()override{}
    bool Action(u16,u32)override{return false;}
    static std::unique_ptr<LocalUnit> create(const personal::Item& row){
        if(!medusa_recipe::item(row)||!jacket_native::context())return {};
        const auto c=medusa_native::config();if(!c)return {};
        auto item=std::unique_ptr<LocalMedusa>(new LocalMedusa(*c));
        return item->prepare()?std::unique_ptr<LocalUnit>(std::move(item)):nullptr;
    }
    std::optional<personal::Item> exact(const CSE_ALifeItem& e,u16 logical){
        if(!logical||!context()||!resources_exact()||!model_||renderer_!=GEnv.Render||Visual()!=model_||!renderable.invisible||
           cNameVisual()!=config_.model.c_str()||!jacket_native::model_intact(*model_)||!medusa_native::native_entity(e,config_)||ID()!=e.ID||
           getReady()||is_spawned()||processing_enabled()||GetCForm()||physics_shell()||spatial.node_ptr||CurrSlot()!=NO_ACTIVE_SLOT)return {};
        if(m_pInventory){
            const auto* owner=dynamic_cast<const CActor*>(H_Parent());
            if(!owner||owner==g_actor||&owner->inventory()!=m_pInventory||CurrPlace()!=eItemPlaceRuck||
               std::count(m_pInventory->m_ruck.begin(),m_pInventory->m_ruck.end(),static_cast<CInventoryItem*>(this))!=1||
               std::count(m_pInventory->m_belt.begin(),m_pInventory->m_belt.end(),static_cast<CInventoryItem*>(this)))return {};
        }else if(H_Parent()||CurrPlace()!=eItemPlaceUndefined)return {};
        return personal::Item{logical,personal::Kind::medusa,1,1000,0};
    }
};
inline std::unique_ptr<LocalUnit> create_medusa_local(const personal::Item& row){return LocalMedusa::create(row);}
inline CSE_ALifeItem* create_medusa_entity(const personal::Item& row){
    if(!medusa_recipe::item(row))return nullptr;const auto cfg=medusa_native::config();if(!cfg)return nullptr;
    auto* e=xr_new<CSE_ALifeItemArtefact>(medusa_recipe::section);if(!e)return nullptr;e->init();
    if(!medusa_native::native_entity(*e,*cfg)){xr_delete(e);return nullptr;}return e;
}
inline std::optional<personal::Item> medusa_exact(LocalUnit& local,const CSE_ALifeItem& e,u16 logical){
    auto* a=dynamic_cast<LocalMedusa*>(&local);return a?a->exact(e,logical):std::nullopt;
}
}
