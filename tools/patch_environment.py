"""Render-only host environment. Both hooks live in shipped xrGame, not xrEngine."""
def environment_edits(engine):
    root=engine/"src/xrGame"
    def change(path,ops):
        data=path.read_bytes();nl=b"\r\n" if b"\r\n" in data else b"\n"
        for before,after in ops:
            old=before.encode().replace(b"\n",nl)
            if data.count(old)!=1: raise ValueError(f"{path}: unknown weather hook {before!r}")
            data=data.replace(old,after.encode().replace(b"\n",nl),1)
        return data
    renderer=root/"GamePersistent.cpp";clock=root/"ui/UIInventoryUtilities.cpp"
    return {renderer:change(renderer,[
        ('#include "game_sv_single.h"','#include "game_sv_single.h"\n#include "party_rollback_hooks.hpp"\n#include "ordinary_load.hpp"'),
        ('    if (E == eQuickLoad)\n    {','''    if (E == eQuickLoad)
    {
        const bool party_event=oxrmp::party_rollback::tagged(P2);
        if (party_event && !oxrmp::party_rollback::authorize(reinterpret_cast<const char*>(P1),P2))
        {
            pstr rejected=reinterpret_cast<pstr>(P1); xr_free(rejected); return;
        }
        if (!party_event)
        {
            oxrmp::party_rollback::manual_load_requested(reinterpret_cast<const char*>(P1));
            oxrmp::native::ordinary_load_begin();
        }'''),
        ('        game->restart_simulator(saved_name);','        game->restart_simulator(saved_name);\n        if (party_event) oxrmp::party_rollback::event_ended(P2);\n        else oxrmp::party_rollback::manual_load_event_ended();'),
        ('#include "GamePersistent.h"', '#include "GamePersistent.h"\n#include "environment_render.hpp"'),
        ("    inherited::OnFrame();", """    {
        oxrmp::environment_render::Frame shared_sky(g_pGameLevel && g_pGameLevel->bReady &&
            !GEnv.isDedicatedServer && GameID() == eGameIDSingle && (!Device.Paused() || Device.dwPrecacheFrame) ? &Environment() : nullptr,
            g_pGameLevel ? g_pGameLevel->name().c_str() : nullptr);
        inherited::OnFrame();
    }"""),
        ("CGamePersistent::~CGamePersistent()\n{", "CGamePersistent::~CGamePersistent()\n{\n    oxrmp::environment_render::release();")]),
        clock:change(clock,[
        ('#include "UIInventoryUtilities.h"','#include "UIInventoryUtilities.h"\n#include "environment_view.hpp"'),
        ("return GetTimeAsString(Level().GetGameTime(), timePrec, timeSeparator, full_mode);",
         "return GetTimeAsString(oxrmp::environment_view::display_clock(Level().GetGameTime()), timePrec, timeSeparator, full_mode);")])}

