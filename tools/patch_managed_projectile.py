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
    magazined_header=engine/'src/xrGame/WeaponMagazined.h'
    rocket_header=engine/'src/xrGame/RocketLauncher.h'
    weapon_header=engine/'src/xrGame/Weapon.h'
    weapon_visual=engine/'src/xrGame/Weapon.cpp'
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
        rocket_header:patch(rocket_header,[(b'class CRocketLauncher\n{',b'''namespace oxrmp::managed_supply {class LocalPM;}
class CRocketLauncher
{
    // Read-only actual public source proof: no secondary rocket in custody.
    friend class oxrmp::managed_supply::LocalPM;
public:
    bool OXRMP_NoRocketCustody() const noexcept { return m_rockets.empty() && m_launched_rockets.empty(); }''')]),
        magazined_header:patch(magazined_header,[(b'    typedef CWeapon inherited;',b'''    typedef CWeapon inherited;
    // Exact read-only public source mode-table witness for protected stock custody.
    friend class oxrmp::managed_supply::LocalPM;''')]),
        weapon_header:patch(weapon_header,[
            (b'#include "CameraRecoil.h"',b'#include "CameraRecoil.h"\n#include <atomic>'),
            (b'    typedef CHudItemObject inherited;',b'''    typedef CHudItemObject inherited;
    // Actual completed stock render attachment only. Numeric frame/owner/
    // chosen bones and an opaque rig identity; no gameplay authority.
    std::atomic<u64> m_oxrmp_mount{0};
    std::atomic<const void*> m_oxrmp_mount_visual{nullptr};
public:
    bool OXRMP_ObserveWeaponMount(const CGameObject&,u16&,u16&,bool&,Fmatrix&) const noexcept;
private:
    void OXRMP_ClearWeaponMount() noexcept {m_oxrmp_mount.store(0,std::memory_order_release);m_oxrmp_mount_visual.store(nullptr,std::memory_order_release);}
'''),
            (b'class CWeaponMagazined;',b'class CWeaponMagazined;\nnamespace oxrmp::managed_supply {class LocalPM; template<class> class LocalStock;}'),
            (b'    virtual void FireTrace(const Fvector& P, const Fvector& D);',b'''    virtual void FireTrace(const Fvector& P, const Fvector& D);
private:
    friend class oxrmp::managed_supply::LocalPM;
    template<class> friend class oxrmp::managed_supply::LocalStock;
    void OXRMP_StockTracePrepare(CCartridge&);
    void OXRMP_StockTracePop();
    float OXRMP_StockConditionDispersionAt(float condition) const;
    float OXRMP_StockBaseDispersionAt(float cartridge_k,float condition);
protected:''')]),
        weapon_visual:patch(weapon_visual,[
            (b'void CWeapon::UpdateXForm()\n{',b'''bool CWeapon::OXRMP_ObserveWeaponMount(const CGameObject& owner,u16& right,u16& support,bool& strapped,Fmatrix& offset) const noexcept
{
    const auto mark=m_oxrmp_mount.load(std::memory_order_acquire);
    if(!mark||!Device.dwFrame||Device.dwFrame-u32(mark>>32)>1||u16(mark>>16)!=owner.ID()||
       H_Parent()!=&owner||!owner.Visual()||m_oxrmp_mount_visual.load(std::memory_order_acquire)!=owner.Visual()||
       !getReady()||getDestroy()||IsHidden()||IsHiding()||bool(mark&(u64(1)<<13))!=(GetState()==eReload))return false;
    const auto r=u16(mark&63),s=u16((mark>>6)&63);
    if(r==s||!(mark&(u64(1)<<14)))return false;
    const bool back=bool(mark&(u64(1)<<12));
    const Fmatrix actual=back?m_StrapOffset:m_Offset;
    if(m_oxrmp_mount.load(std::memory_order_acquire)!=mark)return false;
    right=r;support=s;strapped=back;offset=actual;return true;
}
void CWeapon::UpdateXForm()
{'''),
            (b'    dwXF_Frame = Device.dwFrame;',b'''    dwXF_Frame = Device.dwFrame;
    m_oxrmp_mount.store(0,std::memory_order_release); // any early stock exit withdraws the old mount'''),
            (b'    UpdatePosition(mRes);',b'''    UpdatePosition(mRes);
    // Observe precisely the stock transform that just executed. No second
    // g_WeaponBones/CalculateBones/UpdatePosition or planner mutation.
    if(Device.dwFrame&&E->g_Alive()&&E->ID()!=u16(-1)&&boneR>=0&&boneR<64&&boneL>=0&&boneL<64&&boneR!=boneL&&
       !fis_zero(D.square_magnitude())&&E->Visual()&&E->Visual()->dcast_PKinematics()==V)
    {
        const bool back=m_strapped_mode;
        Fmatrix check;check.mul(mRes,back?m_StrapOffset:m_Offset);
        const auto& actual=XFORM();
        if(check.i.similar(actual.i,EPS_S)&&check.j.similar(actual.j,EPS_S)&&check.k.similar(actual.k,EPS_S)&&check.c.similar(actual.c,EPS_S))
        {
            const u64 mark=(u64(Device.dwFrame)<<32)|(u64(E->ID())<<16)|(u64(1)<<14)|
                (u64(GetState()==eReload)<<13)|(u64(back)<<12)|(u64(boneL)<<6)|u64(boneR);
            m_oxrmp_mount_visual.store(E->Visual(),std::memory_order_release);
            m_oxrmp_mount.store(mark,std::memory_order_release);
        }
    }'''),
            (b'void CWeapon::net_Destroy()\n{',b'void CWeapon::net_Destroy()\n{\n    OXRMP_ClearWeaponMount();'),
            (b'void CWeapon::OnH_B_Independent(bool just_before_destroy)\n{',b'void CWeapon::OnH_B_Independent(bool just_before_destroy)\n{\n    OXRMP_ClearWeaponMount();'),
            (b'    m_zoom_params.m_bIsZoomModeNow = false;\n    UpdateXForm();',b'    m_zoom_params.m_bIsZoomModeNow = false;\n    UpdateXForm();\n    OXRMP_ClearWeaponMount();'),
            (b'void CWeapon::OnH_A_Chield()\n{',b'void CWeapon::OnH_A_Chield()\n{\n    OXRMP_ClearWeaponMount();'),
            (b'void CWeapon::OnH_B_Chield()\n{',b'void CWeapon::OnH_B_Chield()\n{\n    OXRMP_ClearWeaponMount();'),
            (b'void CWeapon::reload(LPCSTR section)\n{',b'void CWeapon::reload(LPCSTR section)\n{\n    OXRMP_ClearWeaponMount();')]),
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
    std::unique_ptr<oxrmp::managed_projectile_native::GuestFlightAdmission> OXRMP_StageProtectedFlight(const oxrmp::managed_projectile::GuestBirth&,const SBullet&,const oxrmp::lifetime::Mark&,const oxrmp::personal::Binding&,const oxrmp::observer_control::Lease&);
    bool OXRMP_StockTerminalMutantImpact(SBullet&,collide::rq_result&,const oxrmp::managed_projectile::GuestTargetProbe&,const Fvector&,const Fvector&,const collide::ray_defs&,SHit&);
    void OXRMP_ProtectedDynamicContact(ManagedFlight&,collide::rq_result&,const Fvector&,float,const collide::ray_defs&);
    bool OXRMP_CommitProtectedFlight(oxrmp::managed_projectile_native::GuestFlightAdmission&) noexcept;
    bool OXRMP_CancelProtectedFlight(oxrmp::managed_projectile_native::GuestFlightAdmission&) noexcept;
