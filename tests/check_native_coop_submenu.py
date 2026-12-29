#!/usr/bin/env python3
"""Check exact pinned stock menu projection; never run Windows game/build."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(r/'tools'))
from patch_coop_menu import menu_edits
engine=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
edits=menu_edits(engine)
h=engine/'src/xrGame/ui/UIMMShniaga.h'
assert h in edits,'native submenu must own an independent stock scroll-list lifetime'
cpp=edits[engine/'src/xrGame/ui/UIMMShniaga.cpp'].decode()
head=edits[h].decode()
assert 'epi_none,\n        epi_cooperative' in head
assert 'delete_data(m_buttons_cooperative)' in cpp
assert 'coop_row' in cpp and 'btn_new_game' in cpp
for row in ('oxrmp_create','oxrmp_join','oxrmp_continue','oxrmp_settings','oxrmp_back'):
    assert row in cpp,row
assert 'm_view->AddWindow(m_buttons_cooperative' in cpp
assert 'ShowCooperative();' in cpp and 'm_sound->music_Play();' in cpp
assert 'OXRMPShowStockLoad' in cpp and 'btn_load' in cpp
# Verify stock music and animation are not replaced; ordinary list unchanged.
stock=(engine/'src/xrGame/ui/UIMMShniaga.cpp').read_text()
for statement in ('m_sound->Init(xml_doc, "menu_sound");','m_sound->music_Play();',
 'm_anims[0] = UIHelper::CreateStatic(xml_doc, _path, m_shniaga, false);'):
    assert cpp.count(statement)==stock.count(statement)==1
dialog=(r/'adapters/openxray16/coop_menu.hpp').read_text()
assert 'Entry::create' in dialog and 'Entry::join' in dialog and 'Entry::continue_campaign' in dialog
assert 'Entry::settings' in dialog and 'finish_host_route' in dialog
assert 'menu_session::native_menu_host_requested()' in dialog

# Cold Create/Continue stage the title selection before entering an original
# stock picker. Back via the stock button, keyboard or gamepad cancels only
# that unconsumed selection; it must not arm a future unrelated New/Load.
assert 'menu_session::select_cold_host(next)' in dialog
assert 'if (m_page == epi_new_game && !g_pGameLevel)' in cpp
assert 'if (f && m_page == epi_main && !g_pGameLevel)' in cpp
assert cpp.count('oxrmp::menu_session::cancel_cold_host_selection();') >= 3
assert 'ShowMain();' in cpp.split('case kUI_BACK:',1)[1].split('break;',1)[0]
assert 'btn_new_back' in cpp
session=(r/'adapters/openxray16/menu_session.inc').read_text()
cancel=session.split('void cancel_cold_host_selection()',1)[1].split('\n}',1)[0]
assert 'selected=cold_previous' in cancel and 'explicitly_selected=cold_previous_explicit' in cancel
assert 'native_create_pending=false;native_continue_pending=false' in cancel and 'native::stop' not in cancel
assert 'guest_load_quarantine=cold_previous_quarantine' in cancel
for which in ("create", "continue"):
    take=session.split("bool take_native_"+which+"_entry()",1)[1].split('\n}',1)[0]
    assert 'if(requested)cold_staged=false;' in take
print('NATIVE_COOP_SUBMENU_SOURCE_OK original menu, stock New/Load and cancelled title intent')
# Saved settings are a form draft only. Persist them under the real local
# app-data root and never resume, start, authorize or change a role by reading.
assert 'menu_preferences::read' in dialog and 'menu_preferences::save' in dialog, 'Co-op settings currently vanish on engine restart'
assert 'oxrmp_menu_preferences.txt' in dialog
pref=(r/'adapters/openxray16/menu_preferences.hpp').read_text(encoding='utf-8')
assert 'parse_checkpoint_draft' in pref and 'menu_session::parse(' in pref
assert 'std::filesystem' in pref and 'create_directory(stage)' in pref and 'fs::rename(temp,path)' in pref
for prohibited in ('menu_session::select', 'native::start', 'remote_flow_', 'remote_invite_', 'std::getenv', 'checkpoint_guest_ipv4', 'checkpoint_host_ipv4'):
    assert prohibited not in pref,prohibited
print('COOP_MENU_DRAFT_SOURCE_OK local saved draft, no admission or credential persistence')
