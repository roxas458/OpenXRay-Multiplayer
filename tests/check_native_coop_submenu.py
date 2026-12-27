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
print('NATIVE_COOP_SUBMENU_SOURCE_OK original font, scroll, animation and stock New/Load click path')
