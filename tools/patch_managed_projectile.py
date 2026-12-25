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
        hdr:patch(hdr,[(b'    void CommitEvents(); // @ the start of frame', b'    bool OXRMP_ManagedFirstContact(const SBullet&, collide::rq_result&, Fvector&, Fvector&, float&, float&);\n    void CommitEvents(); // @ the start of frame'),(b'#include "WeaponAmmo.h"',b'#include "WeaponAmmo.h"\n#include "managed_projectile_stamp.hpp"'),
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
        src:patch(src,[(b'bool CBulletManager::trajectory_check_error(Fvector& previous_position,', b'''bool CBulletManager::OXRMP_ManagedFirstContact(const SBullet& draft, collide::rq_result& hit, Fvector& point, Fvector& direction, float& collision_time, float& collision_speed)
{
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
    SBullet trial=draft;
    const float time=trajectory_select_pick_time(trial,0.f,dt,gravity,m_fAirResistanceK);
    if(!std::isfinite(time)||time<=0.f||time>dt)return false;
    const auto start=trajectory_position(trial.start_position,trial.start_velocity,gravity,m_fAirResistanceK,0.f);
    const auto end=trajectory_position(trial.start_position,trial.start_velocity,gravity,m_fAirResistanceK,time);
    Fvector ray_dir=Fvector().sub(end,start);const float distance=ray_dir.magnitude();
    if(!_valid(start)||!_valid(end)||!std::isfinite(distance)||distance<=EPS_L)return false;
    ray_dir.mul(1.f/distance);trial.dir=ray_dir;trial.flags.ricochet_was=0;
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

bool CBulletManager::trajectory_check_error(Fvector& previous_position,'''),(b'#include "Level_Bullet_Manager.h"',b'#include "Level_Bullet_Manager.h"\n#include "managed_projectile_hooks.hpp"'),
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