def idle_particle_edits(engine,prior):
    """Read back the actual stock particle play birth and applied parent; no new gameplay calls."""
    root=engine/"src/xrGame"
    def change(path,ops):
        data=prior.get(path,path.read_bytes());nl=b"\r\n" if b"\r\n" in data else b"\n"
        for before,after in ops:
            old=before.encode().replace(b"\n",nl)
            if data.count(old)!=1: raise ValueError(f"{path}: unknown idle particle witness {before!r}")
            data=data.replace(old,after.encode().replace(b"\n",nl),1)
        return data
    ph=root/'ParticlesObject.h';pc=root/'ParticlesObject.cpp';zh=root/'CustomZone.h';zc=root/'CustomZone.cpp'
    return {
        ph:change(ph,[('    u32 dwLastTime;','''    u32 dwLastTime;
    Fmatrix m_oxrmp_parent;
    bool m_oxrmp_parent_exact=false;
    u64 m_oxrmp_play_birth=0;'''),
            ('    const shared_str Name();','''    const shared_str Name();
    bool OXRMP_ObservedIdle(shared_str& asset,Fmatrix& parent,u64& birth);
    bool OXRMP_ObservedBurst(shared_str& asset,Fmatrix& parent,u64& birth,u32& duration);''')]),
        pc:change(pc,[('#include "ParticlesObject.h"','#include "ParticlesObject.h"\n#include "xrCore/FMesh.hpp"\n#include <atomic>'),
            ('    if (bHudMode)\n        V->SetHudMode(bHudMode);\n\n    V->Play();\n    dwLastTime = Device.dwTimeGlobal - 33ul;\n    mt_dt = 0;\n    PerformAllTheWork(0);\n    m_bStopping = false;','''    if (bHudMode)\n        V->SetHudMode(bHudMode);\n\n    V->Play();
    dwLastTime = Device.dwTimeGlobal - 33ul;
    mt_dt = 0;
    PerformAllTheWork(0);
    m_bStopping = false;
    // Observe the actual completed stock play; never manufacture one from
    // the zone phase, config name, or a peer timestamp.
    static std::atomic<u64> births{0};
    auto old=births.load(std::memory_order_relaxed);
    while(old!=u64(-1)&&!births.compare_exchange_weak(old,old+1,std::memory_order_relaxed)){}
    m_oxrmp_play_birth=old==u64(-1)?0:old+1;'''),
            ('void CParticlesObject::play_at_pos(const Fvector& pos, BOOL xform)\n{','''void CParticlesObject::play_at_pos(const Fvector& pos, BOOL xform)
{
    m_oxrmp_parent_exact=false;m_oxrmp_play_birth=0;'''),
            ('void CParticlesObject::SetXFORM(const Fmatrix& m)\n{','''void CParticlesObject::SetXFORM(const Fmatrix& m)
{
    m_oxrmp_parent_exact=false;'''),
            ('    V->UpdateParent(m, vel, FALSE);\n    UpdateSpatial();','''    V->UpdateParent(m, vel, FALSE);
    // Exact previously applied world-space parent. Nonzero inherited
    // velocity is outside this stationary-group presentation subset.
    m_oxrmp_parent=m;
    m_oxrmp_parent_exact=vel.x==0.f&&vel.y==0.f&&vel.z==0.f;
    UpdateSpatial();'''),
            ('bool CParticlesObject::IsPlaying()\n{','''bool CParticlesObject::OXRMP_ObservedIdle(shared_str& asset,Fmatrix& parent,u64& birth)
{
    if(GEnv.isDedicatedServer||m_bDead||m_bStopping||mt_dt||m_bAutoRemove||!m_bLooped||
       !m_oxrmp_parent_exact||!m_oxrmp_play_birth||!spatial.node_ptr||
       !renderable.visual||renderable.visual->getType()!=MT_PARTICLE_GROUP||renderable.invisible||renderable.hud||!IsPlaying())return false;
    // The guest uses the stock world-space FALSE parent mode. Do not
    // project a resource whose independent render transform was altered.
    const auto& m=renderable.xform;
    if(m.i.x!=1.f||m.i.y!=0.f||m.i.z!=0.f||m.j.x!=0.f||m.j.y!=1.f||m.j.z!=0.f||
       m.k.x!=0.f||m.k.y!=0.f||m.k.z!=1.f||m.c.x!=0.f||m.c.y!=0.f||m.c.z!=0.f)return false;
    auto* visual=smart_cast<IParticleCustom*>(renderable.visual);
    if(!visual||visual->GetHudMode())return false;
    asset=Name();if(!asset.size())return false;
    parent=m_oxrmp_parent;birth=m_oxrmp_play_birth;return true;
}

bool CParticlesObject::OXRMP_ObservedBurst(shared_str& asset,Fmatrix& parent,u64& birth,u32& duration)
{
    // One finite stock auto-remove group, immediately after its real Play.
    // No borrowed particle pointer is retained by the zone.
    if(GEnv.isDedicatedServer||m_bDead||m_bStopping||mt_dt||!m_bAutoRemove||m_bLooped||
       m_iLifeTime<=0||m_iLifeTime>5000||!m_oxrmp_parent_exact||!m_oxrmp_play_birth||
       !renderable.visual||renderable.visual->getType()!=MT_PARTICLE_GROUP||renderable.invisible||renderable.hud||!IsPlaying())return false;
    const auto& m=renderable.xform;
    if(m.i.x!=1.f||m.i.y!=0.f||m.i.z!=0.f||m.j.x!=0.f||m.j.y!=1.f||m.j.z!=0.f||
       m.k.x!=0.f||m.k.y!=0.f||m.k.z!=1.f||m.c.x!=0.f||m.c.y!=0.f||m.c.z!=0.f)return false;
    auto* visual=smart_cast<IParticleCustom*>(renderable.visual);
    if(!visual||visual->GetHudMode())return false;
    asset=Name();if(!asset.size())return false;
    parent=m_oxrmp_parent;birth=m_oxrmp_play_birth;duration=u32(m_iLifeTime);return true;
}

bool CParticlesObject::IsPlaying()
{''')]),
        zh:change(zh,[('    CParticlesObject* m_pIdleParticles;','''    CParticlesObject* m_pIdleParticles;
    struct OXRMP_BurstRecord {shared_str asset;Fmatrix parent;u64 birth{},at_ms{};u32 duration{};};
    OXRMP_BurstRecord m_oxrmp_bursts[4]{};
    unsigned m_oxrmp_burst_cursor{};
    void OXRMP_CaptureBurst(CParticlesObject& particle,const shared_str& configured);'''),
            ('    IC ALife::EHitType GetHitType() { return m_eHitTypeBlowout; }','''    IC ALife::EHitType GetHitType() { return m_eHitTypeBlowout; }
    bool OXRMP_ObservedIdleParticle(shared_str& asset,Fmatrix& parent,u64& birth);
    bool OXRMP_ObservedBurst(unsigned slot,shared_str& asset,Fmatrix& parent,u64& birth,u32& duration,u32& age);''')]),
        zc:change(zc,[('#include "ParticlesObject.h"','#include "ParticlesObject.h"\n#include <chrono>'),
            ('bool CCustomZone::net_Spawn(CSE_Abstract* DC)\n{','''bool CCustomZone::net_Spawn(CSE_Abstract* DC)
{
    for(auto& row:m_oxrmp_bursts)row={};
    m_oxrmp_burst_cursor=0;'''),
            ('void CCustomZone::net_Destroy()\n{','''void CCustomZone::net_Destroy()
{
    for(auto& row:m_oxrmp_bursts)row={};
    m_oxrmp_burst_cursor=0;'''),
            ('    pParticles = CParticlesObject::Create(m_sBlowoutParticles.c_str(), TRUE);\n    pParticles->UpdateParent(XFORM(), zero_vel);\n    pParticles->Play(false);','''    pParticles = CParticlesObject::Create(m_sBlowoutParticles.c_str(), TRUE);
    pParticles->UpdateParent(XFORM(), zero_vel);
    pParticles->Play(false);
    OXRMP_CaptureBurst(*pParticles,m_sBlowoutParticles);'''),
            ('        pParticles = CParticlesObject::Create(m_sAccumParticles.c_str(), TRUE);\n        pParticles->UpdateParent(XFORM(), zero_vel);\n        pParticles->Play(false);','''        pParticles = CParticlesObject::Create(m_sAccumParticles.c_str(), TRUE);
        pParticles->UpdateParent(XFORM(), zero_vel);
        pParticles->Play(false);
        OXRMP_CaptureBurst(*pParticles,m_sAccumParticles);'''),
            ('        pParticles = CParticlesObject::Create(m_sAwakingParticles.c_str(), TRUE);\n        pParticles->UpdateParent(XFORM(), zero_vel);\n        pParticles->Play(false);','''        pParticles = CParticlesObject::Create(m_sAwakingParticles.c_str(), TRUE);
        pParticles->UpdateParent(XFORM(), zero_vel);
        pParticles->Play(false);
        OXRMP_CaptureBurst(*pParticles,m_sAwakingParticles);'''),
            ('void CCustomZone::PlayIdleParticles(bool bIdleLight)\n{','''namespace
{
u64 oxrmp_burst_now_ms()
{
    const auto t=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    return t>0?u64(t):0;
}
}
void CCustomZone::OXRMP_CaptureBurst(CParticlesObject& particle,const shared_str& configured)
{
    if(!Local()||!is_spawned()||!getReady()||getDestroy()||H_Parent()||!IsEnabled())return;
    OXRMP_BurstRecord row;
    if(!particle.OXRMP_ObservedBurst(row.asset,row.parent,row.birth,row.duration)||row.asset!=configured)return;
    row.at_ms=oxrmp_burst_now_ms();if(!row.at_ms)return;
    m_oxrmp_bursts[m_oxrmp_burst_cursor]=row;
    m_oxrmp_burst_cursor=(m_oxrmp_burst_cursor+1u)%4u;
}
bool CCustomZone::OXRMP_ObservedBurst(unsigned slot,shared_str& asset,Fmatrix& parent,u64& birth,u32& duration,u32& age)
{
    if(slot>=4||!Local()||!is_spawned()||!getReady()||getDestroy()||H_Parent()||!IsEnabled()||Device.Paused())return false;
    const auto& row=m_oxrmp_bursts[slot];const auto now=oxrmp_burst_now_ms();
    if(!row.birth||!row.at_ms||now<row.at_ms||now-row.at_ms>=row.duration)return false;
    asset=row.asset;parent=row.parent;birth=row.birth;duration=row.duration;age=u32(now-row.at_ms);return true;
}
bool CCustomZone::OXRMP_ObservedIdleParticle(shared_str& asset,Fmatrix& parent,u64& birth)
{
    // Do not infer visibility from eZoneStateIdle, detector range or a
    // configured effect. This is the actual stock idle resource only.
    return IsEnabled()&&m_pIdleParticles&&m_sIdleParticles.size()&&
        m_pIdleParticles->OXRMP_ObservedIdle(asset,parent,birth)&&asset==m_sIdleParticles;
}

void CCustomZone::PlayIdleParticles(bool bIdleLight)
{''')])
    }
