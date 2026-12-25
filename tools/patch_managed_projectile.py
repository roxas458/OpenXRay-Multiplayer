"""Matched native host fixture: direct exact stock collision, no deferred guest event."""
def edits(engine, prior):
    def patch(path, changes):
        data=prior.get(path,path.read_bytes())
        nl=b'\r\n' if b'\r\n' in data else b'\n'
        for old,new in changes:
            a=old.replace(b'\n',nl);b=new.replace(b'\n',nl)
            if data.count(a)!=1:raise SystemExit('Unexpected stock managed projectile context: '+str(path))
            data=data.replace(a,b,1)
        return data
    src=engine/'src/xrGame/Level_Bullet_Manager.cpp'
    hdr=engine/'src/xrGame/Level_Bullet_Manager.h'
    form=engine/'src/xrEngine/xr_collide_form.h'
    fire=engine/'src/xrGame/WeaponFire.cpp'
    magazined=engine/'src/xrGame/WeaponMagazined.cpp'
    weapon_header=engine/'src/xrGame/Weapon.h'
    dispersion=engine/'src/xrGame/WeaponDispersion.cpp'
    shooting=engine/'src/xrGame/ShootingObject.cpp'
    # Reject actual private stock entry before any ordinary ammo, wear,
    # sound, state, RNG or HUD callback. AddBullet alone is too late:
    # FireTrace has already decreased condition and will pop a round.
    source_guard=b'    if (oxrmp::managed_projectile_native::block_private_discharge(H_Parent() ? H_Parent()->ID() : u16(-1), ID())) return;\n'
    trace=b'''    bullet_test_callback_data data;
    data.pBullet = &bullet;'''
    query=b'''    bool const result = Level().ObjectSpace.RayQuery(
        storage, RD, CBulletManager::firetrace_callback, &data, CBulletManager::test_callback, NULL);'''
    # Extract the exact pinned stock tracer/condition block and exact final
    # magazine pop, preserving each source byte and their ordinary ordering.
    # The private LocalPM may use these same engine methods ONLY behind its
    # separate sealed actual receiver receipt; ordinary FireTrace stays fenced.
    original=prior.get(fire,fire.read_bytes()).replace(b'\r\n',b'\n')
    start=b'    VERIFY(u16(-1) != l_cartridge.bullet_material_idx);'
    end=b'    float fire_disp = 0.f;'
    tail_start=b'    // Ammo\n    m_magazine.pop_back();'
    tail_end=b'\n}\n\nvoid CWeapon::StopShooting()'
    if any(original.count(mark)!=1 for mark in (start,end,tail_start,tail_end)):
        raise SystemExit('Unexpected pinned native stock trace extraction')
    prepare=original[original.index(start):original.index(end)]
    pop=original[original.index(tail_start):original.index(tail_end)]
    if b'ChangeCondition(-GetWeaponDeterioration() * l_cartridge.param_s.impair)' not in prepare or b'--iAmmoElapsed' not in pop:
        raise SystemExit('Lost stock tracer/wear or magazine pop')
    methods=(b'void CWeapon::OXRMP_StockTracePrepare(CCartridge& l_cartridge)\n{\n'+prepare.rstrip()+b'\n}\n\n'
             b'void CWeapon::OXRMP_StockTracePop()\n{\n'+pop+b'\n}\n\n')
    return {
        weapon_header:patch(weapon_header,[(b'class CWeaponMagazined;',b'class CWeaponMagazined;\nnamespace oxrmp::managed_supply {class LocalPM;}'),
            (b'    virtual void FireTrace(const Fvector& P, const Fvector& D);',b'''    virtual void FireTrace(const Fvector& P, const Fvector& D);
private:
    friend class oxrmp::managed_supply::LocalPM;
    void OXRMP_StockTracePrepare(CCartridge&);
    void OXRMP_StockTracePop();
    float OXRMP_StockConditionDispersionAt(float condition) const;
    float OXRMP_StockBaseDispersionAt(float cartridge_k,float condition);
protected:''')]),
        dispersion:patch(dispersion,[(b'    return (1.f + fireDispersionConditionFactor * (1.f - GetCondition()));',b'''    return OXRMP_StockConditionDispersionAt(GetCondition());
}

float CWeapon::OXRMP_StockConditionDispersionAt(float condition) const
{
    return (1.f + fireDispersionConditionFactor * (1.f - condition));'''),
            (b'    return fireDispersionBase * cur_silencer_koef.fire_dispersion * cartridge_k * GetConditionDispersionFactor();',b'''    return OXRMP_StockBaseDispersionAt(cartridge_k,GetCondition());
}

float CWeapon::OXRMP_StockBaseDispersionAt(float cartridge_k,float condition)
{
    return fireDispersionBase * cur_silencer_koef.fire_dispersion * cartridge_k * OXRMP_StockConditionDispersionAt(condition);''')]),
        fire:patch(fire,[(b'#include "Weapon.h"',b'#include "Weapon.h"\n#include "managed_projectile_hooks.hpp"'),
            (b'void CWeapon::FireTrace(const Fvector& P, const Fvector& D)\n{\n',b'void CWeapon::FireTrace(const Fvector& P, const Fvector& D)\n{\n'+source_guard),
            (prepare,b'    OXRMP_StockTracePrepare(l_cartridge);\n\n'),(pop,b'    OXRMP_StockTracePop();\n'),
            (b'void CWeapon::StopShooting()',methods+b'void CWeapon::StopShooting()')]),
        magazined:patch(magazined,[(b'#include "WeaponMagazined.h"',b'#include "WeaponMagazined.h"\n#include "managed_projectile_hooks.hpp"'),
            (b'void CWeaponMagazined::FireStart()\n{\n',b'void CWeaponMagazined::FireStart()\n{\n'+source_guard),
            (b'void CWeaponMagazined::state_Fire(float dt)\n{\n',b'void CWeaponMagazined::state_Fire(float dt)\n{\n'+source_guard)]),
        shooting:patch(shooting,[(b'#include "ShootingObject.h"',b'#include "ShootingObject.h"\n#include "managed_projectile_hooks.hpp"'),
            (b'    const CCartridge& cartridge, u16 parent_id, u16 weapon_id, bool send_hit, int iShotNum /*= 0*/)\n{\n',b'    const CCartridge& cartridge, u16 parent_id, u16 weapon_id, bool send_hit, int iShotNum /*= 0*/)\n{\n    if (oxrmp::managed_projectile_native::block_private_discharge(parent_id, weapon_id)) return;\n')]),
        hdr:patch(hdr,[(b'    void CommitEvents(); // @ the start of frame', b'''private:
    friend class oxrmp::managed_projectile_native::GuestDischargeReceiver;
    bool OXRMP_ManagedFirstContactTrial(SBullet&, collide::rq_result&, Fvector&, Fvector&, float&, float&, Fvector&, float&);
    std::unique_ptr<oxrmp::managed_projectile_native::MutantImpact> OXRMP_ManagedDischarge(const oxrmp::managed_projectile::GuestBirth&,const SBullet&,const oxrmp::lifetime::Mark&);
public:
    bool OXRMP_ManagedFirstContact(const SBullet&, collide::rq_result&, Fvector&, Fvector&, float&, float&);
    void CommitEvents(); // @ the start of frame'''),(b'#include "WeaponAmmo.h"',b'#include "WeaponAmmo.h"\n#include "managed_projectile_stamp.hpp"\n#include <memory>\nnamespace oxrmp::managed_projectile_native { class MutantImpact; class GuestDischargeReceiver; }'),
            (b'    u32 init_frame_num;',b'    oxrmp::managed_projectile::Birth oxrmp_birth{};\n    bool oxrmp_contact_used{};\n    u32 init_frame_num;'),
            # The actual stock SP constructor leaves these inactive fields
            # uninitialized; the reversible trial copy must be well-defined.
            (b'u32 change_rajectory_count;',b'u32 change_rajectory_count{};'),
            (b'float material_piercing;',b'float material_piercing{};'),
            (b'u32 m_dwID;',b'u32 m_dwID{};'),(b'float density;',b'float density{};'),(b'Fvector begin_density;',b'Fvector begin_density{};')]),
        form:patch(form,[(b'    const ElementVec& _GetElements() { return elements; }',b'''    const ElementVec& _GetElements() { return elements; }
    // Only the verified private owner-frame uses this: stock CForm caches
    // world-space elements by Device frame, including before managed pose sync.
    void OXRMP_RefreshManagedProjectile() { BuildTopLevel(); BuildState(); }''')]),
        src:patch(src,[(b'bool CBulletManager::trajectory_check_error(Fvector& previous_position,', b'''std::unique_ptr<oxrmp::managed_projectile_native::MutantImpact> CBulletManager::OXRMP_ManagedDischarge(const oxrmp::managed_projectile::GuestBirth& source,const SBullet& actual,const oxrmp::lifetime::Mark& tx)
{
    namespace mp=oxrmp::managed_projectile_native;
#ifdef DEBUG
    if(m_thread_id!=std::this_thread::get_id())return {};
#endif
    if(Device.dwPrecacheFrame||!mp::guest_transaction_current(source,tx)||actual.parent_id!=source.actor_id||actual.weapon_id!=source.weapon_id||
       actual.flags.allow_sendhit||actual.flags.explosive||actual.flags.magnetic_beam||actual.hit_type!=ALife::eHitTypeFireWound||
       !std::isfinite(actual.hit_param.power)||actual.hit_param.power<=0.f||!std::isfinite(actual.hit_param.impulse)||actual.hit_param.impulse<0.f||
       !std::isfinite(actual.armor_piercing)||actual.armor_piercing<0.f||!std::isfinite(actual.max_speed)||actual.max_speed<=0.f)return {};
    // Canonical identity is read back from the exact randomized native shot,
    // not the old detached aiming diagnostic. Actual CBulletManager owns the
    // same-stock flight segment and consumes its real collision only below.
    const auto target=mp::probe_guest_target(source,actual);
    if(!target||target->kind!=2)return {};
    SBullet trial=actual;collide::rq_result hit{};Fvector point{},direction{},chord{};float time{},speed{},chord_range{};
    if(!OXRMP_ManagedFirstContactTrial(trial,hit,point,direction,time,speed,chord,chord_range))return {};
    auto* body=dynamic_cast<CAI_Boar*>(smart_cast<CGameObject*>(hit.O));
    if(!body||typeid(*body)!=typeid(CAI_Boar)||!body->g_Alive()||!body->in_solid_state()||body->ID()!=target->target||
       reinterpret_cast<std::uintptr_t>(static_cast<CGameObject*>(body))!=target->target_object||
       hit.element!=target->bone||hit.range!=target->range||time!=target->time||speed!=target->speed||
       point.x!=target->point[0]||point.y!=target->point[1]||point.z!=target->point[2]||
       direction.x!=target->direction[0]||direction.y!=target->direction[1]||direction.z!=target->direction[2])return {};
    // DynamicObjectHit's exact stock world -> object -> bone conversion.
    auto* rig=body->Visual()?body->Visual()->dcast_PKinematics():nullptr;
    if(!rig||target->bone>=rig->LL_BoneCount()||!rig->LL_GetBoneVisible(target->bone)||rig->LL_GetData(target->bone).game_mtl_idx!=target->material||
       target->material==UINT16_MAX||target->material>=GMLib.CountMaterial()||!GMLib.GetMaterialByIdx(target->material))return {};
    const auto invertible=[](const Fmatrix& m){Fvector cross;cross.crossproduct(m.i,m.j);const float det=cross.dotproduct(m.k);return _valid(m)&&std::isfinite(det)&&std::abs(det)>EPS_L;};
    const auto& world=body->XFORM();const auto& bone=rig->LL_GetBoneInstance(target->bone).mTransform;
    if(!invertible(world)||!invertible(bone))return {};
    Fmatrix inv_world,inv_bone;inv_world.invert(world);inv_bone.invert(bone);
    Fvector point_obj,point_bone;inv_world.transform_tiny(point_obj,point);inv_bone.transform_tiny(point_bone,point_obj);
    if(!_valid(point_bone))return {};
    bullet_test_callback_data data{};data.pBullet=&trial;
    const collide::ray_defs ray(actual.start_position,chord,chord_range,CDB::OPT_FULL_TEST,collide::rqtBoth);
    if(!test_callback(ray,hit.O,&data)||!mp::guest_transaction_current(source,tx))return {};
    const float ap=trial.armor_piercing;SBullet_Hit stock_hit{};Fvector normal{};
    if(!ObjectHit(&stock_hit,&trial,point,hit,target->material,normal))return {};
    // First CLOSED stock lane: only a terminal actual collision. If stock
    // material lets the bullet continue/ricochet, no unsupported hit occurs.
    if(trial.speed!=0.f||trial.flags.ricochet_was||!_valid(normal)||!std::isfinite(stock_hit.power)||stock_hit.power<=0.f||
       !std::isfinite(stock_hit.impulse)||stock_hit.impulse<0.f||!mp::guest_transaction_current(source,tx))return {};
    const auto rechecked=mp::probe_guest_target(source,actual);
    if(!rechecked||!rechecked->same(*target))return {};
    SHit impact(stock_hit.power,direction,nullptr,target->bone,point_bone,stock_hit.impulse,actual.hit_type,ap,actual.flags.aim_bullet);
    static std::atomic<std::uint64_t> next_serial{1};auto serial=next_serial.load(std::memory_order_relaxed);
    while(serial&&serial!=UINT64_MAX&&!next_serial.compare_exchange_weak(serial,serial+1,std::memory_order_relaxed)){}
    if(!serial||serial==UINT64_MAX)return {};
    return std::unique_ptr<mp::MutantImpact>(new mp::MutantImpact(*target,impact,serial,tx));
}

bool CBulletManager::OXRMP_ManagedFirstContact(const SBullet& draft, collide::rq_result& hit, Fvector& point, Fvector& direction, float& collision_time, float& collision_speed)
{
    SBullet trial=draft;Fvector chord{};float chord_range{};
    return OXRMP_ManagedFirstContactTrial(trial,hit,point,direction,collision_time,collision_speed,chord,chord_range);
}
bool CBulletManager::OXRMP_ManagedFirstContactTrial(SBullet& trial, collide::rq_result& hit, Fvector& point, Fvector& direction, float& collision_time, float& collision_speed, Fvector& chord, float& chord_range)
{
    const auto& draft=trial;
    // Native first-segment preflight only. No live bullet, stock hit callback,
    // RNG, FX or deferred event. Refuse all ambiguous/blocked geometry.
    if (!g_pGameLevel || &Level().BulletManager()!=this || GameID()!=eGameIDSingle || Device.Paused() ||
        !oxrmp::managed_projectile_native::block_private_discharge(draft.parent_id,draft.weapon_id) ||
        draft.flags.allow_sendhit || draft.flags.explosive || draft.flags.magnetic_beam || draft.oxrmp_birth.valid() ||
        draft.life_time!=0.f || draft.fly_dist!=0.f || draft.init_frame_num!=Device.dwFrame ||
        !_valid(draft.start_position) || !_valid(draft.start_velocity) || !_valid(draft.bullet_pos) ||
        !std::isfinite(draft.speed) || draft.speed<1.f || !std::isfinite(draft.max_dist) || draft.max_dist<=0.f ||
        !std::isfinite(m_fGravityConst) || m_fGravityConst<=0.f || !std::isfinite(m_fAirResistanceK) || m_fAirResistanceK<=0.f) return false;
    const float dt=float(Device.dwTimeDelta)*g_bullet_time_factor/1000.f;
    if(!std::isfinite(dt)||dt<.001f||dt>.25f)return false;
    const Fvector gravity=Fvector().set(0.f,-m_fGravityConst,0.f);
    const float time=trajectory_select_pick_time(trial,0.f,dt,gravity,m_fAirResistanceK);
    if(!std::isfinite(time)||time<=0.f||time>dt)return false;
    const auto start=trajectory_position(trial.start_position,trial.start_velocity,gravity,m_fAirResistanceK,0.f);
    const auto end=trajectory_position(trial.start_position,trial.start_velocity,gravity,m_fAirResistanceK,time);
    Fvector ray_dir=Fvector().sub(end,start);const float distance=ray_dir.magnitude();
    if(!_valid(start)||!_valid(end)||!std::isfinite(distance)||distance<=EPS_L)return false;
    ray_dir.mul(1.f/distance);chord=ray_dir;chord_range=distance;trial.dir=ray_dir;trial.flags.ricochet_was=0;
    collide::rq_results hits;const collide::ray_defs ray(start,ray_dir,distance,CDB::OPT_FULL_TEST,collide::rqtBoth);
    if(!Level().ObjectSpace.RayQuery(hits,ray,nullptr,nullptr,nullptr,nullptr)||!hits.r_count())return false;
    const auto& first=*hits.r_begin();
    if(!first.O||first.element<0||!std::isfinite(first.range)||first.range<=EPS_L||first.range>distance)return false;
    if(hits.r_count()>1){const auto& next=*(hits.r_begin()+1);if(!std::isfinite(next.range)||next.range<=first.range+.001f)return false;}
    bullet_test_callback_data data{};data.pBullet=&trial;data.high_time=time;
    data.collide_position=Fvector().mad(trial.bullet_pos,trial.dir,first.range);
    update_bullet(trial,data,gravity,m_fAirResistanceK);
    if(!std::isfinite(data.collide_time)||data.collide_time<=0.f||data.collide_time>time||!std::isfinite(trial.speed)||trial.speed<=0.f||!_valid(trial.dir)||!_valid(data.collide_position))return false;
    hit=first;point=data.collide_position;direction=trial.dir;collision_time=data.collide_time;collision_speed=trial.speed;
    return true; // borrowed actual result only for the synchronous owner proof
}

bool CBulletManager::trajectory_check_error(Fvector& previous_position,'''),(b'#include "Level_Bullet_Manager.h"',b'#include "Level_Bullet_Manager.h"\n#include "managed_projectile_hooks.hpp"\n#include "managed_mutant_impact.hpp"\n#include "ai/monsters/boar/boar.h"\n#include "xrMaterialSystem/GameMtlLib.h"\n#include <atomic>'),
            (b'    VERIFY(m_thread_id == std::this_thread::get_id());\n\n    VERIFY(u16(-1) != cartridge.bullet_material_idx);',b'''    VERIFY(m_thread_id == std::this_thread::get_id());

    // The closed private participant and child cannot enter the ordinary
    // stock bullet/GE_HIT pipeline. A dedicated source+target receipt is
    // required before admitting any actual managed discharge.
    if (oxrmp::managed_projectile_native::block_private_discharge(sender_id, sendersweapon_id)) return;
    VERIFY(u16(-1) != cartridge.bullet_material_idx);'''),
            (b'    bullet.flags.aim_bullet = AimBullet;',b'    bullet.flags.aim_bullet = AimBullet;\n    oxrmp::managed_projectile_native::born(bullet);'),
            (b'    if (g_mt_config.test(mtBullets))\n    {\n        Device.seqParallel.push_back(', b'''    if (g_mt_config.test(mtBullets) && !oxrmp::managed_projectile_native::synchronous_owner_frame())
    {
        Device.seqParallel.push_back('''),
            (trace,trace.replace(b'data;',b'data{};')),
            (query,b'''    bool result = false;
    bool oxrmp_hit = false;
    if (const auto candidate = oxrmp::managed_projectile_native::probe(bullet, RD, parent_ignore_distance))
    {
        // Run the same stock probability, trajectory-time and material-impact
        // code on a reversible copy. The private actor is never retained in
        // _event::R.O or passed to generic GE_HIT/stock Actor::Hit.
        SBullet oxrmp_trial = bullet;
        bullet_test_callback_data oxrmp_data = data;
        oxrmp_data.pBullet = &oxrmp_trial;
        oxrmp_hit = oxrmp::managed_projectile_native::hit(bullet, RD, *candidate, parent_ignore_distance,
            [&](collide::rq_result& hit, u16 material) -> std::optional<oxrmp::managed_projectile_native::Impact>
            {
                if (!test_callback(RD, hit.O, &oxrmp_data))
                    return {};
                oxrmp_data.collide_position = Fvector().mad(oxrmp_trial.bullet_pos, oxrmp_trial.dir, hit.range);
                update_bullet(oxrmp_trial, oxrmp_data, gravity, air_resistance);
                if (fis_zero(oxrmp_trial.speed) || fis_zero(oxrmp_data.collide_time))
                    return {};
                const Fvector original_dir = oxrmp_trial.dir;
                const float original_ap = oxrmp_trial.armor_piercing;
                SBullet_Hit stock_hit{};
                Fvector normal{};
                if (!ObjectHit(&stock_hit, &oxrmp_trial, oxrmp_data.collide_position, hit, material, normal))
                    return {};
                return oxrmp::managed_projectile_native::Impact{stock_hit.power, original_ap, original_dir};
            });
        if (oxrmp_hit)
        {
            oxrmp_trial.oxrmp_contact_used = true;
            bullet = std::move(oxrmp_trial);
            data.collide_time = oxrmp_data.collide_time;
            data.collide_position = oxrmp_data.collide_position;
            result = true;
        }
    }
    if (!oxrmp_hit)
        result = Level().ObjectSpace.RayQuery(storage, RD, CBulletManager::firetrace_callback, &data, CBulletManager::test_callback, NULL);''')])
    }
