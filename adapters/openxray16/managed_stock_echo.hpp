#pragma once
#include "managed_stock_local.hpp"
#include "managed_echo_recipe.hpp"
#include "managed_stock_jacket.hpp" // shared genuine passive renderer resource/inverse
#include "SimpleDetector.h"
#include "xrEngine/defines.h"
namespace oxrmp::managed_supply {
class StockRuck;
namespace echo_native {
using cartridge_recipe::Reader;
struct Config {
    CLASS_ID class_id{};std::string model,hud,immunities;
    std::array<float,ALife::eHitTypeMax> immunity{};
    float weight{},inertion{},af{},zone{},visible{},decay{};
    u32 cost{},animation{};bool use_condition{},ruck{},sprint{};
    bool operator==(const Config& b)const{
        return std::tie(class_id,model,hud,immunities,immunity,weight,inertion,af,zone,visible,decay,cost,animation,use_condition,ruck,sprint)==
            std::tie(b.class_id,b.model,b.hud,b.immunities,b.immunity,b.weight,b.inertion,b.af,b.zone,b.visible,b.decay,b.cost,b.animation,b.use_condition,b.ruck,b.sprint);
    }
};
inline std::optional<Config> config(){
    const Reader r;const auto* s=echo_recipe::section;
    const auto cls=cartridge_recipe::echo_class(r);
    if(!cls||
       !r.expected(s,"quest_item",false,false)||!r.expected(s,"can_take",true,true)||!r.expected(s,"can_trade",true,true)||
       !r.expected(s,"belt",false,false)||!r.expected(s,"auto_attach",false,false)||!r.natural(s,"ef_detector_type",1,1))return {};
    Config c;c.class_id=*cls;const auto* mesh=r.text(s,"visual"),*hud=r.text(s,"hud"),*immune=r.text(s,"immunities_sect");
    if(!mesh||!hud||!*hud||xr_strlen(hud)>128||!r.ini->section_exist(hud)||!immune||!*immune||xr_strlen(immune)>128||!r.ini->section_exist(immune))return {};
    c.model=normalize_model(mesh);c.hud=hud;c.immunities=immune;if(c.model.empty())return {};
    const auto weight=r.number(s,"inv_weight",.001f,35.f);const auto cost=r.natural(s,"cost",1,10000000);
    const auto slot=r.natural(s,"slot",DETECTOR_SLOT-1,DETECTOR_SLOT-1),anim=r.present(s,"animation_slot")?r.natural(s,"animation_slot",1,13):std::optional<u32>(7);
    const auto condition=r.flag(s,"use_condition",false),ruck=r.flag(s,"default_to_ruck",true),sprint=r.flag(s,"sprint_allowed",true);
    const auto inertion=r.present(s,"control_inertion_factor")?r.number(s,"control_inertion_factor",.01f,100.f):std::optional<float>(1.f);
    if(!weight||!cost||!slot||!anim||!condition||!ruck||!sprint||!inertion)return {};
    c.weight=*weight;c.cost=*cost;c.animation=*anim;c.use_condition=*condition;c.ruck=*ruck;c.sprint=*sprint;c.inertion=*inertion;
    auto number=[&](float& out,const char* key,float lo,float hi,float fallback){
        const auto v=r.present(s,key)?r.number(s,key,lo,hi):std::optional<float>(fallback);
        if(!v||!std::isfinite(*v)||*v<lo||*v>hi)return false;out=*v;return true;
    };
    if(!number(c.af,"af_radius",.001f,100.f,30.f)||!number(c.zone,"radius",.001f,100.f,c.af)||
       !number(c.visible,"af_vis_radius",0.f,c.af,3.f)||!number(c.decay,"decay_rate",0.f,1.f,0.f))return {};
    if(r.present(s,"condition")&&!r.number(s,"condition",1.f,1.f))return {};
    for(auto key:{"health_value","food_value"})if(r.present(s,key)&&!r.natural(s,key,0,0))return {};
    c.immunity.fill(1.f);
    constexpr std::pair<ALife::EHitType,const char*> keys[]{{ALife::eHitTypeBurn,"burn_immunity"},{ALife::eHitTypeStrike,"strike_immunity"},
        {ALife::eHitTypeShock,"shock_immunity"},{ALife::eHitTypeWound,"wound_immunity"},{ALife::eHitTypeRadiation,"radiation_immunity"},
        {ALife::eHitTypeTelepatic,"telepatic_immunity"},{ALife::eHitTypeChemicalBurn,"chemical_burn_immunity"},
        {ALife::eHitTypeExplosion,"explosion_immunity"},{ALife::eHitTypeFireWound,"fire_wound_immunity"}};
    for(const auto& key:keys){const auto v=r.number(immune,key.second,0.f,100.f);if(!v)return {};c.immunity[key.first]=*v;}
    if(r.present(immune,"physic_strike_wound_immunity")){const auto x=r.number(immune,"physic_strike_wound_immunity",0.f,100.f);if(!x)return {};c.immunity[ALife::eHitTypePhysicStrike]=*x;}
    c.immunity[ALife::eHitTypeLightBurn]=c.immunity[ALife::eHitTypeBurn];return c;
}
// Public stock net_Spawn enters the full original detector Load path. In
// particular CDetectList::load continues without incrementing its index on
// a missing item section. Prove those local references are bounded/present
// BEFORE an irreversible CSE promotion. Do not actually load or play sound,
// populate a private touch list, run scripts or scan an artefact.
inline bool stock_sound_value(const char* raw){
    if(!raw||!*raw||xr_strlen(raw)>=192)return false;
    const int count=_GetItemCount(raw);if(count<1||count>3)return false;
    string256 part;_GetItem(raw,0,part);std::string path(part);
    if(path.empty()||path.size()>128||path.front()=='/'||path.front()=='\\')return false;
    for(auto& c:path){if(c=='/')c='\\';else if(c>='A'&&c<='Z')c=char(c-'A'+'a');
        if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='\\'||c=='.'))return false;}
    if(path.size()>4&&path.substr(path.size()-4)==".ogg")path.resize(path.size()-4);
    if(path.empty()||path.find('.')!=std::string::npos||path.back()=='\\'||path.find("\\\\")!=std::string::npos)return false;
    string_path file;if(!FS.exist(file,"$game_sounds$",(path+".ogg").c_str()))return false;
    for(int n=1;n<count;++n){_GetItem(raw,n,part);if(!*part)continue;
        const auto v=guest_actor::body_config::detail::scalar(part);if(!v||*v<0.f||*v>(n==1?10.f:100.f))return false;}
    return true;
}
inline bool world_loader_ready(){
    const Reader r;const auto* s=echo_recipe::section;
    if(!r.ini||!CallOfPripyatMode||ShadowOfChernobylMode||ClearSkyMode||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_sounds$"))return false;
    const auto sound=[&](const std::string& base){
        // Match original HUD_SOUND_ITEM::LoadSound base, base1, base2...
        // stop at first missing row. Refuse unbounded or malformed series.
        for(unsigned n=0;n<32;++n){const auto key=n?base+std::to_string(n):base;
            if(!r.present(s,key.c_str()))return true;if(!stock_sound_value(r.text(s,key.c_str())))return false;}
        return !r.present(s,(base+"32").c_str());
    };
    if(!sound("snd_bore")||!sound("snd_draw")||!sound("snd_holster"))return false;
    for(const auto* key:{"inv_name","inv_name_short"}){const auto* raw=r.text(s,key);if(!raw||!*raw||xr_strlen(raw)>128)return false;}
    if(r.present(s,"attach_angle_offset")){
        // Actual CAttachableItem::reload reads both vectors and a bone name
        // together even on an ordinary unparented newly spawned object.
        for(const auto* key:{"attach_angle_offset","attach_position_offset"}){
            const auto* raw=r.text(s,key);if(!raw||xr_strlen(raw)>128)return false;
            const auto xyz=guest_actor::body_config::detail::vector(raw);if(!xyz)return false;
            const auto v=r.ini->r_fvector3(s,key);if(v.x!=(*xyz)[0]||v.y!=(*xyz)[1]||v.z!=(*xyz)[2])return false;
            for(float axis:*xyz)if(std::abs(axis)>1000.f)return false;
        }
        const auto* bone=r.text(s,"attach_bone_name");if(!bone||!*bone||xr_strlen(bone)>128)return false;
    }
    const auto finite_positive=[&](const std::string& key){return !r.present(s,key.c_str())||bool(r.number(s,key.c_str(),.00001f,10000.f));};
    const auto bounded_text=[&](const std::string& key){const auto* raw=r.text(s,key.c_str());return !r.present(s,key.c_str())||(raw&&xr_strlen(raw)<=128);};
    if(!bounded_text("night_vision_particle"))return false;
    for(const std::string prefix:{"af","zone"}){
        unsigned n=1;
        for(;n<=128;++n){
            const auto num=std::to_string(n),cls=prefix+"_class_"+num;
            if(!r.present(s,cls.c_str()))break;
            const auto* sect=r.text(s,cls.c_str());
            if(!sect||!*sect||xr_strlen(sect)>128||!r.ini->section_exist(sect))return false; // stock invalid section would continue forever
            if(!finite_positive(prefix+"_min_freq_"+num)||!finite_positive(prefix+"_max_freq_"+num)||
               !finite_positive(prefix+"_radius_"+num)||!bounded_text(prefix+"_map_location_"+num)||!bounded_text(prefix+"_night_vision_particle_"+num)||
               !sound(prefix+"_sound_"+num+"_"))return false;
            const auto freq=prefix+"_freq_"+num;
            if(r.present(s,freq.c_str())){
                const auto* raw=r.text(s,freq.c_str());if(!raw||xr_strlen(raw)>128)return false;
                const std::string_view text(raw);const auto comma=text.find(',');if(comma==std::string_view::npos||text.find(',',comma+1)!=std::string_view::npos)return false;
                const auto x=guest_actor::body_config::detail::scalar(text.substr(0,comma)),y=guest_actor::body_config::detail::scalar(text.substr(comma+1));
                if(!x||!y||*x<.00001f||*y<.00001f||*x>10000.f||*y>10000.f)return false;
                const auto v=r.ini->r_fvector2(s,freq.c_str());if(v.x!=*x||v.y!=*y)return false;
            }
        }
        if(n==129&&r.present(s,(prefix+"_class_129").c_str()))return false;
    }
    return true;
}
inline bool native_entity(const CSE_ALifeItem& base,const Config& c){
    const auto* e=dynamic_cast<const CSE_ALifeItemDetector*>(&base);
    return e&&typeid(*e)==typeid(CSE_ALifeItemDetector)&&e->m_tClassID==c.class_id&&e->s_name.c_str()&&
        !std::strcmp(e->s_name.c_str(),echo_recipe::section)&&e->m_fCondition==1.f&&e->m_fMass==c.weight&&e->m_dwCost==c.cost&&
        e->m_ef_detector_type==1&&e->get_visual()&&normalize_model(e->get_visual())==c.model&&e->m_upgrades.empty();
}
inline bool mesh_exists(const Config& c){
    if(FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return false;
    string_path file;return FS.exist(file,"$game_meshes$",(c.model+".ogf").c_str());
}
}
// Actual stock CSimpleDetector in the protected CInventory, with no global
// Feel::Touch registration. Active private CAfList metadata and temporary
// exact contacts use native scan; never enter generic detector ToggleDetector,
// HUD Scan/animation, player HUD, sound, Lua, or stock spawn.
class LocalEcho final:public CSimpleDetector,public LocalUnit {
    friend class StockRuck;
    const CInifile* settings_{pSettings};const IGame_Persistent* persistent_{g_pGamePersistent};
    const std::thread::id thread_{std::this_thread::get_id()};
    echo_native::Config config_;
    IRender* renderer_{};IRenderVisual* model_{};bool equipped_{};
    explicit LocalEcho(echo_native::Config c):CSimpleDetector(true),config_(std::move(c)){}
    bool owner_context()const noexcept{return settings_==pSettings&&persistent_==g_pGamePersistent&&thread_==std::this_thread::get_id()&&jacket_native::context();}
    bool detached_lists()const noexcept{return m_artefacts.OXRMP_DetachedEmpty()&&m_zones.OXRMP_DetachedEmpty();}
    u16 flags()const noexcept{return u16(FCanTake|FCanTrade|Fruck|(config_.use_condition?FUsingCondition:0)|(config_.ruck?FRuckDefault:0)|(config_.sprint?FAllowSprint:0));}
    bool slot_exact()const{
        auto* inv=m_pInventory;const auto* self=static_cast<const CInventoryItem*>(this);
        if(!inv)return !equipped_&&!H_Parent()&&CurrPlace()==eItemPlaceUndefined&&CurrSlot()==NO_ACTIVE_SLOT;
        const auto* actor=dynamic_cast<const CActor*>(H_Parent());
        if(!actor||actor==g_actor||&actor->inventory()!=inv||inv->GetOwner()!=static_cast<const CInventoryOwner*>(actor)||
           std::count(inv->m_all.begin(),inv->m_all.end(),self)!=1||
           std::count(inv->m_ruck.begin(),inv->m_ruck.end(),self)!=(equipped_?0:1))return false;
        if(!equipped_)return CurrPlace()==eItemPlaceRuck&&CurrSlot()==NO_ACTIVE_SLOT;
        if(inv->LastSlot()<DETECTOR_SLOT||inv->GetActiveSlot()!=NO_ACTIVE_SLOT||inv->GetNextActiveSlot()!=NO_ACTIVE_SLOT||
           inv->GetPrevActiveSlot()!=NO_ACTIVE_SLOT||inv->ItemFromSlot(DETECTOR_SLOT)!=self||CurrPlace()!=eItemPlaceSlot||CurrSlot()!=DETECTOR_SLOT)return false;
        const CInventoryItem* outfit=inv->LastSlot()>=OUTFIT_SLOT?inv->ItemFromSlot(OUTFIT_SLOT):nullptr;
        if(outfit&&(!cartridge_recipe::matches_jacket(*outfit)||outfit->m_pInventory!=inv||outfit->object().H_Parent()!=actor||
           outfit->CurrPlace()!=eItemPlaceSlot||outfit->CurrSlot()!=OUTFIT_SLOT||std::count(inv->m_all.begin(),inv->m_all.end(),outfit)!=1||
           std::count(inv->m_ruck.begin(),inv->m_ruck.end(),outfit)))return false;
        if(inv->m_ruck.size()+1u+(outfit?1u:0u)!=inv->m_all.size())return false;
        for(u16 slot=inv->FirstSlot();slot<=inv->LastSlot();++slot)
            if(inv->ItemFromSlot(slot)!=(slot==DETECTOR_SLOT?self:slot==OUTFIT_SLOT?outfit:nullptr))return false;
        return true;
    }
    bool activate_ready(){
        return (!config_.use_condition||config_.decay==0.f)&&echo_native::world_loader_ready()&&
            pSettings->line_exist(echo_recipe::section,"af_class_1")&&detached_lists();
    }
    bool load_scan_metadata(){
        if(!activate_ready())return false;
        // Exact stock class/section/rank/radius loader, without shared HUD
        // sounds or map spots. No Feel::Touch registration occurs.
        m_artefacts.load(echo_recipe::section,"af",[this](const shared_str&){
            return ITEM_TYPE{.radius=m_fAfDetectRadius};
        },false);
        if(m_artefacts.OXRMP_DetachedConfigured())return true;
        m_artefacts.OXRMP_ClearDetachedMetadata();return false;
    }
    bool set_active(CInventory& inv,CSE_ALifeItem& base,const personal::Item& row,bool equip,std::size_t all_index,std::size_t offset){
        if(!echo_recipe::item(row)||m_pInventory!=&inv||!base.owner||!H_Parent()||base.ID_Parent!=H_Parent()->ID()||
           !exact(base,row.id)||equip==equipped_)return false;
        auto* actor=dynamic_cast<CActor*>(H_Parent());auto* self=static_cast<CInventoryItem*>(this);
        if(!actor||actor==g_actor||(equip&&!actor->g_Alive())||inv.LastSlot()<DETECTOR_SLOT||inv.m_slots.size()!=std::size_t(inv.LastSlot())+1u||all_index>=inv.m_all.size()||
           inv.m_all[all_index]!=self||inv.m_ruck.capacity()<inv.m_all.size()||inv.GetActiveSlot()!=NO_ACTIVE_SLOT||
           inv.GetNextActiveSlot()!=NO_ACTIVE_SLOT||inv.GetPrevActiveSlot()!=NO_ACTIVE_SLOT)return false;
        if(equip&&(!inv.IsSlotsUseful()||inv.m_blocked_slots.size()!=inv.m_slots.size()||inv.IsSlotBlocked(DETECTOR_SLOT)||
           offset>=inv.m_ruck.size()||inv.m_ruck[offset]!=self||inv.m_slots[DETECTOR_SLOT].m_pIItem))return false;
        if(!equip&&offset>inv.m_ruck.size())return false;
        if(equip){try{if(!load_scan_metadata())return false;}catch(...){m_artefacts.OXRMP_ClearDetachedMetadata();return false;}}
        auto change=[&](bool on){
            if(on)inv.m_ruck.erase(inv.m_ruck.begin()+offset);
            else inv.m_ruck.insert(inv.m_ruck.begin()+offset,self);
            inv.m_slots[DETECTOR_SLOT].m_pIItem=on?self:nullptr;
            m_ItemCurrPlace.type=on?eItemPlaceSlot:eItemPlaceRuck;m_ItemCurrPlace.slot_id=on?DETECTOR_SLOT:NO_ACTIVE_SLOT;
            // Real stock offhand detector state. Do NOT invoke ToggleDetector,
            // OnStateSwitch or global player HUD/animation/sound callbacks.
            m_bWorking=on;SetState(on?eIdle:eHidden);SetNextState(on?eIdle:eHidden);equipped_=on;
            inv.CalcTotalWeight();inv.InvalidateState();
        };
        change(equip);
        if(!equip)m_artefacts.OXRMP_ClearDetachedMetadata();
        try{if(exact(base,row.id))return true;}catch(...){}
        // Same native item/slot inverse; no additional CSE or logical row.
        try{
            if(!equip&&!load_scan_metadata())std::terminate();
            change(!equip);
            if(equip)m_artefacts.OXRMP_ClearDetachedMetadata();
            if(!exact(base,row.id))std::terminate();
        }catch(...){std::terminate();}
        return false;
    }
    bool resources_exact(){
        const auto now=echo_native::config();if(!now||!(*now==config_)||!ordinary_flags()||GetCondition()!=1.f||
           m_ready_to_destroy||BaseSlot()!=DETECTOR_SLOT||!slot_exact()||Weight()!=config_.weight||Cost()!=config_.cost||ef_detector_type()!=1||
           m_fControlInertionFactor!=config_.inertion||m_animation_slot!=config_.animation||hud_sect!=config_.hud.c_str()||RenderHud()||IsPending()||
           GetState()!=(equipped_?eIdle:eHidden)||GetNextState()!=GetState()||m_current_motion_def||m_bStopAtEndAnimIsRunning||
           (equipped_?(!m_bWorking||m_ui||m_bNeedActivation||m_artefacts.m_af_rank!=1||m_fAfDetectRadius!=config_.af||m_fRadius!=config_.zone||m_fAfVisRadius!=config_.visible||m_fDecayRate!=config_.decay||!m_artefacts.OXRMP_DetachedConfigured()||!m_zones.OXRMP_DetachedEmpty()):
             (!detached_lists()||!OXRMP_StockLooseDetectorOff(config_.af,config_.zone,config_.visible,config_.decay))))return false;
        for(u32 n=0;n<ALife::eHitTypeMax;++n)if(GetHitImmunity(static_cast<ALife::EHitType>(n))!=config_.immunity[n])return false;
        return true;
    }
    bool prepare(){
        if(!owner_context()||model_||Visual()||H_Parent()||m_pInventory||getReady()||!detached_lists())return false;
        GetClassId()=config_.class_id;setID(UINT16_MAX);cName_set(echo_recipe::section);cNameSect_set(echo_recipe::section);
        CHudItemObject::_construct();m_section_id=echo_recipe::section;m_ready_to_destroy=false;
        CInventoryItem::m_flags.assign(flags());m_can_trade=true;m_weight=config_.weight;m_cost=config_.cost;SetCondition(1.f);
        m_ItemCurrPlace.base_slot_id=DETECTOR_SLOT;m_fControlInertionFactor=config_.inertion;
        m_animation_slot=config_.animation;hud_sect=config_.hud.c_str();RenderHud(FALSE);SetState(eHidden);SetNextState(eHidden);SetPending(FALSE);
        CHitImmunity::LoadImmunities(config_.immunities.c_str(),pSettings);
        OXRMP_LoadDetectorParameters(echo_recipe::section); // actual original stock numeric loader only
        if(!resources_exact()||!echo_native::mesh_exists(config_))return false;
        auto* renderer=GEnv.Render;IRenderVisual* visual=renderer->model_Create(config_.model.c_str());
        struct Guard{IRender* owner;IRenderVisual*& ptr;~Guard(){if(ptr)owner->model_Delete(ptr);}} guard{renderer,visual};
        if(!visual||!jacket_native::model_intact(*visual)||!owner_context()||renderer!=GEnv.Render)return false;
        const shared_str name(config_.model.c_str());renderer_=renderer;model_=visual;visual=nullptr;
        renderable.visual=model_;renderable.invisible=true;NameVisual=name;return true;
    }
public:
    ~LocalEcho()override{
        if(m_pInventory||H_Parent()||getReady()||is_spawned()||processing_enabled()||!detached_lists()||equipped_||m_bWorking||m_ui)std::terminate();
        if(model_){if(!owner_context()||renderer_!=GEnv.Render||Visual()!=model_||cNameVisual()!=config_.model.c_str()||!jacket_native::model_intact(*model_))std::terminate();
            renderer_->model_Delete(renderable.visual);if(renderable.visual)std::terminate();NameVisual=nullptr;model_=nullptr;}
    }
    LocalEcho(const LocalEcho&)=delete;LocalEcho& operator=(const LocalEcho&)=delete;
    CInventoryItem& item()override{return *this;}
    CGameObject& object()override{return static_cast<CGameObject&>(*this);}
    bool ordinary_flags()const override{return CInventoryItem::m_flags.get()==flags();}
    void parent(IGameObject* p)override{Parent=p;}
    bool ActivateItem()override{return false;}
    void DeactivateItem()override{} // no generic HUD activation/deactivation
    static std::unique_ptr<LocalUnit> create(const personal::Item& row){
        if(!echo_recipe::item(row)||!jacket_native::context())return {};
        auto c=echo_native::config();if(!c)return {};
        auto item=std::unique_ptr<LocalEcho>(new LocalEcho(std::move(*c)));
        return item->prepare()?std::unique_ptr<LocalUnit>(std::move(item)):nullptr;
    }
    std::optional<personal::Item> exact(const CSE_ALifeItem& e,u16 logical){
        if(!logical||!owner_context()||GetClassId()!=config_.class_id||!resources_exact()||!model_||renderer_!=GEnv.Render||Visual()!=model_||!renderable.invisible||
           cNameVisual()!=config_.model.c_str()||!jacket_native::model_intact(*model_)||!echo_native::native_entity(e,config_)||ID()!=e.ID||
           getReady()||is_spawned()||processing_enabled()||GetCForm()||physics_shell()||spatial.node_ptr||
           !slot_exact())return {};
        return personal::Item{logical,personal::Kind::echo,1,1000,0};
    }
    bool can_activate(const CSE_ALifeItem& e,u16 logical){return !equipped_&&exact(e,logical)&&(!config_.use_condition||config_.decay==0.f)&&pSettings->line_exist(echo_recipe::section,"af_class_1");}
    bool active_exact(const CSE_ALifeItem& e,u16 logical){return equipped_&&exact(e,logical).has_value();}
    float detection_radius()const noexcept{return m_fAfDetectRadius;}
    float reveal_radius()const noexcept{return m_fAfVisRadius;}
    bool stock_contact(CArtefact& a){return equipped_&&m_artefacts.OXRMP_DetachedConfigured()&&m_artefacts.OXRMP_DetachedContact(&a);}
    bool scan_stock(const CSE_ALifeItem& e,u16 logical,const Fvector& position,const xr_vector<CArtefact*>& cohort){
        if(!active_exact(e,logical)||!H_Parent()||position.distance_to_sqr(H_Parent()->Position())>EPS_L*EPS_L||cohort.size()>64)return false;
        Position().set(position);
        const auto nearest=m_artefacts.OXRMP_ScanDetached(position,H_Parent(),m_fAfVisRadius,cohort);
        return (cohort.empty()?nearest.first==nullptr:nearest.first!=nullptr)&&active_exact(e,logical);
    }
    bool public_drop_ready(const CSE_ALifeItem& e,u16 logical,bool stock_load){
        // Stock CPhysicItem::net_Spawn requires a genuine kinematic
        // collision shell. Reuse the already audited rigid-root model
        // gate, never promote a passive static or unsupported joint rig.
        return config_.class_id==CLSID_DETECTOR_SIMPLE&&!equipped_&&exact(e,logical)&&model_&&jacket_native::world_model_ready(*model_)&&(!stock_load||echo_native::world_loader_ready());
    }
};
inline std::unique_ptr<LocalUnit> create_echo_local(const personal::Item& row){return LocalEcho::create(row);}
inline CSE_ALifeItem* create_echo_entity(const personal::Item& row){
    if(!echo_recipe::item(row))return nullptr;const auto cfg=echo_native::config();if(!cfg)return nullptr;
    auto* e=xr_new<CSE_ALifeItemDetector>(echo_recipe::section);if(!e)return nullptr;e->init();
    if(!echo_native::native_entity(*e,*cfg)){xr_delete(e);return nullptr;}return e;
}
inline std::optional<personal::Item> echo_exact(LocalUnit& local,const CSE_ALifeItem& e,u16 logical){
    auto* detector=dynamic_cast<LocalEcho*>(&local);return detector?detector->exact(e,logical):std::nullopt;
}
}
