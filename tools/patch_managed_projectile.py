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
    trace=b'''    bullet_test_callback_data data;
    data.pBullet = &bullet;'''
    query=b'''    bool const result = Level().ObjectSpace.RayQuery(
        storage, RD, CBulletManager::firetrace_callback, &data, CBulletManager::test_callback, NULL);'''
    return {
        hdr:patch(hdr,[(b'#include "WeaponAmmo.h"',b'#include "WeaponAmmo.h"\n#include "managed_projectile_stamp.hpp"'),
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
        src:patch(src,[(b'#include "Level_Bullet_Manager.h"',b'#include "Level_Bullet_Manager.h"\n#include "managed_projectile_hooks.hpp"'),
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
