#!/usr/bin/env python3
"""Source oracle for read-only native PDA map (no executable/game needed)."""
from pathlib import Path
import hashlib, re, sys, zipfile, xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[1]; ENGINE=Path(sys.argv[1])
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    p=0
    for token in tokens:
        q=s.find(token,p);assert q>=0,token;p=q+len(token)
view=read('adapters/openxray16/observer_journal_display.hpp')
assert 'remote_native_pda_map::Map map_' in view,'original detached native PDA map is missing'
assert 'map_.prepare(level,body,rows,book_,position_?markers_:native_quest_markers::View{},level_id' in view
assert 'map_.draw(' in view and 'pda_.draw()' in view and 'map_.key(key)' in view
source=read('adapters/openxray16/remote_native_pda_map.hpp')
ordered(source,'XmlWitness tasks_normal','XmlWitness tasks_wide','class Map final','parse_original','installed_atlas','map->Initialize','map->SetLocked(true)','ConvertRealToLocal','frame_=Device.dwFrame','*frame_!=Device.dwFrame','root_->Update();root_->Draw()')
assert 'native_quest_markers::edition(*markers,book)' in source
assert 'markers->level==level_id' in source and 'marker->source' not in source
assert 'rows.size()>3' in source and 'row.world' in source
assert 'map_->Heading()' in source and 'map_->Locked()' in source
assert 'FS.m_Flags.test(CLocatorAPI::flNeedRescan)' in source
assert 'map_->WorkingArea()' in source and 'map_->BoundRect()' in source
assert 'Device.seqUIReset.Remove(this)' in source
for forbidden in ('MapManager()', 'Actor()', 'CurrentGameUI()', 'submit_checkpoint_', 'AddMapLocation(', 'xr_new<CUIPdaWnd>', 'xr_new<CUIMapWnd>'):
    assert forbidden not in source,forbidden
owner=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(owner,'persistent_.publish_scene_rows(*rows)','managed_party_radar::capture_checkpoint','const auto game=source_.socket->checkpoint_native_game_view(exact->grant.scope)','game->sequence==exact->grant.scope.game_sequence','journal_.prepare_native_map(')
assert 'journal_.disarm_native_map()' in owner
frame=read('adapters/openxray16/remote_native_pda.hpp')
assert 'clock_wnd' in frame and 'clock.game_ms' in frame and 'native_guest_actor::valid(clock)' in frame
assert 'remote_native_pda_map.hpp' in read('tools/patch_openxray.py')
stock=(ENGINE/'src/xrGame/ui/UIMap.cpp').read_text(encoding='utf-8')
ordered(stock,'bool CUICustomMap::Init_internal','if (!Heading())','tmp.x *= UI().get_current_kx();','InitBoundRectAndTexture')
ordered(stock,'void CUICustomMap::Update()','if (!Locked())','UpdateSpots()','void CUICustomMap::Draw()','UI().PushScissor(WorkingArea())')
ordered(stock,'Fvector2 CUICustomMap::ConvertRealToLocal(','if (!Heading())','bound_rect.x1 /= UI().get_current_kx()','res = ConvertRealToLocalNoTransform','res.x *= UI().get_current_kx()')
if len(sys.argv)>2:
    with zipfile.ZipFile(sys.argv[2]) as z:
        for path,tag,wide in [('pda_tasks.xml','tasks_normal',False),('pda_tasks_16.xml','tasks_wide',True)]:
            b=z.read('configs/ui/'+path);m=re.search(r'XmlWitness '+tag+r'\{[^\n]*?,(\d+),\s*"([a-f0-9]{64})"',source)
            assert m and len(b)==int(m[1]) and hashlib.sha256(b).hexdigest()==m[2]
            e=ET.fromstring(b);a=e.find('map_wnd/main_wnd');w=e.find('map_wnd/level_frame')
            assert a is not None and w is not None and float(w.get('width'))>=700 and float(w.get('height'))>=500
            outer=ET.fromstring(z.read('configs/ui/'+('pda_16.xml' if wide else 'pda.xml'))).find('background_static')
            left=float(a.get('x'))+float(w.get('x'))+float(outer.get('x'));top=float(a.get('y'))+float(w.get('y'))
            assert left>=0 and top>=100 and left+float(w.get('width'))<=1024 and top+float(w.get('height'))<=768
        atlas=ET.fromstring(z.read('configs/ui/textures_descr/ui_common.xml'))
        for ident in ['ui_icons_newPDA_man','ui_mmap_quest']:
            assert sum(1 for f in atlas for t in f if f.get('name')=='ui\\ui_common' and t.get('id')==ident)==1
        print('PRIVATE_COP_PDA_MAP_ORACLE_OK original task-pane viewport and local stock actor/quest atlas')
print('REMOTE_NATIVE_PDA_MAP_SOURCE_OK native locked map, fresh signed own/party/quest dots, local-only navigation and stock clock')
