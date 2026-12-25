"""Stock head sight and exact owned native pistol reaction; no enemy enrollment."""
def edits(engine, prior):
    path=engine/'src/xrGame/sight_action.cpp'
    data=prior.get(path,path.read_bytes())
    nl=b'\r\n' if b'\r\n' in data else b'\n'
    def replace(old,new):
        nonlocal data
        a=old.replace(b'\n',nl);b=new.replace(b'\n',nl)
        if data.count(a)!=1:raise SystemExit('Unexpected stock sight action context')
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
    // Preserve the ordinary cover/body action. Only a verified living hostile
    // guest in this actual stock free-idle sight pass may adjust head target.
    if (m_sight_type == SightManager::eSightTypeCover && !m_torso_look && m_path)
    {
        Fvector oxrmp_point{};
        if (oxrmp::managed_ai_attention_native::look(object(), oxrmp_point))
            object().sight().SetPointLookAngles(oxrmp_point, object().movement().m_head.target.yaw,
                object().movement().m_head.target.pitch, m_object->eye_matrix.c);
    }''')
    out={path:data}
    game=engine/'src/xrGame'
    def edit(name, pairs):
        nonlocal path,data,nl
        path=game/name;data=prior.get(path,path.read_bytes());nl=b'\r\n' if b'\r\n' in data else b'\n'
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
    void OXRMP_ManagedFire(const oxrmp::managed_ai_attention_native::ShotPermit& shot) noexcept {m_oxrmp_managed_fire=shot;}''')])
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
            }
            if (CheckForMisfire())
            {
                StopShooting();
                return;
            }''')])
    edit('ai/monsters/basemonster/base_monster.h',[
        (b'class CBaseMonster : public CCustomMonster, public CStepManager, public CInventoryOwner\n{',b'''class CBaseMonster : public CCustomMonster, public CStepManager, public CInventoryOwner
{
    bool m_oxrmp_managed_threat_path{};''')])
    edit('ai/monsters/basemonster/base_monster_startup.cpp',[
        (b'void CBaseMonster::reinit()\n{',b'void CBaseMonster::reinit()\n{\n    m_oxrmp_managed_threat_path=false;'),
        (b'void CBaseMonster::net_Destroy()\n{',b'void CBaseMonster::net_Destroy()\n{\n    m_oxrmp_managed_threat_path=false;')])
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
        m_oxrmp_managed_threat_path=false;
    }
    StateMan->update();
    // Reborrow actual current visibility after stock FSM decisions. The
    // narrow rest-state reaction yields to other actual selected enemies,
    // script control, sounds, wounded/dead or other non-rest stock states.
    if(oxrmp::managed_ai_attention_native::monster_threat(*this,oxrmp_threat))
    {
        if(!m_oxrmp_managed_threat_path)path().prepare_builder();
        m_oxrmp_managed_threat_path=true;
        if(oxrmp_threat.retreat)
        {
            // Genuine stock panic-run control: flee the observed position
            // using native AI pathfinding, not a network displacement.
            set_action(ACT_RUN);set_state_sound(MonsterSound::eMonsterSoundPanic);
            anim().accel_activate(eAT_Aggressive);anim().accel_set_braking(false);
            path().set_retreat_from_point(oxrmp_threat.foot);path().set_generic_parameters();
        }
        else if(oxrmp_threat.close)
        {
            // The original wound persistence/provider is not yet available.
            // Stop and actually turn/growl; do not fake a hit or play a fake
            // damaging attack animation against an unregistered enemy.
            set_action(ACT_STAND_IDLE);dir().face_target(oxrmp_threat.foot);
            set_state_sound(MonsterSound::eMonsterSoundAggressive);
        }
        else
        {
            set_action(ACT_RUN);set_state_sound(MonsterSound::eMonsterSoundAggressive);
            anim().accel_activate(eAT_Aggressive);anim().accel_set_braking(false);
            path().set_target_point(ai().level_graph().vertex_position(oxrmp_threat.vertex),oxrmp_threat.vertex);
            path().set_generic_parameters();
        }
    }
    else if(m_oxrmp_managed_threat_path)
    {
        m_oxrmp_managed_threat_path=false;
        // If the stock FSM just selected another moving state, its newly
        // installed path must survive. Reset only the still-idle old path.
        const auto state=StateMan->get_state_type();
        if(!GetScriptControl()&&(!m_controlled||!m_controlled->is_under_control())&&(state==eStateRest_Idle||state==eStateRest_LookOpenPlace))path().prepare_builder();
    }''')])
    return out
