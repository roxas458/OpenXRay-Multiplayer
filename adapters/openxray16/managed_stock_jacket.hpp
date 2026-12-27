#pragma once
#include "managed_stock_local.hpp"
#include "managed_jacket_recipe.hpp"
#include "managed_stock_cartridge.hpp"
#include "corpse_rig_native.hpp"
#include "oxrmp/appearance.hpp"
#include "oxrmp/local_lifetime.hpp"
#include "StalkerOutfit.h"
#include "Actor.h"
#include "Inventory.h"
#include "game_type.h"
#include "xrEngine/defines.h"
#include "xrServerEntities/inventory_space.h"
#include "Include/xrRender/Kinematics.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include "xrCore/Animation/Bone.hpp"
#include "xrEngine/Render.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/IGame_Level.h"
#include "object_factory.h"
#include <memory>
#include <exception>
#include <cstdlib>
#include <algorithm>
#include <thread>
#include <string_view>
#include <tuple>
#include <typeinfo>
extern ENGINE_API bool g_bRendering;
namespace oxrmp::native_guest {class HostParticipant;}
namespace oxrmp::managed_supply {
namespace jacket_native {
using cartridge_recipe::Reader;
struct Config {
    std::optional<personal::OutfitSection> section;
    CLASS_ID class_id{};std::string model,actor_visual,immunities,bones,nightvision,icon;
    std::array<float,ALife::eHitTypeMax> protection{},immunity{};
    std::array<float,5> restore{};
    float weight{},power_loss{},extra_weight{},extra_weight2{},hit_fraction{},inertion{};
    u32 cost{},equipment{},artefacts{};SBoneProtections::HitFractionType fraction_type{};
    bool helmet{},ruck{},sprint{};
    bool operator==(const Config& b)const{
        return std::tie(section,class_id,model,actor_visual,immunities,bones,nightvision,icon,protection,immunity,restore,weight,power_loss,extra_weight,extra_weight2,
            hit_fraction,inertion,cost,equipment,artefacts,fraction_type,helmet,ruck,sprint)==
            std::tie(b.section,b.class_id,b.model,b.actor_visual,b.immunities,b.bones,b.nightvision,b.icon,b.protection,b.immunity,b.restore,b.weight,b.power_loss,b.extra_weight,b.extra_weight2,
            b.hit_fraction,b.inertion,b.cost,b.equipment,b.artefacts,b.fraction_type,b.helmet,b.ruck,b.sprint);
    }
};
inline bool context()noexcept{return g_pGamePersistent&&g_pGameLevel&&GEnv.Render&&!g_bRendering&&!GEnv.isDedicatedServer;}
inline std::optional<Config> config(std::optional<personal::OutfitSection> section={}){
    const Reader r;const auto* s=jacket_recipe::section_for(section);if(!s)return {};
    const auto cls=cartridge_recipe::jacket_class(r,section);
    if(!cls||
       !r.expected(s,"quest_item",false,false)||!r.expected(s,"can_take",true,true)||!r.expected(s,"can_trade",true,true)||
       !r.expected(s,"belt",false,false)||!r.expected(s,"use_condition",true,true))return {};
    Config c;c.section=section;c.class_id=*cls;const auto* mesh=r.text(s,"visual"),*actor=r.text(s,"actor_visual"),*immune=r.text(s,"immunities_sect"),*icon=r.text(s,"full_icon_name");
    if(!mesh||!actor||!immune||!icon||!*immune||!*icon||xr_strlen(immune)>128||xr_strlen(actor)>256||xr_strlen(icon)>128||!r.ini->section_exist(immune))return {};
    c.model=normalize_model(mesh);c.actor_visual=actor;c.immunities=immune;c.icon=icon;
    if(c.model.empty()||normalize_model(actor).empty())return {};
    const auto weight=r.number(s,"inv_weight",.001f,35.f);const auto cost=r.natural(s,"cost",1,10000000);
    const auto slot=r.natural(s,"slot",OUTFIT_SLOT-1,OUTFIT_SLOT-1),equipment=r.natural(s,"ef_equipment_type",0,INT32_MAX);
    const auto ruck=r.flag(s,"default_to_ruck",true),sprint=r.flag(s,"sprint_allowed",true),helmet=r.flag(s,"helmet_avaliable",true);
    const auto inertion=r.present(s,"control_inertion_factor")?r.number(s,"control_inertion_factor",.01f,100.f):std::optional<float>(1.f);
    if(!weight||!cost||!slot||!equipment||!ruck||!sprint||!helmet||!inertion)return {};
    c.weight=*weight;c.cost=*cost;c.equipment=*equipment;c.ruck=*ruck;c.sprint=*sprint;c.helmet=*helmet;c.inertion=*inertion;
    for(auto key:{"health_value","food_value"})if(r.present(s,key)&&!r.natural(s,key,0,0))return {};
    if(r.present(s,"condition")&&!r.number(s,"condition",1.f,1.f))return {};
    auto number=[&](float& out,const char* section,const char* key,float lo,float hi,std::optional<float> missing={}){
        const auto v=r.present(section,key)?r.number(section,key,lo,hi):missing;
        if(!v||!std::isfinite(*v)||*v<lo||*v>hi)return false;out=*v;return true;
    };
    if(!number(c.power_loss,s,"power_loss",0.f,1.f,1.f)||!number(c.extra_weight,s,"additional_inventory_weight",-100.f,100.f)||
       !number(c.extra_weight2,s,"additional_inventory_weight2",-100.f,100.f))return {};
    constexpr const char* restore_keys[]{"health_restore_speed","radiation_restore_speed","satiety_restore_speed","power_restore_speed","bleeding_restore_speed"};
    for(unsigned n=0;n<c.restore.size();++n)if(!number(c.restore[n],s,restore_keys[n],-100.f,100.f,0.f))return {};
    constexpr std::pair<ALife::EHitType,const char*> protections[]{{ALife::eHitTypeBurn,"burn_protection"},{ALife::eHitTypeStrike,"strike_protection"},
        {ALife::eHitTypeShock,"shock_protection"},{ALife::eHitTypeWound,"wound_protection"},{ALife::eHitTypeRadiation,"radiation_protection"},
        {ALife::eHitTypeTelepatic,"telepatic_protection"},{ALife::eHitTypeChemicalBurn,"chemical_burn_protection"},{ALife::eHitTypeExplosion,"explosion_protection"}};
    c.protection.fill(1.f);for(const auto& row:protections)if(!number(c.protection[row.first],s,row.second,-100.f,100.f))return {};
    if(!number(c.protection[ALife::eHitTypeFireWound],s,"fire_wound_protection",-100.f,100.f,0.f)||
       !number(c.protection[ALife::eHitTypePhysicStrike],s,"physic_strike_protection",-100.f,100.f,c.protection[ALife::eHitTypeStrike]))return {};
    c.protection[ALife::eHitTypeLightBurn]=c.protection[ALife::eHitTypeBurn];
    c.immunity.fill(1.f);
    constexpr std::pair<ALife::EHitType,const char*> immunities[]{{ALife::eHitTypeBurn,"burn_immunity"},{ALife::eHitTypeStrike,"strike_immunity"},
        {ALife::eHitTypeShock,"shock_immunity"},{ALife::eHitTypeWound,"wound_immunity"},{ALife::eHitTypeRadiation,"radiation_immunity"},
        {ALife::eHitTypeTelepatic,"telepatic_immunity"},{ALife::eHitTypeChemicalBurn,"chemical_burn_immunity"},{ALife::eHitTypeExplosion,"explosion_immunity"},
        {ALife::eHitTypeFireWound,"fire_wound_immunity"}};
    for(const auto& row:immunities)if(!number(c.immunity[row.first],immune,row.second,0.f,100.f))return {};
    if(!number(c.immunity[ALife::eHitTypePhysicStrike],immune,"physic_strike_wound_immunity",0.f,100.f,1.f))return {};
    c.immunity[ALife::eHitTypeLightBurn]=c.immunity[ALife::eHitTypeBurn];
    c.fraction_type=SBoneProtections::HitFractionNPC;c.hit_fraction=.1f;
    if(r.present(s,"hit_fraction_actor")){
        if(!number(c.hit_fraction,s,"hit_fraction_actor",0.f,1.f))return {};
        c.fraction_type=r.present(s,"fire_wound_protection")?SBoneProtections::HitFractionActorCS:SBoneProtections::HitFractionActorCOP;
    }
    auto optional_section=[&](const char* key,std::string& value){
        if(!r.present(s,key))return true;const auto* raw=r.text(s,key);if(!raw||xr_strlen(raw)>128)return false;
        value=raw;return value.empty()||r.ini->section_exist(raw);
    };
    if(!optional_section("bones_koeff_protection",c.bones)||!optional_section("nightvision_sect",c.nightvision))return {};
    if(r.present(s,"artefact_count")){const auto x=r.natural(s,"artefact_count",0,5);if(!x)return {};c.artefacts=*x;}
    if(section&&c.artefacts!=2)return {}; // actual original Sunrise stock capacity
    return c;
}
// Strict bounded review of the exact source consumed by native
// SBoneProtections::reload. Only CoP actor hit-fraction semantics are
// supported here. The stock parser maps an absent optional pass-bullet
// column to empty text/atof("") == 0; malformed or unknown bone rows are
// refused before the original loader's unchecked s16 conversion.
inline bool same_bone_table(const SBoneProtections& a,const SBoneProtections& b)noexcept{
    if(a.m_hitFracType!=b.m_hitFracType||a.m_fHitFrac!=b.m_fHitFrac||a.m_bones_koeff.size()!=b.m_bones_koeff.size())return false;
    for(const auto& row:a.m_bones_koeff){const auto it=b.m_bones_koeff.find(row.first);
        if(it==b.m_bones_koeff.end()||row.second.koeff!=it->second.koeff||row.second.armor!=it->second.armor||row.second.BonePassBullet!=it->second.BonePassBullet)return false;}
    return true;
}
// Stable exact native restoration fingerprint, including original loaded
// outfit parameters and the actual installed ordered armor table. No object
// address, guessed bone name, display permille or peer input is hashed.
inline std::uint64_t armor_signature(const Config& c,const SBoneProtections& table){
    if(table.m_bones_koeff.empty()||table.m_bones_koeff.size()>65||table.m_hitFracType!=c.fraction_type||
       table.m_fHitFrac!=c.hit_fraction||!table.m_bones_koeff.count(static_cast<s16>(BI_NONE)))return 0;
    std::uint64_t h=UINT64_C(14695981039346656037);bool finite=true;
    const auto byte=[&](unsigned b){h^=std::uint8_t(b);h*=UINT64_C(1099511628211);};
    const auto word=[&](std::uint64_t v,unsigned n){while(n--){byte(unsigned(v&255u));v>>=8;}};
    const auto real=[&](float v){if(!std::isfinite(v))finite=false;word(managed_wound::bits(v),4);};
    const auto text=[&](const std::string& v){if(v.size()>512){finite=false;return;}word(v.size(),2);for(unsigned char x:v)byte(x);};
    word(static_cast<std::uint64_t>(c.class_id),8);
    if(c.section)word(std::uint8_t(*c.section),1); // historical novice signature unchanged
    for(const auto* name:{&c.model,&c.actor_visual,&c.immunities,&c.bones,&c.nightvision,&c.icon})text(*name);
    for(float v:c.protection)real(v);for(float v:c.immunity)real(v);for(float v:c.restore)real(v);
    for(float v:{c.weight,c.power_loss,c.extra_weight,c.extra_weight2,c.hit_fraction,c.inertion})real(v);
    for(auto v:{c.cost,c.equipment,c.artefacts,static_cast<u32>(c.fraction_type)})word(v,4);
    for(bool v:{c.helmet,c.ruck,c.sprint})byte(v?1:0);
    word(table.m_bones_koeff.size(),2);
    for(const auto& row:table.m_bones_koeff){word(static_cast<u16>(row.first),2);real(row.second.koeff);real(row.second.armor);byte(row.second.BonePassBullet?1:0);}
    return finite?h:0;
}
inline std::optional<SBoneProtections> stock_bone_table(const Config& c,IKinematics& rig){
    if(!pSettings||!CallOfPripyatMode||ShadowOfChernobylMode||ClearSkyMode||!IsGameTypeSingle()||
       c.bones.empty()||c.fraction_type!=SBoneProtections::HitFractionActorCOP||c.hit_fraction<0.f||c.hit_fraction>1.f||
       !pSettings->section_exist(c.bones.c_str())||!corpse_pose::native_rig::signature(rig))return {};
    const auto& section=pSettings->r_section(c.bones.c_str());if(section.Data.size()>128)return {};
    SBoneProtections expected;expected.m_hitFracType=c.fraction_type;expected.m_fHitFrac=c.hit_fraction;
    const s16 fallback=static_cast<s16>(BI_NONE);
    expected.m_bones_koeff.emplace(fallback,SBoneProtections::BoneProtection{});
    bool default_seen=false;std::array<bool,64> seen{};
    for(const auto& row:section.Data){
        const auto* name=row.first.c_str();const auto* raw=row.second.c_str();
        if(!name||!*name||xr_strlen(name)>128||!raw||!*raw||xr_strlen(raw)>=128)return {};
        if(!std::strcmp(name,SBoneProtections::HIT_FRACTION)||!std::strcmp(name,SBoneProtections::HIT_FRACTION_NPC))continue;
        const auto columns=_GetItemCount(raw);if(columns<2||columns>3)return {};
        string256 part;std::array<float,3> values{};
        for(int i=0;i<columns;++i){_GetItem(raw,i,part);const auto value=guest_actor::body_config::detail::scalar(part);
            if(!value||!std::isfinite(*value)||*value!=static_cast<float>(std::atof(part)))return {};values[i]=*value;}
        if(values[0]<0.f||values[0]>100.f||values[1]<-1.f||values[1]>1000.f||(values[2]!=0.f&&values[2]!=1.f))return {};
        SBoneProtections::BoneProtection protection{values[0],values[1],values[2]>.5f};
        if(!std::strcmp(name,"default")){
            if(default_seen)return {};default_seen=true;expected.m_bones_koeff[fallback]=protection;
        }else{
            const auto bone=rig.LL_BoneID(row.first);
            if(bone==BI_NONE||bone>=rig.LL_BoneCount()||bone>=seen.size()||seen[bone])return {};
            seen[bone]=true;expected.m_bones_koeff.emplace(static_cast<s16>(bone),protection);
        }
    }
    SBoneProtections actual;actual.m_hitFracType=c.fraction_type;actual.m_fHitFrac=c.hit_fraction;
    // Load the exact ACTUAL original table using the prospective actual
    // rig, never CurrentViewEntity() or a peer-supplied bone name.
    actual.reload(shared_str(c.bones.c_str()),&rig);
    return same_bone_table(actual,expected)?std::optional<SBoneProtections>(std::move(actual)):std::nullopt;
}
inline bool native_entity(const CSE_ALifeItem& base,const Config& c,float wear=1.f){
    const auto* e=dynamic_cast<const CSE_ALifeItemCustomOutfit*>(&base);
    return e&&typeid(*e)==typeid(CSE_ALifeItemCustomOutfit)&&e->m_tClassID==c.class_id&&e->s_name.c_str()&&
        jacket_recipe::section_for(c.section)&&!std::strcmp(e->s_name.c_str(),jacket_recipe::section_for(c.section))&&personal::condition_word(e->m_fCondition)==personal::condition_word(wear)&&personal::condition_word(wear)&&e->m_fMass==c.weight&&e->m_dwCost==c.cost&&
        e->m_ef_equipment_type==c.equipment&&e->get_visual()&&normalize_model(e->get_visual())==c.model&&e->m_upgrades.empty();
}
inline bool mesh_exists(const Config& c){
    if(FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return false;
    string_path file;return FS.exist(file,"$game_meshes$",(c.model+".ogf").c_str());
}
inline bool model_intact(IRenderVisual& model){
    const auto& vis=model.getVisData();if(!_valid(vis.box.vMin)||!_valid(vis.box.vMax)||!_valid(vis.sphere)||vis.sphere.R<=0.f)return false;
    auto* k=model.dcast_PKinematics();auto* anim=model.dcast_PKinematicsAnimated();
    if(anim&&(anim->GetUpdateTracksCalback()||anim->GetBlendDestroyCallback()))return false;
    if(!k)return !anim; // ordinary stock loose outfit can be a static visual
    if(!k->LL_BoneCount()||k->LL_BoneCount()>64||k->GetUpdateCallback()||k->GetUpdateCallbackParam())return false;
    for(u16 n=0;n<k->LL_BoneCount();++n){auto& b=k->LL_GetBoneInstance(n);if(b.callback()||b.callback_param())return false;}
    return true;
}
// The ordinary CPhysicItem::net_Spawn and CPHShellSimpleCreator expect a
// genuine kinematic model with collision shapes. Passive custody may load
// a static visual, but it MUST NOT promote that visual to stock physics.
// First promoted outfit variant is a bounded rigid-root physics shell.
inline bool world_model_ready(IRenderVisual& model){
    auto* k=model.dcast_PKinematics();if(!k||k->dcast_RenderVisual()!=&model||!model_intact(model)||!corpse_pose::native_rig::signature(*k))return false;
    const auto count=k->LL_BoneCount(),root=k->LL_GetBoneRoot();
    if(!k->LL_GetBoneVisible(root))return false;
    const auto positive=[](float v){return std::isfinite(v)&&v>.001f&&v<=10.f;};
    const auto extent=[&](const Fvector& v){return positive(v.x)&&positive(v.y)&&positive(v.z);};
    for(u16 n=0;n<count;++n){
        const auto& bone=k->GetBoneData(n);const auto& shape=bone.get_shape();
        if(bone.get_IK_data().ik_flags.test(SJointIKData::flBreakable))return false;
        if(n!=root){if(shape.type!=SBoneShape::stNone&&!shape.flags.test(SBoneShape::sfNoPhysics))return false;continue;}
        if(shape.flags.test(SBoneShape::sfNoPhysics)||!shape.Valid()||!std::isfinite(bone.get_mass())||bone.get_mass()<=0.f||bone.get_mass()>1000.f||
           !_valid(bone.get_center_of_mass())||!_valid(bone.get_obb())||!extent(bone.get_obb().m_halfsize))return false;
        const auto mat=bone.GetMaterialName();auto idx=bone.get_game_mtl_idx();
        if(idx==UINT16_MAX){if(!mat.c_str()||!GMLib.GetMaterial(mat.c_str()))return false;idx=GMLib.GetMaterialIdx(mat.c_str());}
        if(idx>=GMLib.CountMaterial()||!GMLib.GetMaterialByIdx(idx))return false;
        switch(shape.type){
        case SBoneShape::stBox:if(!_valid(shape.box)||!extent(shape.box.m_halfsize))return false;break;
        case SBoneShape::stSphere:if(!_valid(shape.sphere)||!positive(shape.sphere.R))return false;break;
        case SBoneShape::stCylinder:if(!_valid(shape.cylinder)||!positive(shape.cylinder.m_height)||!positive(shape.cylinder.m_radius)||
            !std::isfinite(shape.cylinder.m_direction.square_magnitude())||std::abs(shape.cylinder.m_direction.square_magnitude()-1.f)>.001f)return false;break;
        default:return false;
        }
    }
    return true;
}
}
// Actual stock CStalkerOutfit carried in a real protected CInventory. The
// private native outfit slot primitive below requires the already exact
// owner skin/stock bone table. It is not a gameplay authority: the public
// managed profile and action dispatcher still reject worn outfits.
class LocalJacket final:public CStalkerOutfit,public LocalUnit {
    friend class oxrmp::native_guest::HostParticipant;
    friend class StockRuck;
    const CInifile* settings_{pSettings};const IGame_Persistent* persistent_{g_pGamePersistent};
    const std::thread::id thread_{std::this_thread::get_id()};
    jacket_native::Config config_;
    personal::Item row_; // last actual/persisted exact native wear; no default upgrade
    IRender* renderer_{};IRenderVisual* model_{};
    // Both are bound only during the exact real OUTFIT_SLOT lifetime. The
    // same owned CSE and actual actor rig are retained until inverse.
    CSE_ALifeItem* worn_entity_{};IKinematics* worn_rig_{};
    std::unique_ptr<SBoneProtections> worn_table_;
    struct ArmorPreview {float effective{};bool add_wound{};u32 before{},after{};std::optional<float> wear_power;};
    struct WearPending {
        lifetime::Mark transaction;CSE_ALifeItem* entity{};const CActor* actor{};u16 native{};
        personal::Item before;ArmorPreview preview;ALife::EHitType type{};bool seen{};
    };
    std::optional<WearPending> wear_pending_;bool wear_fault_{};
    bool owner_context()const noexcept{return settings_==pSettings&&persistent_==g_pGamePersistent&&thread_==std::this_thread::get_id()&&jacket_native::context();}
    u16 flags()const noexcept{return u16(FCanTake|FCanTrade|Fruck|FUsingCondition|(config_.ruck?FRuckDefault:0)|(config_.sprint?FAllowSprint:0));}
    explicit LocalJacket(jacket_native::Config c,personal::Item row):config_(std::move(c)),row_(row){}
    bool slot_exact(const CSE_ALifeItem& e)const{
        const auto* self=static_cast<const CInventoryItem*>(this);auto* inv=m_pInventory;
        if(!inv)return !worn_entity_&&!worn_rig_&&!worn_table_&&!H_Parent()&&CurrPlace()==eItemPlaceUndefined&&CurrSlot()==NO_ACTIVE_SLOT;
        const auto* actor=dynamic_cast<const CActor*>(H_Parent());
        if(!actor||actor==g_actor||&actor->inventory()!=inv||inv->GetOwner()!=static_cast<const CInventoryOwner*>(actor)||
           std::count(inv->m_all.begin(),inv->m_all.end(),self)!=1||
           std::count(inv->m_ruck.begin(),inv->m_ruck.end(),self)!=(worn_entity_?0:1))return false;
        if(!worn_entity_)return !worn_rig_&&!worn_table_&&CurrPlace()==eItemPlaceRuck&&CurrSlot()==NO_ACTIVE_SLOT;
        return worn_entity_==&e&&worn_rig_&&worn_table_&&actor->Visual()&&actor->Visual()->dcast_PKinematics()==worn_rig_&&
            actor->cNameVisual().c_str()&&normalize_model(actor->cNameVisual().c_str())==normalize_model(config_.actor_visual.c_str())&&
            e.ID_Parent==actor->ID()&&e.owner&&inv->LastSlot()>=OUTFIT_SLOT&&inv->ItemFromSlot(OUTFIT_SLOT)==self&&
            CurrPlace()==eItemPlaceSlot&&CurrSlot()==OUTFIT_SLOT;
    }
    bool resources_exact()const{
        const auto text=[](const shared_str& v){return std::string_view(v.c_str()?v.c_str():"");};
        const auto wear=personal::condition_float(row_);const auto now=jacket_native::config(row_.native_outfit);
        if(!wear||!now||!(*now==config_)||!ordinary_flags()||personal::condition_word(GetCondition())!=personal::condition_word(*wear)||
           BaseSlot()!=OUTFIT_SLOT||CurrSlot()!=(worn_entity_?OUTFIT_SLOT:NO_ACTIVE_SLOT)||m_fControlInertionFactor!=config_.inertion||Weight()!=config_.weight||Cost()!=config_.cost||ef_equipment_type()!=config_.equipment||
           m_fPowerLoss!=config_.power_loss||m_additional_weight!=config_.extra_weight||m_additional_weight2!=config_.extra_weight2||
           text(m_ActorVisual)!=std::string_view(config_.actor_visual)||text(GetFullIconName())!=std::string_view(config_.icon)||
           text(m_BonesProtectionSect)!=std::string_view(config_.bones)||text(m_NightVisionSect)!=std::string_view(config_.nightvision)||bIsHelmetAvaliable!=config_.helmet||
           get_artefact_count()!=config_.artefacts||m_boneProtection.m_fHitFrac!=config_.hit_fraction||GetHitFracType()!=config_.fraction_type||
           (worn_entity_?(!worn_table_||!worn_rig_||!jacket_native::same_bone_table(m_boneProtection,*worn_table_)):
               (worn_table_||worn_rig_||!m_boneProtection.m_bones_koeff.empty()))||m_fHealthRestoreSpeed!=config_.restore[0]||m_fRadiationRestoreSpeed!=config_.restore[1]||
           m_fSatietyRestoreSpeed!=config_.restore[2]||m_fPowerRestoreSpeed!=config_.restore[3]||m_fBleedingRestoreSpeed!=config_.restore[4])return false;
        for(u32 n=0;n<ALife::eHitTypeMax;++n){const auto type=static_cast<ALife::EHitType>(n);
            if(m_HitTypeProtection[type]!=config_.protection[n]||GetDefHitTypeProtection(type)!=config_.protection[n]*GetCondition()||GetHitImmunity(type)!=config_.immunity[n])return false;}
        return true;
    }
    // A real owner-frame equip preflight can stage the actual original
    // armor table on this SAME existing object, verify the native getters,
    // and restore its passive table without a single hit or condition edit.
    // This is private source evidence, not an equipped state or receipt.
    std::optional<std::string> armor_skin(const CSE_ALifeItem& e,u16 logical){
        if(!H_Parent()||!m_pInventory||!exact(e,logical)||config_.fraction_type!=SBoneProtections::HitFractionActorCOP||
           config_.bones.empty()||!std::all_of(config_.restore.begin(),config_.restore.end(),[](float v){return v==0.f;}))return {};
        const auto name=normalize_model(config_.actor_visual.c_str());
        return name.empty()?std::nullopt:std::optional<std::string>(name);
    }
    template<class Inspect>
    bool with_stock_armor_table(const CSE_ALifeItem& e,u16 logical,IKinematics& rig,Inspect inspect){
        if(!armor_skin(e,logical))return false;
        auto table=jacket_native::stock_bone_table(config_,rig);if(!table||!m_boneProtection.m_bones_koeff.empty())return false;
        // Preallocate/validate everything in the independent table before
        // temporarily installing it. A native getter can only read the
        // already populated BI_NONE fallback, never create a new protection.
        const auto saved_fraction=m_boneProtection.m_fHitFrac;const auto saved_type=m_boneProtection.m_hitFracType;
        m_boneProtection.m_bones_koeff.swap(table->m_bones_koeff);
        m_boneProtection.m_fHitFrac=table->m_fHitFrac;m_boneProtection.m_hitFracType=table->m_hitFracType;
        auto restore=[&]()noexcept{
            m_boneProtection.m_bones_koeff.swap(table->m_bones_koeff);
            m_boneProtection.m_fHitFrac=saved_fraction;m_boneProtection.m_hitFracType=saved_type;
        };
        struct Restore{decltype(restore)& fn;~Restore(){fn();}} scoped{restore};
        const auto size=m_boneProtection.m_bones_koeff.size();
        const auto check=[&](s16 bone){
            auto at=m_boneProtection.m_bones_koeff.find(bone);
            if(at==m_boneProtection.m_bones_koeff.end())at=m_boneProtection.m_bones_koeff.find(static_cast<s16>(BI_NONE));
            if(at==m_boneProtection.m_bones_koeff.end()||GetBoneArmor(bone)!=at->second.armor||BonePassBullet(bone)!=at->second.BonePassBullet)return false;
            for(u32 n=0;n<ALife::eHitTypeMax;++n){const auto type=static_cast<ALife::EHitType>(n);
                if(GetHitTypeProtection(type,bone)!=(config_.protection[n]*GetCondition())*at->second.koeff)return false;}
            return true;
        };
        if(!check(static_cast<s16>(BI_NONE)))return false;
        for(u16 bone=0;bone<rig.LL_BoneCount();++bone)if(!check(static_cast<s16>(bone)))return false;
        return inspect()&&size==m_boneProtection.m_bones_koeff.size()&&GetCondition()==e.m_fCondition;
    }
    bool audit_stock_armor(const CSE_ALifeItem& e,u16 logical,IKinematics& rig){
        return with_stock_armor_table(e,logical,rig,[]{return true;});
    }
    // Future exact native ConditionHit settlement needs its ORIGINAL
    // effective power, wound flag and resulting exact wear before mutation.
    // This is a private read-only prediction through the same actual native
    // implementation as stock HitThroughArmor. No Hit/SetCondition call is
    // made by the preview, no actual injury/source/authority is represented.
    std::optional<ArmorPreview> preview_stock_armor(const CSE_ALifeItem& e,u16 logical,IKinematics& rig,
            float power,s16 bone,float ap,bool add_wound,ALife::EHitType type){
        if(!std::isfinite(power)||power<0.f||power>1000.f||!std::isfinite(ap)||ap<0.f||ap>1000.f||
           (bone!=static_cast<s16>(BI_NONE)&&(bone<0||static_cast<u16>(bone)>=rig.LL_BoneCount()))||
           static_cast<u32>(type)>=ALife::eHitTypeMax)return {};
        const auto old=personal::condition_word(GetCondition());if(!old)return {};
        std::optional<ArmorPreview> result;
        const auto inspect=[&]{
            float projected=GetCondition(),wear_power=-1.f;bool wound=add_wound;
            const float effective=OXRMP_HitThroughArmor(power,bone,ap,wound,type,&projected,&wear_power);
            const auto next=personal::condition_word(projected);
            if(!next||*next>*old||!std::isfinite(effective)||effective<0.f||effective>power||(!add_wound&&wound)||
               !std::isfinite(wear_power)||(wear_power!=-1.f&&(wear_power<0.f||wear_power>power))||
               (wear_power==-1.f&&*next!=*old)||personal::condition_word(GetCondition())!=old||personal::condition_word(e.m_fCondition)!=old)return false;
            result=ArmorPreview{effective,wound,*old,*next,wear_power==-1.f?std::nullopt:std::optional<float>(wear_power)};return true;
        };
        bool observed=false;
        if(worn_entity_){
            if(worn_entity_!=&e||worn_rig_!=&rig||!exact(e,logical)||!worn_table_)return {};
            const auto actual=jacket_native::stock_bone_table(config_,rig);
            if(!actual||!jacket_native::same_bone_table(*actual,*worn_table_))return {};
            observed=inspect();
        }else observed=with_stock_armor_table(e,logical,rig,inspect);
        return observed&&exact(e,logical)&&result?result:std::nullopt;
    }
    // One exact native wear window. The actual ConditionHit caller will
    // consume this using stock HitThroughArmor; this never invokes Hit or
    // changes a profile/CSE by itself. A no-wear stock branch is distinct
    // from a real virtual Hit call whose resulting condition happens to be
    // unchanged. The lifetime is held by the exact StockRuck child proof.
    std::optional<ArmorPreview> begin_stock_wear(CSE_ALifeItem& e,const lifetime::Mark& tx,float power,s16 bone,float ap,bool add_wound,ALife::EHitType type){
        if(!tx.alive()||wear_pending_||wear_fault_||worn_entity_!=&e||!worn_rig_||!exact(e,row_.id))return {};
        const auto* actor=dynamic_cast<const CActor*>(H_Parent());if(!actor||!actor->g_Alive())return {};
        const auto preview=preview_stock_armor(e,row_.id,*worn_rig_,power,bone,ap,add_wound,type);if(!preview)return {};
        wear_pending_=WearPending{tx,&e,actor,e.ID,row_,*preview,type,false};return preview;
    }
    std::optional<personal::Item> finish_stock_wear(CSE_ALifeItem& e,const lifetime::Mark& tx){
        if(!wear_pending_||!wear_pending_->transaction.same(tx))return {};
        const auto proof=*wear_pending_;wear_pending_.reset();auto expected=proof.before;
        const auto actual=personal::condition_word(GetCondition());
        if(proof.preview.wear_power&&(!actual||!personal::exact_jacket_condition(expected,GetCondition())))wear_fault_=true;
        if(wear_fault_||proof.entity!=&e||proof.native!=e.ID||proof.actor!=H_Parent()||worn_entity_!=&e||
           proof.seen!=proof.preview.wear_power.has_value()||!actual||*actual!=proof.preview.after||
           !(expected==row_)||!exact(e,row_.id)){wear_fault_=true;return {};}
        return row_;
    }
    bool cancel_stock_wear(CSE_ALifeItem& e,const lifetime::Mark& tx){
        if(!wear_pending_||!wear_pending_->transaction.same(tx))return false;
        const auto proof=*wear_pending_;wear_pending_.reset();
        if(wear_fault_||proof.seen||worn_entity_!=&e||!(proof.before==row_)||!exact(e,row_.id)){wear_fault_=true;return false;}
        return true;
    }
    // Teardown after an abandoned/uncertain receipt may not persist the
    // jacket, but it can still release the genuine currently-mirrored item.
    void abandon_stock_wear()noexcept{if(wear_pending_){wear_fault_=true;wear_pending_.reset();}}
    bool wear_capture_ready()const noexcept{return !wear_pending_&&!wear_fault_;}
    // Genuine native slot transition on this same owned CInventoryItem/CSE.
    // The caller MUST have installed the already verified real actor skin
    // before putting on the jacket, and undo it after taking it off. This
    // method deliberately does neither generic OnMoveToSlot nor actor0
    // ReloadBonesProtection. All native vector growth is staged first.
    bool set_outfit_slot(CInventory& inv,CSE_ALifeItem& e,const personal::Item& expected,bool equip,std::size_t all_index,std::size_t offset){
        if(wear_pending_||(equip&&wear_fault_)||equip==bool(worn_entity_)||!(expected==row_)||!exact(e,expected.id)||m_pInventory!=&inv||!e.owner||!H_Parent()||
           e.ID_Parent!=H_Parent()->ID()||inv.LastSlot()<OUTFIT_SLOT||inv.m_slots.size()!=std::size_t(inv.LastSlot())+1u||
           all_index>=inv.m_all.size()||inv.m_all[all_index]!=static_cast<CInventoryItem*>(this)||inv.m_ruck.capacity()<inv.m_all.size())return false;
        auto* actor=dynamic_cast<CActor*>(H_Parent());auto* self=static_cast<CInventoryItem*>(this);
        auto* rig=actor&&actor->Visual()?actor->Visual()->dcast_PKinematics():nullptr;
        if(!actor||actor==g_actor||!rig||!actor->cNameVisual().c_str()||normalize_model(actor->cNameVisual().c_str())!=normalize_model(config_.actor_visual.c_str()))return false;
        SBoneProtections staged;std::unique_ptr<SBoneProtections> staged_expected;
        if(equip){
            if(!actor->g_Alive()||!inv.IsSlotsUseful()||inv.m_blocked_slots.size()!=inv.m_slots.size()||inv.IsSlotBlocked(OUTFIT_SLOT)||
               inv.m_slots[OUTFIT_SLOT].m_pIItem||offset>=inv.m_ruck.size()||inv.m_ruck[offset]!=self||!armor_skin(e,expected.id)||
               !audit_stock_armor(e,expected.id,*rig))return false;
            auto table=jacket_native::stock_bone_table(config_,*rig);if(!table)return false;
            staged_expected=std::make_unique<SBoneProtections>(*table);staged.m_bones_koeff.swap(table->m_bones_koeff);
        }else if(worn_entity_!=&e||worn_rig_!=rig||!worn_table_||offset>inv.m_ruck.size())return false;
        const auto change=[&](bool on){
            if(on)inv.m_ruck.erase(inv.m_ruck.begin()+offset);
            else inv.m_ruck.insert(inv.m_ruck.begin()+offset,self);
            inv.m_slots[OUTFIT_SLOT].m_pIItem=on?self:nullptr;
            m_ItemCurrPlace.type=on?eItemPlaceSlot:eItemPlaceRuck;
            m_ItemCurrPlace.slot_id=on?OUTFIT_SLOT:NO_ACTIVE_SLOT;
            m_boneProtection.m_bones_koeff.swap(staged.m_bones_koeff);worn_table_.swap(staged_expected);
            worn_entity_=on?&e:nullptr;worn_rig_=on?rig:nullptr;
            inv.CalcTotalWeight();inv.InvalidateState();
        };
        change(equip);
        try{if(exact(e,expected.id))return true;}catch(...){}
        try{change(!equip);if(!exact(e,expected.id))std::terminate();}catch(...){std::terminate();}
        return false;
    }
    bool prepare(){
        if(!owner_context()||model_||Visual()||H_Parent()||m_pInventory||getReady())return false;
        const auto* section=jacket_recipe::section_for(row_.native_outfit);if(!section||row_.native_outfit!=config_.section)return false;
        GetClassId()=config_.class_id;setID(UINT16_MAX);cName_set(section);cNameSect_set(section);
        CInventoryItemObject::_construct();m_section_id=section;m_ready_to_destroy=false;CInventoryItem::m_flags.assign(flags());m_can_trade=true;
        const auto wear=personal::condition_float(row_);if(!wear)return false;
        m_weight=config_.weight;m_cost=config_.cost;SetCondition(*wear);m_ItemCurrPlace.base_slot_id=OUTFIT_SLOT;
        m_fControlInertionFactor=config_.inertion;
        CHitImmunity::LoadImmunities(config_.immunities.c_str(),pSettings);
        OXRMP_LoadOutfitParameters(section); // actual pinned CCustomOutfit::Load body
        if(!resources_exact()||!jacket_native::mesh_exists(config_))return false;
        auto* renderer=GEnv.Render;IRenderVisual* visual=renderer->model_Create(config_.model.c_str());
        struct Guard{IRender* owner;IRenderVisual*& ptr;~Guard(){if(ptr)owner->model_Delete(ptr);}} guard{renderer,visual};
        if(!visual||!jacket_native::model_intact(*visual)||!owner_context()||renderer!=GEnv.Render)return false;
        const shared_str name(config_.model.c_str());renderer_=renderer;model_=visual;visual=nullptr;
        this->renderable.visual=model_;this->renderable.invisible=true;this->NameVisual=name;return true;
    }
public:
    ~LocalJacket()override{
        if(m_pInventory||H_Parent()||getReady()||is_spawned()||processing_enabled()||wear_pending_||worn_entity_||worn_rig_||worn_table_||!m_boneProtection.m_bones_koeff.empty())std::terminate();
        if(model_){if(!owner_context()||renderer_!=GEnv.Render||Visual()!=model_||cNameVisual()!=config_.model.c_str()||!jacket_native::model_intact(*model_))std::terminate();
            renderer_->model_Delete(renderable.visual);if(renderable.visual)std::terminate();NameVisual=nullptr;model_=nullptr;}
    }
    LocalJacket(const LocalJacket&)=delete;LocalJacket& operator=(const LocalJacket&)=delete;
    CInventoryItem& item()override{return *this;}
    CGameObject& object()override{return static_cast<CGameObject&>(*this);}
    bool ordinary_flags()const override{return CInventoryItem::m_flags.get()==flags();}
    void parent(IGameObject* p)override{Parent=p;}
    // Real stock HitThroughArmor dispatches this single virtual Hit. Never
    // synthesize wear or set an arbitrary condition. A valid scope matches
    // the actual native stock call's input; the stock base operation itself
    // changes the local condition. Mirror only that real observed result to
    // the already owned CSE and durable item row. Unexpected calls retain
    // actual native wear but fault the custody/checkpoint (no success receipt).
    void Hit(float power,ALife::EHitType type)override{
        try{
            auto* entity=worn_entity_;const auto before=personal::condition_word(GetCondition());
            if(!entity||!before||!exact(*entity,row_.id)||!std::isfinite(power)||power<0.f||power>1000.f||
               static_cast<u32>(type)>=ALife::eHitTypeMax){wear_fault_=true;return;}
            const bool scoped=wear_pending_&&wear_pending_->transaction.alive()&&!wear_pending_->seen&&
                wear_pending_->entity==entity&&wear_pending_->native==ID()&&wear_pending_->actor==H_Parent()&&wear_pending_->before==row_&&
                wear_pending_->type==type&&wear_pending_->preview.wear_power&&*wear_pending_->preview.wear_power==power&&wear_pending_->preview.before==*before;
            CCustomOutfit::Hit(power,type); // exact original stock immunity and ChangeCondition/clamp
            const auto after=personal::condition_word(GetCondition());auto observed=row_;
            if(!after||*after>*before||!personal::exact_jacket_condition(observed,GetCondition())){wear_fault_=true;return;}
            // Same actual object, same still-owned CSE, one exact observed
            // condition. Even an unexpected stock call leaves a real mirror
            // but must never become an accepted source receipt.
            entity->m_fCondition=GetCondition();row_=observed;
            if(!scoped||!wear_pending_||wear_pending_->preview.after!=*after||!exact(*entity,row_.id))wear_fault_=true;
            if(wear_pending_)wear_pending_->seen=true;
        }catch(...){wear_fault_=true;}
    }
    static std::unique_ptr<LocalUnit> create(const personal::Item& row){
        if(!jacket_recipe::owned_item(row)||!jacket_native::context())return {};
        auto c=jacket_native::config(row.native_outfit);if(!c)return {};
        auto item=std::unique_ptr<LocalJacket>(new LocalJacket(std::move(*c),row));
        return item->prepare()?std::unique_ptr<LocalUnit>(std::move(item)):nullptr;
    }
    std::optional<personal::Item> exact(const CSE_ALifeItem& e,u16 logical){
        const auto wear=personal::condition_float(row_);
        if(!wear||logical!=row_.id||!logical||!owner_context()||GetClassId()!=config_.class_id||!resources_exact()||!model_||renderer_!=GEnv.Render||Visual()!=model_||!renderable.invisible||
           cNameVisual()!=config_.model.c_str()||!jacket_native::model_intact(*model_)||!jacket_native::native_entity(e,config_,*wear)||ID()!=e.ID||
           getReady()||is_spawned()||processing_enabled()||GetCForm()||physics_shell()||spatial.node_ptr||m_ready_to_destroy||
           !slot_exact(e))return {};
        auto observed=row_;
        if(row_.condition_bits&&!personal::exact_jacket_condition(observed,GetCondition()))return {};
        return observed==row_?std::optional<personal::Item>(observed):std::nullopt;
    }
    bool public_drop_ready(const CSE_ALifeItem& e,u16 logical){
        return config_.class_id==CLSID_EQUIPMENT_STALKER&&!worn_entity_&&wear_capture_ready()&&jacket_recipe::item(row_)&&exact(e,logical)&&model_&&jacket_native::world_model_ready(*model_);
    }
};
inline std::unique_ptr<LocalUnit> create_jacket_local(const personal::Item& row){return LocalJacket::create(row);}
inline CSE_ALifeItem* create_jacket_entity(const personal::Item& row){
    if(!jacket_recipe::owned_item(row))return nullptr;const auto cfg=jacket_native::config(row.native_outfit);const auto wear=personal::condition_float(row);if(!cfg||!wear)return nullptr;
    const auto* section=jacket_recipe::section_for(row.native_outfit);if(!section)return nullptr;
    auto* e=xr_new<CSE_ALifeItemCustomOutfit>(section);if(!e)return nullptr;e->init();e->m_fCondition=*wear;
    if(!jacket_native::native_entity(*e,*cfg,*wear)){xr_delete(e);return nullptr;}return e;
}
inline std::optional<personal::Item> jacket_exact(LocalUnit& local,const CSE_ALifeItem& e,u16 logical){
    auto* outfit=dynamic_cast<LocalJacket*>(&local);return outfit?outfit->exact(e,logical):std::nullopt;
}
}
