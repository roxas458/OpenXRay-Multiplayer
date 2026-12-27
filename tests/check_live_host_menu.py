#!/usr/bin/env python3
"""Real original host menu continues the actual native Level owner, not stale ACKs."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(r/'tools'))
from patch_coop_menu import menu_edits
from patch_dialogue import dialogue_edits
engine=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
def ordered(s,*tokens):
    n=0
    for t in tokens:n=s.index(t,n)+len(t)
edits=menu_edits(engine)
root=engine/'src/xrGame'
cpp=edits[root/'MainMenu.cpp'].decode()
head=edits[root/'MainMenu.h'].decode()
assert 'bool m_oxrmp_live_host_menu = false;' in head
activate=cpp[cpp.index('void CMainMenu::Activate('):cpp.index('bool CMainMenu::ReloadUI()')]
ordered(activate,'m_Flags.test(flActive) == bActivate','m_oxrmp_live_host_menu = false','shared_host_pause_disabled()','shared_host_menu_begin()','if (!m_oxrmp_live_host_menu)','return;','IsGameTypeSingle() && !m_oxrmp_live_host_menu','Device.Pause(TRUE, FALSE, TRUE','ReloadUI()','shared_host_menu_end()','if (b_is_single)','Device.Pause(TRUE, TRUE, FALSE','if (b_is_single)','Device.seqFrame.Remove(g_pGameLevel)','Device.seqRender.Remove(g_pGameLevel)','Device.seqRender.Add(this, 4)','if (b_is_single)','Device.seqFrame.Add(g_pGameLevel)','Device.seqRender.Add(g_pGameLevel)','shared_host_menu_end()')
ss=cpp[cpp.index('void CMainMenu::Screenshot('):cpp.index('void CMainMenu::RegisterPPDraw(')]
ordered(ss,'flGameSaveScreenshot','if (!m_oxrmp_live_host_menu) Device.seqFrame.Add(g_pGameLevel)','Device.seqRender.Add(g_pGameLevel)')
frame=cpp[cpp.index('void CMainMenu::OnFrame('):cpp.index('void CMainMenu::Screenshot(')]
ordered(frame,'flNeedChangeCapture','IR_Capture()','CDialogHolder::OnFrame()','SM_FOR_GAMESAVE','if (!m_oxrmp_live_host_menu) Device.seqFrame.Remove(g_pGameLevel)','Device.seqRender.Remove(g_pGameLevel)')
stock=dialogue_edits(engine)[root/'Level_input.cpp'].decode()
ordered(stock,'if (_curr == kPAUSE)','shared_host_pause_disabled()','Device.Pause(!Device.Paused()')
assert 'shared_host_menu_running() || oxrmp::dialogue_input::keys().held(key)' in stock
assert 'shared_host_menu_running() || oxrmp::runtime::journal_open()' in stock
native=(r/'adapters/openxray16/runtime_impl.hpp').read_text()
ordered(native,'struct LiveHostMenu','bool shared_host_pause_disabled()','menu_host_package_requested()','!dropin_local::opt_in()','native::is_host()','native_guest_host_runtime::remote_manual_load_required()','bool shared_host_menu_begin()','Device.Paused()','Level().CurrentControlEntity()!=g_actor','native::companion_authority()','private_route_native::scene_serial(&Level())','host_live_package_proof()','both->package.base.epoch!=authority.session','g_actor->StopAnyMove()','live_host_menu={history,authority.session,authority.world}','bool shared_host_menu_running()','Device.Paused()','IsMainMenuActive()','authority.open()','authority.session==live_host_menu.epoch','authority.world==live_host_menu.world','void shared_host_menu_end()')
ordered(native,'const bool prepared=!Device.Paused()','IsMainMenuActive()||shared_host_menu_running()','visit_native_owner','prepare_authenticated','remote_pending::native_owner().update')
assert 'if(retiring||!scene)shared_host_menu_end()' in native
pending=(r/'adapters/openxray16/remote_native_pending_body.hpp').read_text()
assert pending.count('g_pGamePersistent->IsMainMenuActive()&&!runtime::shared_host_menu_running()')==2
motion=(r/'adapters/openxray16/native_guest_motion_actor.inc').read_text()
assert '(!g_pGamePersistent->IsMainMenuActive()||runtime::shared_host_menu_running())' in motion
# Existing source proof still owns all actual role and motion decisions.
assert 'guest_story::live(s)' in motion and 'native::companion_authority()' in pending
assert 'checkpoint_native_pending_control_current' in pending
assert 'checkpoint_native_pending_feedback_current' in (r/'adapters/openxray16/remote_native_registry_owner.hpp').read_text()
print('LIVE_HOST_MENU_SOURCE_OK actual source-specific unpaused registered Level frame; balanced screenshot and stock menu lifecycle, current native role proofs maintained')
