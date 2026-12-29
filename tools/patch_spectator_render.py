"""Source-built renderer capability for XRGame's explicit serverless spectator.
No change to the stock vtables or ordinary asynchronous rendering path.
"""
from patch_remote_authority import edit

def renderer_edits(engine):
    files={}
    def replace(name,replacements):
        p=engine/'src/Layers'/name
        data=p.read_bytes()
        for a,b in replacements:data=edit(data,a,b)
        files[p]=data
    replace('xrRender_R2/r2.cpp',[
        (b'CRender RImplementation;',b'''CRender RImplementation;
bool oxrmp_spectator_sync = false;
bool oxrmp_spectator_camera_allowed = true;
// Local XRGame-only, one-shot detached overlay callback. In particular do
// not enqueue any mesh in Calculate/Render_Last: Render can skip first reset
// frame after that graph exists. The real render_hud consumer invokes this.
using OXRMP_DetachedHudFn = void(*)(IRender*,u32);
static OXRMP_DetachedHudFn oxrmp_detached_hud = nullptr;
static u32 oxrmp_detached_hud_frame = 0;
static bool oxrmp_detached_hud_consumed = false;
// A local ABI-stable capability. Only the exact active renderer may be toggled.
extern "C" XR_EXPORT bool oxrmp_spectator_renderer_v1(IRender* expected, unsigned action)
{
    if (expected != &RImplementation || expected != GEnv.Render || action > 3)
        return false;
    if (action == 2 && oxrmp_detached_hud) return false; // exact local HUD scope must be inversed before releasing renderer
    if (action == 3)
    {
        if (!oxrmp_spectator_sync) return false;
        RImplementation.OXRMP_SpectatorDrain();
    }
    else if (action)
    {
        oxrmp_spectator_sync = action == 1;
        oxrmp_spectator_camera_allowed = true;
    }
    return true;
}
// Control observers install a map, but may need to wait for the first checked
// host BodyPose. Suspend automatic camera tasks until that pose exists.
extern "C" XR_EXPORT bool oxrmp_spectator_renderer_v2(IRender* expected, unsigned action)
{
    if (action <= 3)
    {
        if (!oxrmp_spectator_renderer_v1(expected, action)) return false;
        if (action == 1) oxrmp_spectator_camera_allowed = false;
        return true;
    }
    if (expected != &RImplementation || expected != GEnv.Render ||
        !oxrmp_spectator_sync || (action != 4 && action != 5))
        return false;
    oxrmp_spectator_camera_allowed = action == 5;
    return true;
}
extern "C" XR_EXPORT bool oxrmp_spectator_detached_hud_v1(IRender* expected,unsigned action,OXRMP_DetachedHudFn callback)
{
    if (expected != &RImplementation || expected != GEnv.Render || action > 2 || !callback)
        return false;
    if (!action) return true;
    if (!oxrmp_spectator_sync || !oxrmp_spectator_camera_allowed) return false;
    if (action == 1)
    {
        if (oxrmp_detached_hud) return false;
        oxrmp_detached_hud = callback;
        oxrmp_detached_hud_frame = Device.dwFrame;
        oxrmp_detached_hud_consumed = false;
        return true;
    }
    if (oxrmp_detached_hud != callback || oxrmp_detached_hud_frame != Device.dwFrame)
        return false;
    // XRGame joins actual renderer graph tasks first. If the real HUD pass
    // did run, all its native maps must also have consumed our references.
    if (oxrmp_detached_hud_consumed)
    {
        auto& graph = RImplementation.get_imm_context();
        if (!graph.mapHUD.empty() || !graph.mapHUDSorted.empty() || !graph.mapHUDEmissive.empty()) return false;
    }
    oxrmp_detached_hud = nullptr;
    oxrmp_detached_hud_consumed = false;
    return true;
}
void CRender::OXRMP_ConsumeDetachedHud(u32 context_id,bool main_pass)
{
    if (!main_pass || !oxrmp_spectator_sync || !oxrmp_spectator_camera_allowed || !oxrmp_detached_hud ||
        oxrmp_detached_hud_consumed || oxrmp_detached_hud_frame != Device.dwFrame) return;
    oxrmp_detached_hud_consumed = true;
    oxrmp_detached_hud(this,context_id);
}'''),
        (b'void CRender::OnCameraUpdated()',b'''void CRender::OXRMP_SpectatorDrain()
{
    // Calculate dispatches the render graph even if Render subsequently skips
    // its first frame after a device reset. Join all owners, as stock reset_begin.
    r_main.sync();
    r_sun.sync();
    r_sun_old.sync();
#if RENDER != R_R2
    r_rain.sync();
#endif
}

void CRender::OnCameraUpdated()'''),
        (b'void CRender::OnCameraUpdated()\n{',b'''void CRender::OnCameraUpdated()
{
    if (oxrmp_spectator_sync && !oxrmp_spectator_camera_allowed) return;'''),
        (b'''    ProcessHOMTask = &HOM.DispatchMTRender();
    if (Details)
        Details->DispatchMTCalc();''',b'''    ProcessHOMTask = &HOM.DispatchMTRender();
    if (oxrmp_spectator_sync)
    {
        // Device can skip DoRender (inactive, failed RenderBegin, reset).
        // Never let HOM outlive this frame or the serverless level resources.
        TaskScheduler->Wait(*ProcessHOMTask);
        ProcessHOMTask = nullptr;
    }
    if (Details)
    {
        Details->DispatchMTCalc();
        if (oxrmp_spectator_sync) Details->OXRMP_FinishCalc();
    }''')
    ])
    replace('xrRender_R2/r2.h',[
        (b'    void OnCameraUpdated() override;',b'    void OnCameraUpdated() override;\n    void OXRMP_SpectatorDrain();\n    void OXRMP_ConsumeDetachedHud(u32 context_id,bool main_pass);'),
        (b'extern CRender RImplementation;',b'''extern CRender RImplementation;
// One state per renderer DLL, declared in the owning namespace. Avoid block
// scope extern declarations: MSVC unity otherwise resolves global symbols.
extern bool oxrmp_spectator_sync;
extern bool oxrmp_spectator_camera_allowed;''')
    ])
    replace('xrRender_R2/r2_R_render.cpp',[
        (b'void CRender::Render()\n{',b'''void CRender::Render()
{
    if (oxrmp_spectator_sync && !oxrmp_spectator_camera_allowed) return;''')
    ])
    replace('xrRender_R2/r2_R_calculate.cpp',[
        (b'void CRender::Calculate()\n{',b'''void CRender::Calculate()
{
    if (oxrmp_spectator_sync && !oxrmp_spectator_camera_allowed) return;'''),
        (b'    TaskScheduler->Wait(*ProcessHOMTask);',b'''    if (!oxrmp_spectator_sync) TaskScheduler->Wait(*ProcessHOMTask);''')
    ])
    replace('xrRender/r__dsgraph_render.cpp',[
        (b'''    PIX_EVENT_CTX(cmd_list, dsgraph_render_hud);

    if (!mapHUD.empty())''',b'''    PIX_EVENT_CTX(cmd_list, dsgraph_render_hud);

#if RENDER != R_R1
    // Actual main HUD render consumer, AFTER CRender::Render early exits.
    // The local XRGame callback is never reachable from deferred Calculate.
    RImplementation.OXRMP_ConsumeDetachedHud(context_id,o.is_main_pass && o.phase == CRender::PHASE_NORMAL && o.pmask[0] && o.pmask[1]);
#endif
    if (!mapHUD.empty())''')
    ])
    replace('xrRender/DetailManager.h',[
        (b'    void DispatchMTCalc();',b'    void DispatchMTCalc();\n    void OXRMP_FinishCalc();')
    ])
    replace('xrRender/DetailManager.cpp',[
        (b'void CDetailManager::DispatchMTCalc()',b'''void CDetailManager::OXRMP_FinishCalc()
{
    if (m_calc_task)
    {
        TaskScheduler->Wait(*m_calc_task);
        m_calc_task = nullptr;
    }
}

void CDetailManager::DispatchMTCalc()''')
    ])
    return files


