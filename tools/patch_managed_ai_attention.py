"""Stock head sight and exact owned native pistol reaction; no enemy enrollment."""
def edits(engine, prior):
    path=engine/'src/xrGame/sight_action.cpp'
    data=prior.get(path,path.read_bytes())
    nl=b'\r\n' if b'\r\n' in data else b'\n'
    def replace(old,new):
        nonlocal data
        a=old.replace(b'\n',nl);b=new.replace(b'\n',nl)
        if data.count(a)!=1:raise SystemExit(f'Unexpected stock sight action context {path}: {old[:80]!r}')
        data=data.replace(a,b,1)
    include=b'#include "sight_manager.h"'
    replace(include,include+b'\n#include "managed_ai_attention_hooks.hpp"')
    old=b'''void CSightAction::execute_cover()
{
    if (m_torso_look)
        object().sight().SetLessCoverLook(m_object->ai_location().level_vertex(), PI, m_path);
    else
        object().sight().SetLessCoverLook(m_object->ai_location().level_vertex(), m_path);'''
    replace(old,old+b'''
    // Preserve the ordinary cover/body action. A verified living guest
    // may adjust head target during this exact free-idle sight pass; an
    // ordinary friendly glance never authorizes a weapon goal.
    if (m_sight_type == SightManager::eSightTypeCover && !m_torso_look && m_path)
    {
        Fvector oxrmp_point{};
        if (oxrmp::managed_ai_attention_native::sight_look(object(), oxrmp_point))
            object().sight().SetPointLookAngles(oxrmp_point, object().movement().m_head.target.yaw,
                object().movement().m_head.target.pitch, m_object->eye_matrix.c);
    }''')
    # Original SmartTerrain path direction is computed first. Only the
    # free native task's visible guest head glance is admitted, within a
    # conservative angle of BOTH actual path/body headings. Never change
    # the stock path destination, body target, movement or weapon goal.
    replace(b'''void CSightAction::execute_path_direction()
{
    object().sight().SetDirectionLook();''',b'''void CSightAction::execute_path_direction()
{
    object().sight().SetDirectionLook();
    if(!m_torso_look)
    {
        Fvector oxrmp_point{};
        if(oxrmp::managed_ai_attention_native::patrol_sight_look(object(),oxrmp_point))
        {
            float yaw{},pitch{};
            object().sight().SetPointLookAngles(oxrmp_point,yaw,pitch,m_object->eye_matrix.c);
            const auto& body=object().movement().m_body;
            if(_valid(yaw)&&_valid(pitch)&&angle_difference(yaw,body.target.yaw)<=PI_DIV_6&&
               angle_difference(yaw,body.current.yaw)<=PI_DIV_6&&_abs(pitch)<=PI_DIV_6)
            {
                object().movement().m_head.target.yaw=yaw;
                if(!m_no_pitch)object().movement().m_head.target.pitch=pitch;
            }
        }
    }''')
    out={path:data}
    game=engine/'src/xrGame'
    def edit(name, pairs):
        nonlocal path,data,nl
        path=game/name;data=out.get(path,prior.get(path,path.read_bytes()));nl=b'\r\n' if b'\r\n' in data else b'\n'
        for old,new in pairs:replace(old,new)
        out[path]=data
    edit('ai/stalker/ai_stalker.h',[
        (b'#include "step_manager.h"',b'#include "step_manager.h"\n#include <atomic>'),
        (b'class CAI_Stalker : public CCustomMonster, public CObjectHandler, public CAI_PhraseDialogManager, public CStepManager\n{',b'''class CAI_Stalker : public CCustomMonster, public CObjectHandler, public CAI_PhraseDialogManager, public CStepManager
{
    std::atomic<bool> m_oxrmp_managed_weapon_threat{false};
public:
    bool OXRMP_ManagedWeaponThreat() const noexcept {return m_oxrmp_managed_weapon_threat.load(std::memory_order_acquire);}
    void OXRMP_ManagedWeaponThreat(bool value) noexcept {m_oxrmp_managed_weapon_threat.store(value,std::memory_order_release);}''')])
    edit('ai/stalker/ai_stalker.cpp',[
        (b'g_mt_config.test(mtObjectHandler) && CObjectHandler::planner().initialized())',
         b'g_mt_config.test(mtObjectHandler) && CObjectHandler::planner().initialized() && !OXRMP_ManagedWeaponThreat())')])
    # The actual original bone callback lives in this stock translation
    # unit. Borrow its exact ordinary rotation inputs, never call it or
    # re-run stock sight/animation on the host as a capture shortcut.
    edit('stalker_animation_manager.h',[
        (b'#include "xrCommon/xr_deque.h"',b'#include "xrCommon/xr_deque.h"\n#include <array>'),
        (b'    void assign_bone_callbacks();',b'''    void assign_bone_callbacks();
    bool OXRMP_ObserveOrdinarySight(IKinematics&,std::array<u16,3>&,std::array<Fmatrix,3>&) const;
    bool OXRMP_ObserveOrdinaryReload(const CWeapon&,IKinematicsAnimated&,MotionID,const CBlend*) const;''')])
    edit('stalker_animation_callbacks.cpp',[
        (b'void CStalkerAnimationManager::assign_bone_callbacks()',b'''bool CStalkerAnimationManager::OXRMP_ObserveOrdinarySight(IKinematics& k,std::array<u16,3>& ids,std::array<Fmatrix,3>& rotations) const
{
    if(!m_object||!m_object->g_Alive()||!m_object->getReady()||m_object->getDestroy()||
       m_object->Visual()!=m_visual||!m_visual||m_visual->dcast_PKinematics()!=&k||
       !m_skeleton_animated||k.dcast_PKinematicsAnimated()!=m_skeleton_animated||
       m_global.animation().valid()||m_script.animation().valid()||m_object->animation_movement_controlled()||
       !m_object->sight().enabled()||!pSettings)return false;
    const auto section=m_object->cNameSect().c_str();
    if(!section||!pSettings->section_exist(section))return false;
    const char* names[]={"bone_head","bone_shoulder","bone_spin"};
    const callback_params* parameters[]={&m_head_params,&m_shoulder_params,&m_spine_params};
    const Fmatrix* matrices[]={&m_object->sight().current_head_rotation(),&m_object->sight().current_shoulder_rotation(),
        &m_object->sight().current_spine_rotation()};
    // Original callback_rotation first applies its sight matrix, then
    // the same stock shot effector to each of the three bones. Read the
    // current effect once; never advance it or ask the NPC to fire.
    // The pinned GetDeltaAngle is a read of m_angle_vert/horiz only.
    auto& effect=m_object->weapon_shot_effector();
    const bool active=effect.IsActive();
    Fmatrix shot_rotation;
    if(active)
    {
        Fvector angles;effect.GetDeltaAngle(angles);
        if(!_valid(angles))return false;
        angles.x=angle_normalize_signed(angles.x);
        angles.y=angle_normalize_signed(angles.y);
        angles.z=angle_normalize_signed(angles.z);
        angles.mul(m_object->movement().current_params().cover()?0.f:.1f);
        shot_rotation.setXYZ(angles);
        if(!_valid(shot_rotation))return false;
    }
    std::array<u16,3> actual_ids{};std::array<Fmatrix,3> actual_rotations;
    const auto count=k.LL_BoneCount();if(!count||count>64)return false;
    for(unsigned n=0;n<3;++n)
    {
        if(!pSettings->line_exist(section,names[n]))return false;
        const auto name=pSettings->r_string(section,names[n]);
        if(!name||!*name)return false;
        const auto id=k.LL_BoneID(name);
        if(id>=count||id==k.LL_GetBoneRoot()||!k.LL_GetBoneVisible(id))return false;
        for(unsigned j=0;j<n;++j)if(actual_ids[j]==id)return false;
        auto& bi=k.LL_GetBoneInstance(id);
        const auto* parameter=parameters[n];const auto* expected=matrices[n];
        if(bi.callback()!=&callback_rotation||bi.callback_param()!=parameter||bi.callback_overwrite()||
           bi.callback_type()!=bctCustom||parameter->m_object!=m_object||parameter->m_blend||
           !parameter->m_forward||parameter->m_rotation!=expected||!_valid(*expected))return false;
        actual_ids[n]=id;actual_rotations[n]=*expected;
        if(active)actual_rotations[n].mulA_43(shot_rotation);
        if(!_valid(actual_rotations[n]))return false;
    }
    ids=actual_ids;rotations=actual_rotations;return true;
}

void CStalkerAnimationManager::assign_bone_callbacks()''')])
    # Read the same loaded native torso table and selected pair as the
    # original weapon_animation reload branch. No call to a selector or
    # manager update (both can mutate stock animation state).
    edit('stalker_animation_torso.cpp',[
        (b'MotionID CStalkerAnimationManager::assign_torso_animation()',b'''bool CStalkerAnimationManager::OXRMP_ObserveOrdinaryReload(const CWeapon& weapon,IKinematicsAnimated& anim,MotionID motion,const CBlend* blend) const
{
    if(!m_object||!m_object->getReady()||!m_object->g_Alive()||m_object->getDestroy()||
       m_object->Visual()!=m_visual||m_skeleton_animated!=&anim||!m_data_storage||m_weapon!=&weapon||
       weapon.H_Parent()!=m_object||!weapon.getReady()||weapon.getDestroy()||weapon.strapped_mode()||
       weapon.GetState()!=CWeapon::eReload||m_global.animation().valid()||m_script.animation().valid()||
       m_object->animation_movement_controlled()||!m_torso.actual()||m_torso.global_animation()||
       m_torso.animation()!=motion||!blend||m_torso.blend()!=blend)return false;
    const auto& inv=m_object->inventory();const auto active=inv.GetActiveSlot();
    const auto* item=static_cast<const CInventoryItem*>(&weapon);
    if(active==NO_ACTIVE_SLOT||active>inv.LastSlot()||inv.GetOwner()!=static_cast<const CInventoryOwner*>(m_object)||
       inv.ItemFromSlot(active)!=item||item->CurrPlace()!=eItemPlaceSlot||item->CurrSlot()!=active||
       item->m_pInventory!=&inv||std::count(inv.m_all.begin(),inv.m_all.end(),item)!=1)return false;
    const auto body=body_state();const auto slot=object_slot();
    const auto& states=m_data_storage->m_part_animations.A;
    if(u32(body)>=states.size())return false;
    const auto& torso=states[body].m_torso.A;
    if(slot>=torso.size()||torso[slot].A.size()<=4)return false;
    const auto& variants=torso[slot].A[4].A;
    u32 index=0;
    switch(weapon.GetReloadState())
    {
        case CWeapon::eSubstateReloadBegin:index=0;break;
        case CWeapon::eSubstateReloadInProcess:index=1;break;
        case CWeapon::eSubstateReloadEnd:index=2;break;
        default:return false;
    }
    return index<variants.size()&&variants[index]==motion;
}

MotionID CStalkerAnimationManager::assign_torso_animation()''')])
    edit('stalker_alife_actions.cpp',[
        (b'#include "stalker_alife_actions.h"',b'#include "stalker_alife_actions.h"\n#include "managed_ai_attention_hooks.hpp"\n#include "xrEngine/xr_level_controller.h"'),
        (b'void CStalkerActionNoALife::initialize()\n{',b'void CStalkerActionNoALife::initialize()\n{\n    object().OXRMP_ManagedWeaponThreat(false);'),
        (b'void CStalkerActionNoALife::finalize()\n{',b'''void CStalkerActionNoALife::finalize()
{
    if(object().OXRMP_ManagedWeaponThreat()&&object().g_Alive())object().inventory().Action(kWPN_FIRE,CMD_STOP);
    object().OXRMP_ManagedWeaponThreat(false);'''),
        (b'    object().sound().play(eStalkerSoundHumming, 60000, 10000);',b'''    // A real native idle stock NPC can draw and use its own exact weapon
    // against a currently observed hostile managed guest. The planner never
    // receives that private actor as an enemy/member/squad target.
    if(auto* oxrmp_item=object().best_weapon())
    {
        const auto reaction=oxrmp::managed_ai_attention_native::weapon_goal(object(),oxrmp_item);
        if(reaction!=oxrmp::managed_ai_attention_native::WeaponGoal::none)
        {
            object().OXRMP_ManagedWeaponThreat(true);
            if(reaction==oxrmp::managed_ai_attention_native::WeaponGoal::ready)
                object().inventory().Action(kWPN_FIRE,CMD_STOP);
            object().CObjectHandler::set_goal(reaction==oxrmp::managed_ai_attention_native::WeaponGoal::fire?
                eObjectActionFire1:eObjectActionAimReady1,oxrmp_item,1,1,300,300);
            return;
        }
    }
    // Keep ownership of any previous managed fire request until this exact
    // stock action finalizes. Its weapon's own marker also independently
    // cancels a stale pending single shot before stock OnShot.
    if(object().OXRMP_ManagedWeaponThreat())object().inventory().Action(kWPN_FIRE,CMD_STOP);
    object().sound().play(eStalkerSoundHumming, 60000, 10000);''')])
    # Original ALife free zone-puzzle action uses the same stock cover,
    # weapon idle/strap and native game path as free_no_alife. Only that
    # exact ordinary action receives a checked weapon goal; SmartTerrain
    # and scripted actions keep their own untouched stock control.
    edit('stalker_alife_task_actions.cpp',[
        (b'#include "stalker_alife_task_actions.h"',b'#include "stalker_alife_task_actions.h"\n#include "managed_ai_attention_hooks.hpp"\n#include "xrEngine/xr_level_controller.h"'),
        (b'void CStalkerActionSolveZonePuzzle::initialize()\n{',b'void CStalkerActionSolveZonePuzzle::initialize()\n{\n    object().OXRMP_ManagedWeaponThreat(false);'),
        (b'void CStalkerActionSolveZonePuzzle::finalize()\n{',b'''void CStalkerActionSolveZonePuzzle::finalize()
{
    if(object().OXRMP_ManagedWeaponThreat()&&object().g_Alive())object().inventory().Action(kWPN_FIRE,CMD_STOP);
    object().OXRMP_ManagedWeaponThreat(false);'''),
        (b'void CStalkerActionSolveZonePuzzle::execute()\n{\n    inherited::execute();\n\n#ifndef GRENADE_TEST',b'''void CStalkerActionSolveZonePuzzle::execute()
{
    inherited::execute();

#ifndef GRENADE_TEST
    if(auto* oxrmp_item=object().best_weapon())
    {
        const auto reaction=oxrmp::managed_ai_attention_native::weapon_goal(object(),oxrmp_item);
        if(reaction!=oxrmp::managed_ai_attention_native::WeaponGoal::none)
        {
            object().OXRMP_ManagedWeaponThreat(true);
            if(reaction==oxrmp::managed_ai_attention_native::WeaponGoal::ready)
                object().inventory().Action(kWPN_FIRE,CMD_STOP);
            object().CObjectHandler::set_goal(reaction==oxrmp::managed_ai_attention_native::WeaponGoal::fire?
                eObjectActionFire1:eObjectActionAimReady1,oxrmp_item,1,1,300,300);
            return;
        }
    }
    if(object().OXRMP_ManagedWeaponThreat())object().inventory().Action(kWPN_FIRE,CMD_STOP);''')])
    edit('object_actions.cpp',[(b'#include "WeaponMagazined.h"',b'#include "WeaponMagazined.h"\n#include "managed_ai_attention_hooks.hpp"')])
    # Only the actual CObjectActionFire start sites, not FireNoReload or other
    # stock actions. Preserve the actual stock squad member safety check.
    begin=data.index(b'void CObjectActionFire::initialize()');end=data.index(b'void CObjectActionFire::finalize()',begin)
    part=data[begin:end]
    def line(s):return s.replace(b'\n',nl)
    old=line(b'    if (!m_object->can_kill_member())\n        object().inventory().Action(kWPN_FIRE, CMD_START);')
    new=line(b'    if (!m_object->can_kill_member()&&oxrmp::managed_ai_attention_native::permit_trigger(object(),m_item))\n        object().inventory().Action(kWPN_FIRE, CMD_START);')
    if part.count(old)!=1:raise SystemExit('Unexpected stock fire initialization')
    part=part.replace(old,new,1)
    old=line(b'        if (!weapon || (weapon->GetState() != CWeapon::eFire))\n            object().inventory().Action(kWPN_FIRE, CMD_START);')
    new=line(b'''        if (!weapon || (weapon->GetState() != CWeapon::eFire))
        {
            if(oxrmp::managed_ai_attention_native::permit_trigger(object(),m_item))
                object().inventory().Action(kWPN_FIRE,CMD_START);
            else object().inventory().Action(kWPN_FIRE,CMD_STOP);
        }''')
    if part.count(old)!=1:raise SystemExit('Unexpected stock fire continuation')
    part=part.replace(old,new,1);out[path]=data[:begin]+part+data[end:]
    edit('WeaponMagazined.h',[
        (b'#include "Weapon.h"',b'#include "Weapon.h"\n#include "managed_ai_attention_hooks.hpp"'),
        (b'    typedef CWeapon inherited;',b'''    typedef CWeapon inherited;
    // Per-real-weapon, nonserialized, numeric single-shot evidence; no actor
    // object pointer outlives the exact host-owned borrow.
    oxrmp::managed_ai_attention_native::ShotPermit m_oxrmp_managed_fire{};
public:
    bool OXRMP_ManagedFire(const oxrmp::managed_ai_attention_native::ShotPermit& shot) noexcept
    {
        if(!shot.active()||shot.spent)return false;
        // A duplicate stock CMD_START must not refresh/spend the same
        // outstanding marker. Wait for the real idle state to retire it.
        if(m_oxrmp_managed_fire.active())
            return !m_oxrmp_managed_fire.spent&&m_oxrmp_managed_fire.same_source(shot)&&
                u32(shot.issued-m_oxrmp_managed_fire.issued)<=250;
        if(GetState()!=eIdle||GetNextState()!=eIdle)return false;
        m_oxrmp_managed_fire=shot;
        return true;
    }''')])
    edit('WeaponMagazined.cpp',[
        (b'void CWeaponMagazined::net_Destroy() { inherited::net_Destroy(); }',b'void CWeaponMagazined::net_Destroy() { m_oxrmp_managed_fire={}; inherited::net_Destroy(); }'),
        (b'void CWeaponMagazined::switch2_Idle()\n{',b'''void CWeaponMagazined::switch2_Idle()
{
    // A real idle state may release the previous completed/canceled grant,
    // but never forget an outstanding stock eFire transition.
    if(m_oxrmp_managed_fire.active()&&GetState()==eIdle&&GetNextState()==eIdle)
    {
        m_oxrmp_managed_fire={};m_bFireSingleShot=false;StopShooting();
    }'''),
        (b'void CWeaponMagazined::OnH_A_Chield()\n{',b'''void CWeaponMagazined::OnH_A_Chield()
{
    if(m_oxrmp_managed_fire.active())
    {
        m_oxrmp_managed_fire={};m_bFireSingleShot=false;StopShooting();
        if(GetState()==eFire||GetNextState()==eFire)SwitchState(eIdle);
    }'''),
        (b'            if (CheckForMisfire())\n            {\n                StopShooting();\n                return;\n            }',b'''            // This is the actual stock shot loop, before its shot counter,
            // ammo, sound or FireTrace change. Recheck the exact original
            // ray that FireTrace below will use; do not redirect it.
            if(m_oxrmp_managed_fire.active())
            {
                const bool current_ray=m_iShotNum+1>m_iBaseDispersionedBulletsCount;
                if(!oxrmp::managed_ai_attention_native::permit_stock_shot(*this,m_oxrmp_managed_fire,
                    current_ray?p1:m_vStartPos,current_ray?d:m_vStartDir))
                {
                    m_oxrmp_managed_fire={};m_bFireSingleShot=false;StopShooting();SwitchState(eIdle);return;
                }
                // The exact authorized original trigger is consumed even
                // if the subsequent real stock misfire condition declines.
                // Keep its marker active until idle so another loop round
                // cannot silently become an unrelated ordinary shot.
                m_oxrmp_managed_fire.spent=true;
            }
            if (CheckForMisfire())
            {
                StopShooting();
                return;
            }''')])
    edit('ai/monsters/melee_checker.h',[
        (b'    IC float get_min_distance();',b'''    IC float get_min_distance();
    // The true loaded stock attack distances before initializing a new
    // private target focus; never inherit another enemy's adaptive range.
    float OXRMP_ManagedInitialMin() const noexcept {return m_min_attack_distance;}
    float OXRMP_ManagedInitialMax() const noexcept {return m_max_attack_distance;}''')])
    edit('ai/monsters/basemonster/base_monster.h',[
        (b'#include "ai/monsters/monster_aura.h"',b'#include "ai/monsters/monster_aura.h"\n#include "managed_ai_attention_hooks.hpp"'),
        (b'class CBaseMonster : public CCustomMonster, public CStepManager, public CInventoryOwner\n{',b'''class CBaseMonster : public CCustomMonster, public CStepManager, public CInventoryOwner
{
    bool m_oxrmp_managed_threat_path{},m_oxrmp_managed_retreat{};
    u64 m_oxrmp_managed_threat_epoch{},m_oxrmp_managed_threat_birth{};
    oxrmp::managed_ai_attention_native::MeleeIntent m_oxrmp_melee;
public:
    const oxrmp::managed_ai_attention_native::MeleeIntent& OXRMP_MeleeIntent()const noexcept{return m_oxrmp_melee;}
    bool OXRMP_ManagedAttackFocus(u64 epoch,u64 birth)const noexcept{
        return m_oxrmp_managed_threat_path&&!m_oxrmp_managed_retreat&&epoch&&birth&&
            m_oxrmp_managed_threat_epoch==epoch&&m_oxrmp_managed_threat_birth==birth;
    }
private:''')])
    edit('ai/monsters/basemonster/base_monster_startup.cpp',[
        (b'void CBaseMonster::reinit()\n{',b'void CBaseMonster::reinit()\n{\n    m_oxrmp_managed_threat_path=false;m_oxrmp_managed_retreat=false;\n    m_oxrmp_managed_threat_epoch=0;m_oxrmp_managed_threat_birth=0;\n    m_oxrmp_melee={};'),
        (b'void CBaseMonster::net_Destroy()\n{',b'void CBaseMonster::net_Destroy()\n{\n    m_oxrmp_managed_threat_path=false;m_oxrmp_managed_retreat=false;\n    m_oxrmp_managed_threat_epoch=0;m_oxrmp_managed_threat_birth=0;\n    m_oxrmp_melee={};')])
    edit('ai/monsters/basemonster/base_monster_think.cpp',[
        (b'#include "base_monster.h"',b'''#include "base_monster.h"
#include "managed_ai_attention_hooks.hpp"
#include "ai_space.h"
#include "xrAICore/Navigation/level_graph.h"
#include "ai/monsters/control_path_builder_base.h"
#include "ai/monsters/control_direction_base.h"
#include "ai/monsters/controlled_entity.h"
#include "ai/monsters/monster_sound_defs.h"'''),
        (b'void CBaseMonster::update_fsm()\n{\n    StateMan->update();',b'''void CBaseMonster::update_fsm()
{
    // Release our previous point-only path before the original stock state
    // chooses another action. No EnemyMan/AI memory target is ever inserted.
    oxrmp::managed_ai_attention_native::MonsterThreat oxrmp_threat{};
    if(m_oxrmp_managed_threat_path&&!oxrmp::managed_ai_attention_native::monster_threat(*this,oxrmp_threat))
    {
        if(!GetScriptControl()&&(!m_controlled||!m_controlled->is_under_control()))path().prepare_builder();
        m_oxrmp_managed_threat_path=false;m_oxrmp_managed_retreat=false;
        m_oxrmp_managed_threat_epoch=0;m_oxrmp_managed_threat_birth=0;m_oxrmp_melee.clear();
    }
    StateMan->update();
    // Reborrow actual current visibility after stock FSM decisions. The
    // narrow rest-state reaction yields to other actual selected enemies,
    // script control, sounds, wounded/dead or other non-rest stock states.
    if(oxrmp::managed_ai_attention_native::monster_threat(*this,oxrmp_threat))
    {
        const bool same_focus=m_oxrmp_managed_threat_path&&m_oxrmp_managed_retreat==oxrmp_threat.retreat&&
            m_oxrmp_managed_threat_epoch==oxrmp_threat.epoch&&m_oxrmp_managed_threat_birth==oxrmp_threat.birth;
        if(!same_focus)
        {
            path().prepare_builder();m_oxrmp_melee.clear();
            // Stock CStateMonsterAttack::initialize resets the real adaptive
            // distance for a new enemy. Our point-only reaction has no
            // EnemyMan entry/state initialization, so perform it once for
            // this exact private attack focus (not on every approach frame).
            if(!oxrmp_threat.retreat)MeleeChecker.init_attack();
        }
        m_oxrmp_managed_threat_path=true;m_oxrmp_managed_retreat=oxrmp_threat.retreat;
        m_oxrmp_managed_threat_epoch=oxrmp_threat.epoch;m_oxrmp_managed_threat_birth=oxrmp_threat.birth;
        if(oxrmp_threat.retreat)
        {
            // Genuine stock panic-run control: flee the observed position
            // using native AI pathfinding, not a network displacement.
            m_oxrmp_melee.clear();set_action(ACT_RUN);set_state_sound(MonsterSound::eMonsterSoundPanic);
            anim().accel_activate(eAT_Aggressive);anim().accel_set_braking(false);
            path().set_retreat_from_point(oxrmp_threat.foot);path().set_generic_parameters();
        }
        else if(oxrmp_threat.close)
        {
            // Start the actual stock stationary attack only with the
            // independently verified durable wound-owner/role. No enemy
            // pointer is inserted into the planner, memory or squad.
            if(m_oxrmp_melee.arm(oxrmp_threat.melee))set_action(ACT_ATTACK);
            else set_action(ACT_STAND_IDLE);
            dir().face_target(oxrmp_threat.foot);
            set_state_sound(MonsterSound::eMonsterSoundAggressive);
        }
        else
        {
            using oxrmp::managed_ai_attention_native::MeleeSpecies;
            const bool zombie=oxrmp_threat.species==MeleeSpecies::zombie;
            const bool dog=oxrmp_threat.species==MeleeSpecies::blind_dog;
            // Zombie's original unhit chase is walking; all other
            // admitted classes use their stock run action. No private enemy pointer in their
            // get_attack_rebuild_time() or group prediction controllers.
            m_oxrmp_melee.clear();set_action(zombie?ACT_WALK_FWD:ACT_RUN);set_state_sound(MonsterSound::eMonsterSoundAggressive);
            anim().accel_activate(eAT_Aggressive);anim().accel_set_braking(false);
            if(dog||zombie)path().set_target_point(oxrmp_threat.foot,oxrmp_threat.vertex);
            else path().set_target_point(ai().level_graph().vertex_position(oxrmp_threat.vertex),oxrmp_threat.vertex);
            path().set_generic_parameters();
            // Actual original attack-run intervals, using the exact same
            // observed native distance instead of dereferencing EnemyMan.
            path().set_rebuild_time(100+u32((zombie?50.f:dog?25.f:20.f)*oxrmp_threat.distance));
            // Generic 3m resting tolerance stopped melee outside reach.
            // Stock attack path prepare_builder uses 1m; zombie sets 2.5m.
            path().set_distance_to_end(zombie?2.5f:1.f);
            if(dog||zombie)path().set_use_covers(false);
            else path().set_cover_params(0.1f,30.f,1.f,30.f);
        }
    }
    else if(m_oxrmp_managed_threat_path)
    {
        m_oxrmp_managed_threat_path=false;m_oxrmp_managed_retreat=false;
        m_oxrmp_managed_threat_epoch=0;m_oxrmp_managed_threat_birth=0;m_oxrmp_melee.clear();
        // If the stock FSM just selected another moving state, its newly
        // installed path must survive. Reset only the still-idle old path.
        const auto state=StateMan->get_state_type();
        if(!GetScriptControl()&&(!m_controlled||!m_controlled->is_under_control())&&(state==eStateRest_Idle||state==eStateRest_LookOpenPlace))path().prepare_builder();
    }
    else
    {
        // A directly visible hostile guest may be noticed even by a stock
        // ordinary creature whose attack controller is not yet supported.
        // Preserve the actual standing rest/look action, sound and path;
        // use only its original point-based native direction command.
        Fvector oxrmp_guest_point{};
        if(oxrmp::managed_ai_attention_native::monster_notice(*this,oxrmp_guest_point))dir().face_target(oxrmp_guest_point);
    }''')])
    edit('ai/monsters/basemonster/base_monster.cpp',[
        (b'if (!m_attack_on_move_params.enabled)',b'if (!m_attack_on_move_params.enabled || m_oxrmp_melee.active())')])
    edit('ai/monsters/control_animation.h',[
        (b'#include "control_combase.h"',b'#include "control_combase.h"\n#include "managed_ai_attention_hooks.hpp"'),
        (b'    ANIMATION_EVENT_MAP m_anim_events;',b'    ANIMATION_EVENT_MAP m_anim_events;\n    oxrmp::managed_ai_attention_native::MeleePlayback m_oxrmp_melee_playback;')])
    edit('ai/monsters/control_animation.cpp',[
        (b'#include "control_animation.h"',b'#include "control_animation.h"\n#include "control_animation_base.h"'),
        (b'    m_anim_events.clear();',b'    m_anim_events.clear();m_oxrmp_melee_playback={};'),
        (b'    m_data.global.init();',b'    m_data.global.init();m_oxrmp_melee_playback={};'),
        (b'    m_man->notify(ControlCom::eventAnimationStart, 0);',b'''    if(&part==&m_data.global)
        m_oxrmp_melee_playback=m_object->anim().OXRMP_MeleePlayback(part.get_motion(),part.time_started,part.blend!=nullptr);
    m_man->notify(ControlCom::eventAnimationStart, 0);'''),
        (b'                    event.handled = true;',b'''                    if(&part!=&m_data.global&&event.event_id==eAnimationHit&&m_oxrmp_melee_playback.marked&&
                       part.get_motion().val==m_oxrmp_melee_playback.motion)continue;
                    event.handled = true;'''),
        (b'                    // gen event\n                    SAnimationSignalEventData anim_event',b'''                    // Actual stock event of a real global blend, not a
                    // timer or proximity-generated hit. Never redirect an
                    // old managed clip into a new ordinary foe.
                    if(&part==&m_data.global&&event.event_id==eAnimationHit&&m_oxrmp_melee_playback.marked)
                    {
                        m_object->anim().OXRMP_MeleeMarker(part.get_motion(),part.time_started,event.time_perc,m_oxrmp_melee_playback);
                        continue;
                    }
                    // gen event
                    SAnimationSignalEventData anim_event'''),
        (b'void CControlAnimation::restart()\n{',b'void CControlAnimation::restart()\n{\n    m_oxrmp_melee_playback.intent.clear();')])
    edit('ai/monsters/control_animation_base.h',[
        (b'#include "control_combase.h"',b'#include "control_combase.h"\n#include "managed_ai_attention_hooks.hpp"'),
        (b'    xr_vector<SAAParam> m_attack_anims;',b'''    xr_vector<SAAParam> m_attack_anims;
    oxrmp::managed_ai_attention_native::MeleeIntent m_oxrmp_selected_melee;
    u32 m_oxrmp_selected_motion=u32(-1);'''),
        (b'    void check_hit(MotionID motion, float time_perc);',b'''    void check_hit(MotionID motion, float time_perc);
    oxrmp::managed_ai_attention_native::MeleePlayback OXRMP_MeleePlayback(MotionID,u32,bool) const noexcept;
    void OXRMP_MeleeMarker(MotionID,u32,float,oxrmp::managed_ai_attention_native::MeleePlayback&) noexcept;''')])
    edit('ai/monsters/control_animation_base.cpp',[
        (b'    m_override_animation_index = (u32)-1;\n}',b'    m_override_animation_index = (u32)-1;\n    m_oxrmp_selected_melee={};m_oxrmp_selected_motion=u32(-1);\n}'),
        (b'        m_man->unsubscribe(this, ControlCom::eventAnimationEnd);',b'        m_man->unsubscribe(this, ControlCom::eventAnimationEnd);\n        m_oxrmp_selected_melee={};m_oxrmp_selected_motion=u32(-1);'),
        (b'    ctrl_data->global.set_motion(cur_anim);',b'''    // Bind the exact stock selection before actual playback. Revoking a
    // managed intent between selection and play must not create a vanilla hit.
    m_oxrmp_selected_melee={};m_oxrmp_selected_motion=u32(-1);
    if(cur_anim_info().get_motion()==eAnimAttack&&m_object->OXRMP_MeleeIntent().active())
    {
        m_oxrmp_selected_melee=m_object->OXRMP_MeleeIntent();m_oxrmp_selected_motion=cur_anim.val;
    }
    ctrl_data->global.set_motion(cur_anim);'''),
        (b'void CControlAnimationBase::check_hit(MotionID motion, float time_perc)',b'''oxrmp::managed_ai_attention_native::MeleePlayback CControlAnimationBase::OXRMP_MeleePlayback(MotionID motion,u32 started,bool played)const noexcept
{
    using namespace oxrmp::managed_ai_attention_native;
    MeleePlayback out{};
    const auto& intent=m_oxrmp_selected_melee;
    if(!intent.active()||!played||motion.val!=m_oxrmp_selected_motion)return out;
    // Mark even an unsupported variant so it cannot hit a later stock enemy.
    out.marked=true;out.motion=motion.val;out.started=started;
    const auto* stock=m_anim_storage.size()>eAnimAttack?m_anim_storage[eAnimAttack]:nullptr;
    if(intent.same(m_object->OXRMP_MeleeIntent())&&cur_anim_info().get_motion()==eAnimAttack&&m_object->Visual()&&
       m_object->Visual()->dcast_PKinematicsAnimated()&&
       !has_override_animation()&&m_tAction==ACT_ATTACK&&stock&&cur_anim_info().index<stock->count&&
       motion.valid()&&get_motion_id(eAnimAttack,cur_anim_info().index)==motion)out.intent=intent;
    return out;
}
void CControlAnimationBase::OXRMP_MeleeMarker(MotionID motion,u32 started,float time_perc,oxrmp::managed_ai_attention_native::MeleePlayback& playback)noexcept
{
    if(!playback.marked||!playback.intent.same(m_object->OXRMP_MeleeIntent())||playback.motion!=motion.val||playback.started!=started||
       m_tAction!=ACT_ATTACK||has_override_animation()||cur_anim_info().get_motion()!=eAnimAttack||m_object->EnemyMan.get_enemy())return;
    // Stock AA_GetParams asserts/falls back on unknown metadata. Use only a
    // unique exact registered marker of the actual played stock variant.
    unsigned match=0,count=0,index=0;
    for(const auto& params:m_attack_anims){if(params.motion==motion&&params.time==time_perc){match=index;++count;}++index;}
    if(count!=1||!playback.consume(match))return;
    (void)oxrmp::managed_ai_attention_native::stock_melee_marker(*m_object,playback.intent,m_attack_anims[match]);
}

void CControlAnimationBase::check_hit(MotionID motion, float time_perc)''')])
    # Capture only the genuine original global custom marker. Native stock
    # sound, particles, ordinary victim receive and shell effects run once as
    # before. Guest delivery never invokes on_threaten_execute itself.
    edit('ai/monsters/control_animation.h',[
        (b'    u32 event_id;\n    IC SAnimationSignalEventData',b'    u32 event_id;\n    bool oxrmp_global{};\n    IC SAnimationSignalEventData')])
    edit('ai/monsters/control_animation.cpp',[
        (b'SAnimationSignalEventData anim_event(part.get_motion(), event.time_perc, event.event_id);',
         b'SAnimationSignalEventData anim_event(part.get_motion(), event.time_perc, event.event_id);\n                    anim_event.oxrmp_global=&part==&m_data.global;')])
    edit('ai/monsters/control_threaten.h',[
        (b'typedef CControl_ComCustom<SControlThreatenData> inherited;',
         b'typedef CControl_ComCustom<SControlThreatenData> inherited;\n    bool m_oxrmp_stomp_consumed{};')])
    edit('ai/monsters/control_threaten.cpp',[
        (b'#include "control_threaten.h"',b'#include "control_threaten.h"\n#include "pseudogigant/pseudo_gigant.h"'),
        (b'void CControlThreaten::activate()\n{',b'void CControlThreaten::activate()\n{\n    m_oxrmp_stomp_consumed=false;'),
        (b'''        if (event_data->event_id == CControlAnimation::eAnimationCustom)
            m_object->on_threaten_execute();''',b'''        if (event_data->event_id == CControlAnimation::eAnimationCustom)
        {
            auto* giant=dynamic_cast<CPseudoGigant*>(m_object);
            auto* skeleton=giant&&giant->Visual()?giant->Visual()->dcast_PKinematicsAnimated():nullptr;
            const bool exact=giant&&skeleton&&is_active()&&!m_oxrmp_stomp_consumed&&event_data->oxrmp_global&&
                m_data.animation&&!xr_strcmp(m_data.animation,"stand_kick_0")&&m_data.time==.43f&&event_data->time_perc==m_data.time&&
                event_data->motion.valid()&&event_data->motion==skeleton->ID_Cycle_Safe(m_data.animation)&&
                m_man->check_capturer(this,ControlCom::eControlAnimation);
            if(exact)m_oxrmp_stomp_consumed=true;
            m_object->on_threaten_execute(); // preserve original stock victim and world effects
            if(exact)giant->OXRMP_ManagedStompPulse();
        }''')])
    edit('ai/monsters/pseudogigant/pseudo_gigant.h',[
        (b'    float m_kick_damage;',b'''    float m_kick_damage;
    friend class CControlThreaten;
    u64 m_oxrmp_stomp_marker{};
    u32 m_oxrmp_stomp_frame{};
    void OXRMP_ManagedStompPulse() noexcept;'''),
        (b'    virtual void on_threaten_execute();',b'''    virtual void on_threaten_execute();
    bool OXRMP_ManagedStompWitness(u64& marker,u32& frame,float& power,float& range)const noexcept
    {
        if(!m_oxrmp_stomp_marker)return false;
        marker=m_oxrmp_stomp_marker;frame=m_oxrmp_stomp_frame;power=m_kick_damage;range=m_threaten_dist_max;
        return true;
    }''')])
    edit('ai/monsters/pseudogigant/pseudo_gigant.cpp',[
        (b'#include "ai/monsters/pseudogigant/pseudo_gigant.h"',b'#include "ai/monsters/pseudogigant/pseudo_gigant.h"\n#include "managed_zone_hooks.hpp"'),
        (b'void CPseudoGigant::on_threaten_execute()',b'''void CPseudoGigant::OXRMP_ManagedStompPulse() noexcept
{
    if(m_oxrmp_stomp_marker==u64(-1))return;
    ++m_oxrmp_stomp_marker;m_oxrmp_stomp_frame=Device.dwFrame;
    oxrmp::managed_zone_native::gigant_stomp(*this);
}

void CPseudoGigant::on_threaten_execute()''')])
    # Participate in the original stock special-control scheduler only when
    # it has no ordinary foe. The original controller itself captures pure
    # direction/path/animation and pays its actual activation cooldown.
    edit('ai/monsters/control_threaten.h',[
        (b'#include "control_combase.h"',b'#include "control_combase.h"\n#include "managed_ai_attention_hooks.hpp"'),
        (b'    bool m_oxrmp_stomp_consumed{};',b'''    bool m_oxrmp_stomp_consumed{};
    oxrmp::managed_ai_attention_native::StompTarget m_oxrmp_stomp_target;
public:
    bool OXRMP_PrepareManaged();
    bool OXRMP_ManagedTarget(const oxrmp::managed_ai_attention_native::MeleeKey& key)const noexcept
    {return m_oxrmp_stomp_target.key.same(key);}''')])
    edit('ai/monsters/control_manager_custom.cpp',[
        (b'''void CControlManagerCustom::check_threaten()
{
    if (!m_man->check_start_conditions(ControlCom::eControlThreaten))
        return;
    if (!m_object->check_start_conditions(ControlCom::eControlThreaten))
        return;''',b'''void CControlManagerCustom::check_threaten()
{
    const bool managed=m_threaten_anim&&!xr_strcmp(m_threaten_anim,"stand_kick_0")&&m_threaten_time==.43f&&m_threaten->OXRMP_PrepareManaged();
    if(!managed)
    {
        if (!m_man->check_start_conditions(ControlCom::eControlThreaten))
            return;
        if (!m_object->check_start_conditions(ControlCom::eControlThreaten))
            return;
    }''')])
    edit('ai/monsters/control_threaten.cpp',[
        (b'void CControlThreaten::reinit() { inherited::reinit(); }',b'''void CControlThreaten::reinit() { inherited::reinit();m_oxrmp_stomp_target={};m_oxrmp_stomp_consumed=false; }
bool CControlThreaten::OXRMP_PrepareManaged()
{
    if(is_active())return false; // do not replace the target of an active clip
    m_oxrmp_stomp_target={};
    if(m_man->is_captured_pure()||m_object->EnemyMan.get_enemy())return false;
    auto* giant=dynamic_cast<CPseudoGigant*>(m_object);
    oxrmp::managed_ai_attention_native::StompTarget selected{};
    if(!giant||!oxrmp::managed_ai_attention_native::gigant_stomp_target(*giant,nullptr,selected)||
       !selected.key.active()||!giant->OXRMP_ManagedStompCanStart(selected.foot)||
       !m_man->direction().is_face_target(selected.foot,PI_DIV_6))return false;
    m_oxrmp_stomp_target=selected;return true;
}'''),
        (b'    ctrl_dir->heading.target_angle = m_man->direction().angle_to_target(m_object->EnemyMan.get_enemy()->Position());\n\n    //////////////////////////////////////////////////////////////////////////',
         b'''    ctrl_dir->heading.target_angle = m_man->direction().angle_to_target(m_oxrmp_stomp_target.key.active()?
        m_oxrmp_stomp_target.foot:m_object->EnemyMan.get_enemy()->Position());

    //////////////////////////////////////////////////////////////////////////'''),
        (b'void CControlThreaten::update_schedule()\n{',b'''void CControlThreaten::update_schedule()
{
    if(m_oxrmp_stomp_target.key.active())
    {
        // Ordinary enemies and script control have priority. End through
        // the original controller owner, never swap an active guest clip
        // to an ordinary victim or another guest.
        if(m_object->EnemyMan.get_enemy()||m_object->GetScriptControl())
        {m_man->notify(ControlCom::eventThreatenEnd,0);return;}
        auto* giant=dynamic_cast<CPseudoGigant*>(m_object);
        oxrmp::managed_ai_attention_native::StompTarget current{};
        if(giant&&oxrmp::managed_ai_attention_native::gigant_stomp_target(*giant,&m_oxrmp_stomp_target.key,current)&&
           m_oxrmp_stomp_target.key.same(current.key))
        {
            auto* ctrl_dir=(SControlDirectionData*)m_man->data(this,ControlCom::eControlDir);
            if(ctrl_dir){m_oxrmp_stomp_target.foot=current.foot;ctrl_dir->heading.target_angle=m_man->direction().angle_to_target(current.foot);}
        }
        // A missing current proof grants no new direction or hit. The stock
        // animation can still end naturally; its marker MUST reborrow again.
        return;
    }'''),
        (b'void CControlThreaten::on_release()\n{',b'void CControlThreaten::on_release()\n{\n    m_oxrmp_stomp_target={};'),
        (b'''            if(exact)m_oxrmp_stomp_consumed=true;
            m_object->on_threaten_execute(); // preserve original stock victim and world effects''',b'''            if(exact)m_oxrmp_stomp_consumed=true;
            if(m_oxrmp_stomp_target.key.active())
            {
                // A failed/old/foreign marker can never hit actor0; a jump
                // dodges the actual Strike separately at the native owner.
                oxrmp::managed_ai_attention_native::StompTarget current{};
                if(exact&&oxrmp::managed_ai_attention_native::gigant_stomp_target(*giant,&m_oxrmp_stomp_target.key,current)&&
                   m_oxrmp_stomp_target.key.same(current.key)&&!giant->EnemyMan.get_enemy())
                    giant->OXRMP_ManagedGuestStompExecute();
                return;
            }
            m_object->on_threaten_execute(); // preserve original stock victim and world effects''')])
    edit('ai/monsters/pseudogigant/pseudo_gigant.h',[
        (b'    void OXRMP_ManagedStompPulse() noexcept;',b'''    void OXRMP_ManagedStompPulse() noexcept;
    bool m_oxrmp_stomp_world_only{};
    void OXRMP_ManagedGuestStompExecute();'''),
        (b'    bool OXRMP_ManagedStompWitness(',b'''    bool OXRMP_ManagedStompRange(const Fvector&)const noexcept;
    bool OXRMP_ManagedStompCanStart(const Fvector&);
    bool OXRMP_ManagedStompWitness(''')])
    edit('ai/monsters/pseudogigant/pseudo_gigant.cpp',[
        (b'#include "managed_zone_hooks.hpp"',b'#include "managed_zone_hooks.hpp"\n#include <cmath>'),
        (b'void CPseudoGigant::OXRMP_ManagedStompPulse() noexcept',b'''bool CPseudoGigant::OXRMP_ManagedStompRange(const Fvector& point)const noexcept
{
    if(!_valid(point)||!_valid(Position())||!std::isfinite(m_threaten_dist_min)||!std::isfinite(m_threaten_dist_max)||
       m_threaten_dist_min<0.f||m_threaten_dist_max<=m_threaten_dist_min||m_threaten_dist_max>1000.f||
       !std::isfinite(m_kick_damage)||m_kick_damage<=0.f||m_kick_damage>1000.f)return false;
    const float dist=point.distance_to(Position());
    return std::isfinite(dist)&&dist>=m_threaten_dist_min&&dist<=m_threaten_dist_max;
}
bool CPseudoGigant::OXRMP_ManagedStompCanStart(const Fvector& point)
{
    // Same original StateMan ability, cooldown and range, with a verified
    // numeric point instead of inventing an EnemyMan entry.
    return !EnemyMan.get_enemy()&&inherited::check_start_conditions(ControlCom::eControlThreaten)&&
        m_time_next_threaten<=time()&&OXRMP_ManagedStompRange(point);
}
void CPseudoGigant::OXRMP_ManagedGuestStompExecute()
{
    if(m_oxrmp_stomp_world_only||EnemyMan.get_enemy()||!g_Alive())return;
    // Exact original world sound/particle and shell effects. Its actor0
    // camera, slowdown and ordinary hit must NOT run for this private target,
    // even if an ordinary enemy appeared during stock world callbacks.
    struct Scope {bool& flag;~Scope(){flag=false;}} scope{m_oxrmp_stomp_world_only};
    m_oxrmp_stomp_world_only=true;
    on_threaten_execute();
    OXRMP_ManagedStompPulse();
}

void CPseudoGigant::OXRMP_ManagedStompPulse() noexcept'''),
        (b'    CActor* pA = const_cast<CActor*>(smart_cast<const CActor*>(EnemyMan.get_enemy()));',b'''    if(m_oxrmp_stomp_world_only)return; // only actual private-target native marker
    CActor* pA = const_cast<CActor*>(smart_cast<const CActor*>(EnemyMan.get_enemy()));''')])
    edit('ai/monsters/basemonster/base_monster.h',[
        (b'    const oxrmp::managed_ai_attention_native::MeleeIntent& OXRMP_MeleeIntent()const noexcept{return m_oxrmp_melee;}',b'''    const oxrmp::managed_ai_attention_native::MeleeIntent& OXRMP_MeleeIntent()const noexcept{return m_oxrmp_melee;}
    void OXRMP_HandoffSpecial()noexcept
    {
        // Clear only the old point-only approach/clip authority before the
        // actual Threaten capture stops its native path. No stock FSM change.
        m_oxrmp_managed_threat_path=false;m_oxrmp_managed_retreat=false;
        m_oxrmp_managed_threat_epoch=0;m_oxrmp_managed_threat_birth=0;m_oxrmp_melee.clear();
    }''')])
    edit('ai/monsters/control_manager_custom.cpp',[
        (b'    m_man->capture(this, ControlCom::eControlThreaten);',b'    if(managed)m_object->OXRMP_HandoffSpecial();\n    m_man->capture(this, ControlCom::eControlThreaten);')])
    edit('ai/monsters/control_threaten.cpp',[
        (b'    if(!giant||!oxrmp::managed_ai_attention_native::gigant_stomp_target(*giant,nullptr,selected)||',b'''    auto* skeleton=giant&&giant->Visual()?giant->Visual()->dcast_PKinematicsAnimated():nullptr;
    if(!giant||!skeleton||!skeleton->ID_Cycle_Safe("stand_kick_0").valid()||!giant->OXRMP_ManagedStompCooldownReady()||
       !oxrmp::managed_ai_attention_native::gigant_stomp_target(*giant,nullptr,selected)||''')])
    edit('ai/monsters/pseudogigant/pseudo_gigant.h',[
        (b'    bool OXRMP_ManagedStompCanStart(const Fvector&);',b'    bool OXRMP_ManagedStompCooldownReady();\n    bool OXRMP_ManagedStompCanStart(const Fvector&);')])
    edit('ai/monsters/pseudogigant/pseudo_gigant.cpp',[
        (b'''bool CPseudoGigant::OXRMP_ManagedStompCanStart(const Fvector& point)
{
    // Same original StateMan ability, cooldown and range, with a verified
    // numeric point instead of inventing an EnemyMan entry.
    return !EnemyMan.get_enemy()&&inherited::check_start_conditions(ControlCom::eControlThreaten)&&
        m_time_next_threaten<=time()&&OXRMP_ManagedStompRange(point);
}''',b'''bool CPseudoGigant::OXRMP_ManagedStompCooldownReady()
{
    return g_Alive()&&StateMan&&!EnemyMan.get_enemy()&&inherited::check_start_conditions(ControlCom::eControlThreaten)&&m_time_next_threaten<=time();
}
bool CPseudoGigant::OXRMP_ManagedStompCanStart(const Fvector& point)
{
    // Same original StateMan ability, cooldown and range, with a verified
    // numeric point instead of inventing an EnemyMan entry.
    return OXRMP_ManagedStompCooldownReady()&&OXRMP_ManagedStompRange(point);
}''')])
    # Feed the exact independently visible hostile guest's native foot
    # distance into the ORIGINAL no-ordinary-enemy visibility decision.
    # The stock setter owns model transition, sound, particles and cooldown;
    # actual CSE birth and stock predator mesh remain the renderer authority.
    edit('ai/monsters/bloodsucker/bloodsucker.cpp',[
        (b'#include "StdAfx.h"',b'#include "StdAfx.h"\n#include "managed_ai_attention_hooks.hpp"\n#include <cmath>'),
        (b'''    else
    {
        set_visibility_state(full_visibility);
    }
}

void CAI_Bloodsucker::UpdateCL()''',b'''    else
    {
        float oxrmp_distance{};
        // Never reinterpret explicit script/manual visibility, actual
        // ordinary enemy, death, or runaway behavior as a guest decision.
        if(m_force_visibility_state==unset&&m_vis_state==0&&
           oxrmp::managed_ai_attention_native::bloodsucker_visibility_distance(*this,oxrmp_distance))
        {
            const float full=get_full_visibility_radius(),partial=get_partial_visibility_radius();
            if(std::isfinite(full)&&std::isfinite(partial)&&full>=0.f&&partial>=full)
            {
                // Same stock visibility thresholds; the original setter
                // performs the actual transition and its minimum delay.
                if(oxrmp_distance<=full)set_visibility_state(full_visibility);
                else if(oxrmp_distance<=partial)set_visibility_state(partial_visibility);
                else set_visibility_state(no_visibility);
                return;
            }
        }
        set_visibility_state(full_visibility);
    }
}

void CAI_Bloodsucker::UpdateCL()''')])
    # Every actual native hit-memory write gets a non-wrapping revision.
    # The paid guest receipt binds only that exact sanitized stock record;
    # another ordinary hit (including same-frame anonymous) invalidates it.
    edit('ai/monsters/monster_hit_memory.h',[
        (b'    xr_vector<SMonsterHit> m_hits;',b'    xr_vector<SMonsterHit> m_hits;\n    u64 m_oxrmp_hit_revision{};'),
        (b'    auto get_num_hits() const { return m_hits.size(); }',b'''    auto get_num_hits() const { return m_hits.size(); }
    u64 OXRMP_ManagedHitRevision()const noexcept{return m_oxrmp_hit_revision==u64(-1)?0:m_oxrmp_hit_revision;}''')])
    edit('ai/monsters/monster_hit_memory.cpp',[
        (b'void CMonsterHitMemory::add_hit(IGameObject* who, const EHitSide side)\n{',b'''void CMonsterHitMemory::add_hit(IGameObject* who, const EHitSide side)
{
    if(m_oxrmp_hit_revision!=u64(-1))++m_oxrmp_hit_revision;''')])
    return out
