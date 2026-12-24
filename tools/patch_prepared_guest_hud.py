"""Optional matched-kit PREPARED offline HUD gate. No live guest UI.
The ordinary HUD/Level sources are unchanged except other standard patches.
"""
def change(data, old, new, label):
    nl=b'\r\n' if b'\r\n' in data else b'\n'
    old=old.encode().replace(b'\n',nl);new=new.encode().replace(b'\n',nl)
    if data.count(old)!=1:
        raise SystemExit('Unexpected prepared HUD role context: '+label)
    return data.replace(old,new,1)

def header_edits(engine, prior):
    root=engine/'src/xrGame';level=root/'Level.h';hud=root/'HUDManager.h'
    if hud not in prior or level in prior:
        raise SystemExit('Prepared HUD gate requires standard HUD header patch and original Level header')
    l=change(level.read_bytes(),'    CGameTaskManager& GameTaskManager() const { return *m_game_task_manager; }','''    CGameTaskManager& GameTaskManager() const { return *m_game_task_manager; }
    bool OXRMP_PreparedGuestFrontend() const noexcept;''','actual immutable manager role query')
    h=change(prior[hud],'class CUIGameCustom;','class CUIGameCustom;\nnamespace oxrmp::guest_task { struct PreparedFrontendTag; }','explicit role tag declaration')
    h=change(h,'    bool b_online{};','    bool b_online{};\n    const bool m_oxrmp_prepared_guest_frontend=false;','immutable per-HUD role')
    h=change(h,'    CHUDManager();','    CHUDManager();\n    explicit CHUDManager(oxrmp::guest_task::PreparedFrontendTag);','prepared HUD resource constructor')
    h=change(h,'    CUIGameCustom* GetGameUI() { return pUIGame; }','''    bool OXRMP_KeepPreparedGuestOffline() const noexcept;
    CUIGameCustom* GetGameUI() { return OXRMP_KeepPreparedGuestOffline() ? nullptr : pUIGame; }''','do not expose stale stock UI on prepared Level')
    return {level:l,hud:h}

def level(data):
    # The task manager has already been created. Derive and retain the role
    # once, at actual HUD resource construction; do not read a potentially
    # retiring g_pGameLevel/manager from later render or teardown callbacks.
    return change(data,'    pHUD = xr_new<CHUDManager>();',
        "    if (OXRMP_PreparedGuestFrontend())\n        pHUD = xr_new<CHUDManager>(oxrmp::guest_task::PreparedFrontendTag{});\n    else\n        pHUD = xr_new<CHUDManager>();",'construct HUD role from actual inert task manager')

def source(data):
    data=change(data,'#include "HUDManager.h"','#include "HUDManager.h"\n#include "prepared_guest_hud_policy.hpp"\n#include "prepared_guest_task_role.hpp"\n#include <cstdlib>','prepared HUD policy and tag')
    anchor='extern CUIGameCustom* CurrentGameUI() { return HUD().GetGameUI(); }'
    data=change(data,anchor,'''bool CHUDManager::OXRMP_KeepPreparedGuestOffline() const noexcept
{
    const auto decision=oxrmp::guest_hud::decide(m_oxrmp_prepared_guest_frontend,b_online,pUIGame!=nullptr);
    if (decision==oxrmp::guest_hud::Decision::refused) std::abort();
    return decision==oxrmp::guest_hud::Decision::keep_offline;
}

'''+anchor,'one immutable role, stale UI fails closed')
    ctor='CHUDManager::CHUDManager() : m_pHUDTarget(xr_new<CHUDTarget>()) {}'
    data=change(data,ctor,ctor+"\nCHUDManager::CHUDManager(oxrmp::guest_task::PreparedFrontendTag)\n    : m_pHUDTarget(xr_new<CHUDTarget>()),m_oxrmp_prepared_guest_frontend(true) {}",'prepared HUD target but no Game/PDA/UI')
    def guard(signature,result='return;'):
        nonlocal data
        old=signature+'\n{'
        data=change(data,old,old+'\n    if (OXRMP_KeepPreparedGuestOffline()) '+result,signature)
    # Prepared has no Game/UI/actor install. Prevent any stock creation,
    # reset, registration, detach or frame/draw through this role, not just
    # the usual null pointer and b_online checks. Teardown invokes the same
    # guard before the stock dtor can touch pUIGame; no role conversion here.
    for signature in ('void CHUDManager::Load()','void CHUDManager::OnConnected()',
        'void CHUDManager::OnDisconnected()','void CHUDManager::OnUIReset()',
        'void CHUDManager::OnFrame()','void CHUDManager::Render_First(u32 context_id)',
        'void CHUDManager::Render_Last(u32 context_id)','void CHUDManager::RenderUI()',
        'void CHUDManager::RenderActiveItemUI()'):
        guard(signature)
    guard('bool CHUDManager::RenderActiveItemUIQuery()','return false;')
    return data