public:
    bool OXRMP_ManagedFlightPending() const noexcept {return m_oxrmp_flight.has_value();}
    bool OXRMP_ManagedFlightCheckpointClear() noexcept;
    bool OXRMP_ManagedFlightAttributionCurrent(const oxrmp::managed_guest_attribution::Source&) const noexcept;
    bool OXRMP_ProtectedFlightReady(const oxrmp::managed_projectile::GuestBirth&) const noexcept;
    bool OXRMP_ManagedFirstContact(const SBullet&, collide::rq_result&, Fvector&, Fvector&, float&, float&);
    void CommitEvents(); // @ the start of frame'''),(b'#include "WeaponAmmo.h"',b'#include "WeaponAmmo.h"\n#include "managed_projectile_stamp.hpp"\n#include "oxrmp/personal_profile.hpp"\n#include "oxrmp/observer_control.hpp"\n#include <memory>\n#include <optional>\nstruct SHit;\nnamespace oxrmp::managed_guest_attribution { struct Source; }\nnamespace oxrmp::managed_projectile_native { class MutantImpact; class GuestDischargeReceiver; class GuestFlightAdmission; }'),
            (b'    float m_fTracerLengthMin;',b'''    float m_fTracerLengthMin;
    // Separate actual native working set; never ordinary m_Bullets/Events.
    struct ManagedFlight {
        SBullet bullet;
        oxrmp::managed_projectile::GuestBirth source;
        oxrmp::lifetime::Mark tx;
        oxrmp::lifetime::Owner identity;
        // Real durable member and actual lease retained BEFORE the source
        // stock pop, not reconstructed from a numeric shooter ID later.
        oxrmp::personal::Binding member;
        oxrmp::observer_control::Lease lease;
        std::uint64_t serial{},contact_serial{};
        std::uint32_t frame{},world{},last_frame{};
        float age_ms{};
        bool active{},resolving{};
        ManagedFlight(const SBullet& b,const oxrmp::managed_projectile::GuestBirth& src,const oxrmp::lifetime::Mark& t,std::uint64_t s,std::uint32_t f,std::uint32_t w,
                      const oxrmp::personal::Binding& m,const oxrmp::observer_control::Lease& l)
            :bullet(b),source(src),tx(t),member(m),lease(l),serial(s),frame(f),world(w){}
    };
    std::optional<ManagedFlight> m_oxrmp_flight;
    void OXRMP_UpdateProtectedFlight();'''),
            (b'float& low, float& high, Fvector const& gravity, float const air_resistance);',b'float& low, float& high, Fvector const& gravity, float const air_resistance, ManagedFlight* flight=nullptr);'),
            (b'bool process_bullet(collide::rq_results& rq_storage, SBullet& bullet, float delta_time);',b'bool process_bullet(collide::rq_results& rq_storage, SBullet& bullet, float delta_time, ManagedFlight* flight=nullptr);'),
            (b'    u32 init_frame_num;',b'    oxrmp::managed_projectile::Birth oxrmp_birth{};\n    bool oxrmp_contact_used{};\n    u32 init_frame_num;'),
            # The actual stock SP constructor leaves these inactive fields
            # uninitialized; the reversible trial copy must be well-defined.
            (b'u32 change_rajectory_count;',b'u32 change_rajectory_count{};'),
            (b'float material_piercing;',b'float material_piercing{};'),
            (b'u32 m_dwID;',b'u32 m_dwID{};'),(b'float density;',b'float density{};'),(b'Fvector begin_density;',b'Fvector begin_density{};')]),
        form:patch(form,[(b'    const ElementVec& _GetElements() { return elements; }',b'''    const ElementVec& _GetElements() { return elements; }
private:
    u64 oxrmp_managed_birth{},oxrmp_managed_step{};
    u32 oxrmp_managed_frame{};
public:
    // Verified private owner-frame only. Stock caches world-space elements
    // by Device frame, potentially before the managed pose sync. AI sight
    // and projectile contact share this actual stock refresh once per solve.
    void OXRMP_RefreshManagedProjectile(u64 birth,u64 step,u32 frame) {
        if(!birth||!step||(oxrmp_managed_birth==birth&&oxrmp_managed_step==step&&oxrmp_managed_frame==frame))return;
        BuildTopLevel(); BuildState();
        oxrmp_managed_birth=birth;oxrmp_managed_step=step;oxrmp_managed_frame=frame;
    }''')]),
        src:patch(src,[(b'bool CBulletManager::trajectory_check_error(Fvector& previous_position,', b'''static std::uint64_t oxrmp_next_guest_discharge_serial() noexcept
{
    static std::atomic<std::uint64_t> next{1};auto serial=next.load(std::memory_order_relaxed);
    while(serial&&serial!=UINT64_MAX&&!next.compare_exchange_weak(serial,serial+1,std::memory_order_relaxed)){}
    return serial==UINT64_MAX?0:serial;
}
bool CBulletManager::OXRMP_ProtectedFlightReady(const oxrmp::managed_projectile::GuestBirth& source) const noexcept
{
    return !m_oxrmp_flight&&g_pGameLevel&&&Level().BulletManager()==this&&Device.dwFrame&&!Device.dwPrecacheFrame&&!Device.Paused()&&oxrmp::managed_projectile_native::guest_flight_world(source)&&std::isfinite(m_fGravityConst)&&m_fGravityConst>0.f&&std::isfinite(m_fAirResistanceK)&&m_fAirResistanceK>0.f;
}
std::unique_ptr<oxrmp::managed_projectile_native::GuestFlightAdmission> CBulletManager::OXRMP_StageProtectedFlight(const oxrmp::managed_projectile::GuestBirth& source,const SBullet& actual,const oxrmp::lifetime::Mark& tx,
        const oxrmp::personal::Binding& member,const oxrmp::observer_control::Lease& lease)
{
    namespace mp=oxrmp::managed_projectile_native;
#ifdef DEBUG
    if(m_thread_id!=std::this_thread::get_id())return {};
#endif
    const auto world=mp::guest_flight_world(source);
    if(!OXRMP_ProtectedFlightReady(source)||!world||Device.dwPrecacheFrame||!Device.dwFrame||!mp::guest_transaction_current(source,tx)||
       !lease.alive()||lease.session()!=source.epoch||lease.world()!=world||member.campaign()!=lease.offer().campaign||
       member.manifest()!=lease.offer().target.manifest||member.player()==member.campaign()||
       actual.parent_id!=source.actor_id||actual.weapon_id!=source.weapon_id||actual.flags.allow_sendhit||actual.flags.explosive||actual.flags.magnetic_beam||actual.oxrmp_birth.valid()||actual.hit_type!=ALife::eHitTypeFireWound||
       actual.init_frame_num!=Device.dwFrame||actual.life_time!=0.f||actual.fly_dist!=0.f||!_valid(actual.start_position)||!_valid(actual.start_velocity)||!_valid(actual.bullet_pos)||!_valid(actual.dir)||
       actual.bullet_pos.distance_to_sqr(actual.start_position)!=0.f||!fsimilar(actual.dir.square_magnitude(),1.f,EPS_L)||!Level().ObjectSpace.GetBoundingVolume().contains(actual.start_position)||
       !std::isfinite(actual.speed)||actual.speed<1.f||actual.speed!=actual.max_speed||!std::isfinite(actual.max_dist)||actual.max_dist<=0.f||
       !std::isfinite(actual.hit_param.power)||actual.hit_param.power<=0.f||!std::isfinite(actual.hit_param.impulse)||actual.hit_param.impulse<0.f||!std::isfinite(actual.armor_piercing)||actual.armor_piercing<0.f||
       actual.bullet_material_idx==UINT16_MAX||actual.bullet_material_idx>=GMLib.CountMaterial()||!GMLib.GetMaterialByIdx(actual.bullet_material_idx)||
       !std::isfinite(m_fGravityConst)||m_fGravityConst<=0.f||!std::isfinite(m_fAirResistanceK)||m_fAirResistanceK<=0.f)return {};
    const auto serial=oxrmp_next_guest_discharge_serial();if(!serial)return {};
    try{
        // Actual native SBullet admitted to distinct manager custody now,
        // but no simulation/render until real source stock settlement.
        m_oxrmp_flight.emplace(actual,source,tx,serial,Device.dwFrame,world,member,lease);
        auto& f=*m_oxrmp_flight;
        return std::unique_ptr<mp::GuestFlightAdmission>(new mp::GuestFlightAdmission(source,tx,f.identity.mark(),serial,f.frame,f.world));
    }catch(...){m_oxrmp_flight.reset();return {};}
}
bool CBulletManager::OXRMP_CommitProtectedFlight(oxrmp::managed_projectile_native::GuestFlightAdmission& a) noexcept
{
    namespace mp=oxrmp::managed_projectile_native;
    if(!m_oxrmp_flight||a.settled_)return false;auto& f=*m_oxrmp_flight;
    if(f.active||f.serial!=a.serial_||f.frame!=a.frame_||f.world!=a.world_||f.frame!=Device.dwFrame||!f.source.same(a.source_)||!f.tx.same(a.transaction_)||!f.identity.mark().same(a.flight_)||
       !mp::guest_transaction_current(f.source,f.tx)||mp::guest_flight_world(f.source)!=f.world||!f.lease.alive())return false;
    a.settled_=true;f.active=true;return true;
}
bool CBulletManager::OXRMP_CancelProtectedFlight(oxrmp::managed_projectile_native::GuestFlightAdmission& a) noexcept
{
    if(!m_oxrmp_flight||a.settled_)return false;const auto& f=*m_oxrmp_flight;
    if(f.active||f.serial!=a.serial_||f.frame!=a.frame_||f.world!=a.world_||!f.identity.mark().same(a.flight_))return false;
    if(f.tx.alive()&&!f.tx.same(a.transaction_))return false;
    a.settled_=true;m_oxrmp_flight.reset();return true;
}
bool CBulletManager::OXRMP_ManagedFlightCheckpointClear() noexcept
{
    if(!m_oxrmp_flight)return true;
    if(!m_oxrmp_flight->active||m_oxrmp_flight->resolving)return false;
    // No target transaction may be interrupted. A paused or retired paid
    // projectile can be discarded at a checkpoint before any next contact,
    // exactly like an original transient stock projectile.
    if(Device.Paused()||oxrmp::managed_projectile_native::guest_flight_world(m_oxrmp_flight->source)!=m_oxrmp_flight->world){m_oxrmp_flight.reset();return true;}
    return false;
}
void CBulletManager::OXRMP_UpdateProtectedFlight()
{
    namespace mp=oxrmp::managed_projectile_native;
    if(!m_oxrmp_flight)return;auto& f=*m_oxrmp_flight;
    if(!f.active){if(f.frame!=Device.dwFrame||!f.tx.alive())m_oxrmp_flight.reset();return;}
    if(f.resolving)return; // synchronous native contact owns this exact working set
    if(mp::guest_flight_world(f.source)!=f.world||!f.lease.alive()||Device.dwPrecacheFrame){m_oxrmp_flight.reset();return;}
    if(f.last_frame==Device.dwFrame)return;
    const float dt=float(Device.dwTimeDelta)*g_bullet_time_factor;
    if(!std::isfinite(dt)||dt<0.f||dt>250.f){m_oxrmp_flight.reset();return;}
    if(dt==0.f)return;
    f.last_frame=Device.dwFrame;f.age_ms+=dt;
    if(!std::isfinite(f.age_ms)||f.age_ms>4000.f){m_oxrmp_flight.reset();return;}
    collide::rq_results storage;
    if(!process_bullet(storage,f.bullet,dt,&f))m_oxrmp_flight.reset();
}
std::unique_ptr<oxrmp::managed_projectile_native::MutantImpact> CBulletManager::OXRMP_ManagedDischarge(const oxrmp::managed_projectile::GuestBirth& source,const SBullet& actual,const oxrmp::lifetime::Mark& tx)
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
    auto* body=dynamic_cast<CBaseMonster*>(smart_cast<CGameObject*>(hit.O));
    if(!body||!mp::mutant_species::ready(*body)||!body->g_Alive()||!body->in_solid_state()||body->ID()!=target->target||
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
    const auto serial=oxrmp_next_guest_discharge_serial();if(!serial)return {};
    return std::unique_ptr<mp::MutantImpact>(new mp::MutantImpact(*target,impact,serial,tx));
}

bool CBulletManager::OXRMP_ManagedFlightAttributionCurrent(const oxrmp::managed_guest_attribution::Source& source) const noexcept
{
    namespace mp=oxrmp::managed_projectile_native;
    using oxrmp::managed_guest_attribution::SourceDomain;
    if(!m_oxrmp_flight||source.domain!=SourceDomain::flight||!source.valid())return false;
    const auto& f=*m_oxrmp_flight;
    return f.active&&f.resolving&&f.contact_serial==source.serial&&source.serial>f.serial&&f.last_frame==Device.dwFrame&&
        f.identity.mark().same(source.transaction)&&f.lease.body_lifetime().same(source.lease)&&f.source.role.same(source.role)&&
        f.source.child.same(source.child)&&mp::guest_flight_world(f.source)==f.world&&mp::guest_flight_owner_current(f.source,f.member,f.lease);
}
bool CBulletManager::OXRMP_StockTerminalMutantImpact(SBullet& bullet,collide::rq_result& hit,const oxrmp::managed_projectile::GuestTargetProbe& target,
        const Fvector& point,const Fvector& direction,const collide::ray_defs& ray,SHit& actual)
{
    // Exactly the stock dynamic target material and bone-space conversion,
    // on the manager's actual current later native projectile, not a ray
    // from a packet or a newly constructed muzzle/target.
    auto* body=dynamic_cast<CBaseMonster*>(smart_cast<CGameObject*>(hit.O));
    if(!body||!oxrmp::managed_projectile_native::mutant_species::contact_ready(*body)||!body->g_Alive()||!body->in_solid_state()||body->ID()!=target.target||
       reinterpret_cast<std::uintptr_t>(static_cast<CGameObject*>(body))!=target.target_object||body->GetfHealth()!=target.health||
       hit.element!=target.bone||hit.range!=target.range||bullet.speed!=target.speed||!_valid(point)||!_valid(direction))return false;
    auto* rig=body->Visual()?body->Visual()->dcast_PKinematics():nullptr;
    if(!rig||target.bone>=rig->LL_BoneCount()||!rig->LL_GetBoneVisible(target.bone)||rig->LL_GetData(target.bone).game_mtl_idx!=target.material||
       target.material==UINT16_MAX||target.material>=GMLib.CountMaterial()||!GMLib.GetMaterialByIdx(target.material))return false;
    const auto invertible=[](const Fmatrix& m){Fvector cross;cross.crossproduct(m.i,m.j);const float det=cross.dotproduct(m.k);return _valid(m)&&std::isfinite(det)&&std::abs(det)>EPS_L;};
    const auto& world=body->XFORM();const auto& bone=rig->LL_GetBoneInstance(target.bone).mTransform;
    if(!invertible(world)||!invertible(bone))return false;
    Fmatrix inv_world,inv_bone;inv_world.invert(world);inv_bone.invert(bone);
    Fvector point_obj,point_bone;inv_world.transform_tiny(point_obj,point);inv_bone.transform_tiny(point_bone,point_obj);
    if(!_valid(point_bone))return false;
    bullet_test_callback_data data{};data.pBullet=&bullet;
    if(!test_callback(ray,hit.O,&data))return false; // exact ordinary mutant, never actor/stalker whine/probability
    const float ap=bullet.armor_piercing;SBullet_Hit stock_hit{};Fvector normal{};
    if(!ObjectHit(&stock_hit,&bullet,point,hit,target.material,normal))return false;
    if(bullet.speed!=0.f||bullet.flags.ricochet_was||!_valid(normal)||!std::isfinite(stock_hit.power)||stock_hit.power<=0.f||
       !std::isfinite(stock_hit.impulse)||stock_hit.impulse<0.f)return false;
    // Actual material contact, independently consumed by the sealed owner.
    // Callback-equipped living bodies can be observed without granting HP
    // mutation; the typed condition receiver still rechecks its strict gate.
    Fvector dir=direction;
    actual=SHit(stock_hit.power,dir,nullptr,target.bone,point_bone,stock_hit.impulse,bullet.hit_type,ap,bullet.flags.aim_bullet);
    return true;
}
void CBulletManager::OXRMP_ProtectedDynamicContact(ManagedFlight& flight,collide::rq_result& hit,const Fvector& point,float time,const collide::ray_defs& ray)
{
    namespace mp=oxrmp::managed_projectile_native;
    if(!m_oxrmp_flight||&*m_oxrmp_flight!=&flight||!flight.active||flight.resolving||flight.contact_serial||
       !flight.lease.alive()||mp::guest_flight_world(flight.source)!=flight.world||!mp::guest_flight_owner_current(flight.source,flight.member,flight.lease))return;
    const Fvector direction=flight.bullet.dir;const float speed=flight.bullet.speed;
    const auto target=mp::probe_guest_flight_contact(flight.source,flight.world,hit,point,direction,time,speed);
    if(!target||target->kind!=2)return;
    SHit actual;
    if(!OXRMP_StockTerminalMutantImpact(flight.bullet,hit,*target,point,direction,ray,actual))return;
    const auto again=mp::recheck_guest_flight_contact(*target,hit,point,direction,time,speed);
    if(!again||!again->same(*target)||mp::guest_flight_world(flight.source)!=flight.world)return;
    const auto serial=oxrmp_next_guest_discharge_serial();if(!serial||serial<=flight.serial)return;
    const auto mark=flight.identity.mark();
    try{
        auto impact=std::unique_ptr<mp::MutantImpact>(new mp::MutantImpact(*target,actual,serial,mark));
        mp::GuestFlightContact contact(std::move(impact),flight.member,flight.lease,mark,flight.serial);
        flight.contact_serial=serial;flight.resolving=true;
        // The sealed manager contact verifies the same paid flight in every
        // native ledger step. No source stock pop, duplicate round or retry.
        (void)mp::resolve_guest_flight_contact(contact);
    }catch(...){/* No effect unless the native receiver's guarded ledger committed. */}
    if(m_oxrmp_flight&&m_oxrmp_flight->identity.mark().same(mark))
    {m_oxrmp_flight->resolving=false;}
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

bool CBulletManager::trajectory_check_error(Fvector& previous_position,'''),(b'#include "Level_Bullet_Manager.h"',b'#include "Level_Bullet_Manager.h"\n#include "managed_projectile_hooks.hpp"\n#include "managed_mutant_impact.hpp"\n#include "managed_guest_flight.hpp"\n#include "managed_mutant_species_native.hpp"\n#include "xrMaterialSystem/GameMtlLib.h"\n#include <atomic>'),
            (b'    VERIFY(m_thread_id == std::this_thread::get_id());\n\n    VERIFY(u16(-1) != cartridge.bullet_material_idx);',b'''    VERIFY(m_thread_id == std::this_thread::get_id());

    // The closed private participant and child cannot enter the ordinary
    // stock bullet/GE_HIT pipeline. A dedicated source+target receipt is
    // required before admitting any actual managed discharge.
    if (oxrmp::managed_projectile_native::block_private_discharge(sender_id, sendersweapon_id)) return;
    VERIFY(u16(-1) != cartridge.bullet_material_idx);'''),
            (b'    bullet.flags.aim_bullet = AimBullet;',b'    bullet.flags.aim_bullet = AimBullet;\n    oxrmp::managed_projectile_native::born(bullet);'),
            (b'void CBulletManager::Clear()\n{',b'void CBulletManager::Clear()\n{\n    m_oxrmp_flight.reset();'),
            (b'    m_BulletsRendered = m_Bullets;',b'''    m_BulletsRendered = m_Bullets;
    if(m_oxrmp_flight&&m_oxrmp_flight->active&&oxrmp::managed_projectile_native::guest_flight_world(m_oxrmp_flight->source)==m_oxrmp_flight->world)
        m_BulletsRendered.push_back(m_oxrmp_flight->bullet); // stock renderer copy only
    OXRMP_UpdateProtectedFlight();'''),
            (b'float& low, float& high, Fvector const& gravity, float const air_resistance)\n{',b'float& low, float& high, Fvector const& gravity, float const air_resistance, ManagedFlight* flight)\n{'),
            (b'bool CBulletManager::process_bullet(collide::rq_results& storage, SBullet& bullet, float delta_time)',b'bool CBulletManager::process_bullet(collide::rq_results& storage, SBullet& bullet, float delta_time, ManagedFlight* flight)'),
            (b'trajectory_check_error(previous_position, storage, bullet, low, time, gravity, air_resistance)',b'trajectory_check_error(previous_position, storage, bullet, low, time, gravity, air_resistance,flight)'),
            (b'    if (g_mt_config.test(mtBullets))\n    {\n        Device.seqParallel.push_back(', b'''    if (g_mt_config.test(mtBullets) && !oxrmp::managed_projectile_native::synchronous_owner_frame())
    {
        Device.seqParallel.push_back('''),
            (trace,trace.replace(b'data;',b'data{};')),
            (query,b'''    bool result = false;
    if(flight)
    {
        namespace mp=oxrmp::managed_projectile_native;
        if(!m_oxrmp_flight||&*m_oxrmp_flight!=flight||&flight->bullet!=&bullet||!flight->active||
           mp::guest_flight_world(flight->source)!=flight->world||bullet.flags.allow_sendhit||bullet.parent_id!=flight->source.actor_id||bullet.weapon_id!=flight->source.weapon_id)
        {bullet.speed=0.f;return false;}
        // Actual native stock segment. Full unculled nearest contact, no
        // private actor/stalker test callback, no ordinary event pipeline.
        storage.r_clear();
        const bool found=Level().ObjectSpace.RayQuery(storage,RD,nullptr,nullptr,nullptr,nullptr);
        if(found&&storage.r_count())
        {
            auto hit=*storage.r_begin();
            if(hit.element<0||!std::isfinite(hit.range)||hit.range<=EPS_L||hit.range>RD.range)
            {bullet.speed=0.f;return false;}
            if(storage.r_count()>1){const auto& next=*(storage.r_begin()+1);if(!std::isfinite(next.range)||next.range<=hit.range+.001f){bullet.speed=0.f;return false;}}
            data.collide_position=Fvector().mad(bullet.bullet_pos,bullet.dir,hit.range);
            update_bullet(bullet,data,gravity,air_resistance);
            if(!std::isfinite(data.collide_time)||data.collide_time<=0.f||data.collide_time>data.high_time||!std::isfinite(bullet.speed)||bullet.speed<=0.f||!_valid(data.collide_position)||!_valid(bullet.dir))
            {bullet.speed=0.f;return false;}
            result=true;
            if(hit.O)
            {
                // Genuine later contact in the actual native stock segment.
                // The paid flight may authorize only the sealed closed
                // native target receiver; unsupported dynamic stops remain
                // physical contacts without an invented HP/death effect.
                // The native query has already returned and the nearest
                // result is copied. Retire the other borrowed pointers now,
                // before the exact terminal path may replace target physics.
                storage.r_clear();
                OXRMP_ProtectedDynamicContact(*flight,hit,data.collide_position,data.collide_time,RD);
                hit.O=nullptr;
                bullet.speed=0.f;
            }
            else
            {
                auto& space=Level().ObjectSpace;const auto* model=space.GetStaticModel();const auto* tris=space.GetStaticTris();const auto* verts=space.GetStaticVerts();
                if(!model||!tris||!verts||std::uint32_t(hit.element)>=model->get_tris_count()) {bullet.speed=0.f;return false;}
                const auto& tri=tris[hit.element];const u16 material=tri.material;
                if(tri.verts[0]>=model->get_verts_count()||tri.verts[1]>=model->get_verts_count()||tri.verts[2]>=model->get_verts_count()||
                   !_valid(verts[tri.verts[0]])||!_valid(verts[tri.verts[1]])||!_valid(verts[tri.verts[2]])||material==UINT16_MAX||material>=GMLib.CountMaterial()) {bullet.speed=0.f;return false;}
                Fvector e1,e2,cross;e1.sub(verts[tri.verts[1]],verts[tri.verts[0]]);e2.sub(verts[tri.verts[2]],verts[tri.verts[0]]);cross.crossproduct(e1,e2);
                auto* mtl=GMLib.GetMaterialByIdx(material);
                if(!_valid(cross)||cross.square_magnitude()<=EPS_L||!mtl||!std::isfinite(mtl->fShootFactor)||mtl->fShootFactor<0.f||!std::isfinite(mtl->fDensityFactor)||mtl->fDensityFactor<0.f||!std::isfinite(m_fCollisionEnergyMin)||m_fCollisionEnergyMin<0.f||!std::isfinite(m_fCollisionEnergyMax)||m_fCollisionEnergyMax<0.f)
                {bullet.speed=0.f;return false;}
                // Exact native RegisterEvent material path minus unsafe deferred event.
                SBullet visual=bullet;SBullet_Hit stock_hit{};Fvector normal{};
                if(!ObjectHit(&stock_hit,&bullet,data.collide_position,hit,material,normal)||!std::isfinite(bullet.speed)||bullet.speed<0.f||!_valid(normal)||normal.square_magnitude()<=EPS_L)
                {bullet.speed=0.f;return false;}
                if(!GEnv.isDedicatedServer&&GEnv.Render&&mp::guest_flight_world(flight->source)==flight->world)
                    FireShotmark(&visual,visual.dir,data.collide_position,hit,material,normal);
                // Keep actual post-ObjectHit continuation/ricochet state.
            }
        }
        else if(found||storage.r_count()){bullet.speed=0.f;return false;}
    }
    else
    {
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
        result = Level().ObjectSpace.RayQuery(storage, RD, CBulletManager::firetrace_callback, &data, CBulletManager::test_callback, NULL);
    }''')])
    }