def idle_library_edits(engine,prior):
    # Compose after the ordinary spectator capability. The original source
    # renderer overlay remains independently usable and unchanged.
    files={}
    def replace(name,replacements):
        p=engine/'src/Layers'/name
        data=prior.get(p,p.read_bytes())
        for a,b in replacements:data=edit(data,a,b)
        files[p]=data
    replace('xrRender_R2/r2.cpp',[
        (b'#include "xrCore/PostProcess/PPInfo.hpp"',b'''#include "xrCore/PostProcess/PPInfo.hpp"
#include <cstddef>
#include <cstdint>
extern ENGINE_API bool g_bRendering;'''),
        (b'''    oxrmp_spectator_camera_allowed = action == 5;
    return true;
}''',b'''    oxrmp_spectator_camera_allowed = action == 5;
    return true;
}
// Separate versioned local resource query. No virtual ABI change and no
// resource creation/ordinary renderer mutation. An older renderer simply
// lacks this optional capability, even if it supports spectator v2.
extern "C" XR_EXPORT bool oxrmp_idle_particle_group_v1(IRender* expected, std::uint64_t fingerprint, char* output, std::size_t capacity)
{
    if (expected != &RImplementation || expected != GEnv.Render ||
        !oxrmp_spectator_sync || !oxrmp_spectator_camera_allowed || ::g_bRendering)
        return false;
    return RImplementation.PSLibrary.OXRMP_ResolveIdleGroup(fingerprint, output, capacity);
}
extern "C" XR_EXPORT bool oxrmp_burst_particle_group_v1(IRender* expected, std::uint64_t fingerprint, std::uint32_t duration, char* output, std::size_t capacity)
{
    if (expected != &RImplementation || expected != GEnv.Render ||
        !oxrmp_spectator_sync || !oxrmp_spectator_camera_allowed || ::g_bRendering ||
        !duration || duration > 5000)
        return false;
    return RImplementation.PSLibrary.OXRMP_ResolveIdleGroup(fingerprint, output, capacity, duration);
}
// Actual native host detector resource check; no spectator permission or
// network-selected asset. The caller independently proves the exact stock
// artefact and its locally installed reveal parameters.
extern "C" XR_EXPORT bool oxrmp_detector_particle_v1(IRender* expected,std::uint64_t fingerprint,char* output,std::size_t capacity)
{
    if (expected!=&RImplementation || expected!=GEnv.Render || ::g_bRendering) return false;
    return RImplementation.PSLibrary.OXRMP_ResolveDetectorParticle(fingerprint,output,capacity);
}''')
    ])
    replace('xrRender/PSLibrary.h',[
        (b'#include "Include/xrRender/particles_systems_library_interface.hpp"',b'''#include "Include/xrRender/particles_systems_library_interface.hpp"
#include <cstddef>
#include <cstdint>'''),
        (b'    PS::CPGDef* FindPGD(LPCSTR name);',b'''    PS::CPGDef* FindPGD(LPCSTR name);
    // Closed local query for detached guest idle rendering only. Resolves
    // actual dependencies before stock creation, with no stock path changes.
    bool OXRMP_ResolveIdleGroup(std::uint64_t fingerprint, char* output, std::size_t capacity, std::uint32_t duration = 0);
    bool OXRMP_ResolveDetectorParticle(std::uint64_t fingerprint,char* output,std::size_t capacity);''')
    ])
    replace('xrRender/PSLibrary.cpp',[
        (b'#include "ParticleGroup.h"',b'''#include "ParticleGroup.h"
#include <cmath>
#include <cstring>
#include <string_view>'''),
        # Raw bytes preserve C++ escaped separator literals in generated source.
        (b'void CPSLibrary::RenamePED(PS::CPEDef* src, LPCSTR new_name)',br'''namespace
{
std::uint64_t oxrmp_idle_fingerprint(std::string_view name)
{
    // Same exact byte domain as native_atmosphere::idle_asset, NOT a path
    // from the peer, normalized display name or arbitrary model lookup.
    if (name.empty() || name.size() > 160 || name.front() == '\\' ||
        name.back() == '\\' || name.find("\\\\") != std::string_view::npos)
        return 0;
    std::uint64_t hash = 14695981039346656037ull;
    for (unsigned char c : name)
    {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '\\'))
            return 0;
        hash ^= c;
        hash *= 1099511628211ull;
    }
    return hash;
}
} // namespace

bool CPSLibrary::OXRMP_ResolveIdleGroup(std::uint64_t fingerprint, char* output, std::size_t capacity, std::uint32_t duration)
{
    if (!output || !capacity) return false;
    output[0] = 0;
    if (!fingerprint || m_PGDs.empty() || m_PGDs.size() > 32768 ||
        m_PEDs.empty() || m_PEDs.size() > 32768)
        return false;

    // Prove the exact loaded group is unique, and the same sorted stock
    // library used by FindPGD/FindPED will resolve it at creation time.
    PS::CPGDef* chosen = nullptr;
    pcstr before = nullptr;
    for (auto* candidate : m_PGDs)
    {
        if (!candidate || !candidate->m_Name.c_str() || !candidate->m_Name.size()) return false;
        const auto* name = candidate->m_Name.c_str();
        if (before && xr_strcmp(before, name) > 0) return false;
        before = name;
        if (oxrmp_idle_fingerprint(name) != fingerprint) continue;
        if (chosen) return false;
        chosen = candidate;
    }
    if (!chosen || FindPGD(chosen->m_Name.c_str()) != chosen ||
        !std::isfinite(chosen->m_fTimeLimit) ||
        chosen->m_Effects.empty() || chosen->m_Effects.size() > 64 ||
        chosen->m_Name.size() >= capacity)
        return false;
    // Duration zero is strictly the original idle loop API. A finite event
    // must independently match the exact stock iFloor(time_limit*1000.f)
    // lifetime observed on its original auto-removing host particles.
    if (!duration) {if (chosen->m_fTimeLimit > 0.f) return false;}
    else if(duration==UINT32_MAX) {if(std::abs(chosen->m_fTimeLimit)>86400.f)return false;} // native non-auto-remove detector particles
    else {
        const float ms=chosen->m_fTimeLimit*1000.f;
        if(!std::isfinite(ms)||ms<1.f||ms>5000.f||std::uint32_t(ms)!=duration)return false;
    }

    before = nullptr;
    for (auto* candidate : m_PEDs)
    {
        if (!candidate || !candidate->Name() || !candidate->m_Name.size()) return false;
        if (before && xr_strcmp(before, candidate->Name()) > 0) return false;
        before = candidate->Name();
    }
    // CRender::model_CreateParticles first looks up a PED. Even a valid
    // group must not be masked by a same-named standalone effect.
    if (FindPED(chosen->m_Name.c_str())) return false;

    const auto exact_effect = [&](const shared_str& ref, bool free_child) -> bool
    {
        const auto* name = ref.c_str();
        if (!name || !oxrmp_idle_fingerprint(name)) return false;
        const auto it = FindPEDIt(name);
        if (it == m_PEDs.end() || xr_strcmp((*it)->Name(), name) != 0 ||
            (it != m_PEDs.begin() && xr_strcmp((*(it - 1))->Name(), name) == 0) ||
            (it + 1 != m_PEDs.end() && xr_strcmp((*(it + 1))->Name(), name) == 0))
            return false;
        auto& def = **it;
        if (def.m_MaxParticles <= 0 || def.m_MaxParticles > 8192 ||
            !def.m_Actions.pointer() || def.m_Actions.size() < sizeof(u32) ||
            def.m_Actions.size() > 1048576u)
            return false;
        // Bound the already loaded stock action list header; the renderer
        // still owns interpretation of its original effect program.
        u32 actions = 0;
        std::memcpy(&actions, def.m_Actions.pointer(), sizeof(actions));
        if (!actions || actions > 1024 || def.m_Actions.size() < sizeof(u32) * (1u + actions)) return false;
        const bool timed = def.m_Flags.is(PS::CPEDef::dfTimeLimit);
        if ((timed && (!std::isfinite(def.m_fTimeLimit) || def.m_fTimeLimit <= 0.f)) ||
            (free_child && !timed))
            return false; // stock StartFreeChild fatals on a looped emitter
        if (def.m_Flags.is_any(PS::CPEDef::dfFramed | PS::CPEDef::dfRandomFrame) &&
            (def.m_Frame.m_iFrameCount <= 0 || def.m_Frame.m_iFrameCount > 256 ||
             def.m_Frame.m_iFrameDimX <= 0 || !std::isfinite(def.m_Frame.m_fSpeed)))
            return false;
        return true;
    };
    using E = PS::CPGDef::SEffect;
    const u32 supported = E::flDefferedStop | E::flOnPlayChild | E::flEnabled |
        E::flOnPlayChildRewind | E::flOnBirthChild | E::flOnDeadChild;
    bool enabled = false;
    for (const auto* effect : chosen->m_Effects)
    {
        // Compile creates ALL primary emitters, even disabled ones. The
        // separate later birth/play/death callbacks may create children on
        // different visual frames. Validate every flagged dependency now.
        if (!effect || (effect->m_Flags.get() & ~supported) ||
            !std::isfinite(effect->m_Time0) || !std::isfinite(effect->m_Time1) ||
            effect->m_Time0 < 0.f || effect->m_Time0 > 86400.f || std::abs(effect->m_Time1) > 86400.f ||
            !exact_effect(effect->m_EffectName, false))
            return false;
        if (effect->m_Flags.is(E::flOnPlayChild) && !exact_effect(effect->m_OnPlayChildName, false)) return false;
        if (effect->m_Flags.is(E::flOnBirthChild) && !exact_effect(effect->m_OnBirthChildName, true)) return false;
        if (effect->m_Flags.is(E::flOnDeadChild) && !exact_effect(effect->m_OnDeadChildName, true)) return false;
        if (effect->m_Flags.is(E::flOnPlayChildRewind) && !effect->m_Flags.is(E::flOnPlayChild)) return false;
        enabled = enabled || effect->m_Flags.is(E::flEnabled);
    }
    if (!enabled) return false;
    std::memcpy(output, chosen->m_Name.c_str(), chosen->m_Name.size() + 1);
    return true;
}

bool CPSLibrary::OXRMP_ResolveDetectorParticle(std::uint64_t fingerprint,char* output,std::size_t capacity)
{
    if(!output||!capacity)return false;
    output[0]=0;
    if(!fingerprint||m_PEDs.empty()||m_PEDs.size()>32768)return false;
    PS::CPEDef* chosen=nullptr;pcstr previous=nullptr;
    for(auto* candidate:m_PEDs){
        if(!candidate||!candidate->Name()||!candidate->m_Name.size())return false;
        const auto* name=candidate->Name();
        if(previous&&xr_strcmp(previous,name)>0)return false;previous=name;
        if(oxrmp_idle_fingerprint(name)!=fingerprint)continue;
        if(chosen)return false;chosen=candidate;
    }
    // Same exact stock lookup preference: standalone PED before group.
    // Group dependencies take the existing fully checked native path.
    if(!chosen)return OXRMP_ResolveIdleGroup(fingerprint,output,capacity,UINT32_MAX);
    const auto* name=chosen->Name();
    if(FindPED(name)!=chosen||chosen->m_Name.size()>=capacity||chosen->m_MaxParticles<=0||
       chosen->m_MaxParticles>8192||!chosen->m_Actions.pointer()||chosen->m_Actions.size()<sizeof(u32)||
       chosen->m_Actions.size()>1048576u)return false;
    u32 actions=0;std::memcpy(&actions,chosen->m_Actions.pointer(),sizeof(actions));
    if(!actions||actions>1024||chosen->m_Actions.size()<sizeof(u32)*(1u+actions))return false;
    if(chosen->m_Flags.is(PS::CPEDef::dfTimeLimit)&&(!std::isfinite(chosen->m_fTimeLimit)||chosen->m_fTimeLimit<=0.f||chosen->m_fTimeLimit>86400.f))return false;
    if(chosen->m_Flags.is_any(PS::CPEDef::dfFramed|PS::CPEDef::dfRandomFrame)&&
       (chosen->m_Frame.m_iFrameCount<=0||chosen->m_Frame.m_iFrameCount>256||chosen->m_Frame.m_iFrameDimX<=0||
        !std::isfinite(chosen->m_Frame.m_fSpeed)))return false;
    std::memcpy(output,name,chosen->m_Name.size()+1);return true;
}

void CPSLibrary::RenamePED(PS::CPEDef* src, LPCSTR new_name)''')
    ])
    return files
