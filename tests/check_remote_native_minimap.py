#!/usr/bin/env python3
"""Source and optional original-resource oracle for a detached stock minimap."""
from pathlib import Path
import hashlib,re,sys,zipfile,xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[1]
ENGINE=Path(sys.argv[1])
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    p=0
    for token in tokens:
        q=s.find(token,p);assert q>=0,token;p=q+len(token)
patch=read('tools/patch_coop_markers.py')
assert 'OXRMP_DetachedGuestPresentation' in patch,'missing explicit detached read-only native map role'
assert 'if(!OXRMP_DetachedGuestPresentation())' in patch
hud=read('adapters/openxray16/remote_native_minimap.hpp')
ordered(hud,'XmlWitness zone_layout','XmlWitness radar_atlas','XmlWitness point_atlas','map_config(', 'sub_level_map','level_map','FS.exist', 'class Minimap final', 'parse_original', 'installed_atlas', 'InitStatic', 'OXRMP_SetDetachedGuestPresentation', 'Initialize(', 'BoundRect()', 'SetWndSize', 'bool prepare(', 'SetActivePoint', 'SetHeading', 'frame_=Device.dwFrame','bool draw(', '*frame_!=Device.dwFrame','root_->Update();root_->Draw()','ConvertRealToLocal')
assert 'g_statHint' in hud and 'Device.seqUIReset.Remove(this)' in hud and 'map_->Locked()' in hud
for dangerous in ('MapManager()', 'Actor()', 'CurrentGameUI()', 'submit_checkpoint_', 'AddMapLocation('):assert dangerous not in hud,dangerous
assert 'map_->BoundRect().in(planar.x,planar.y)' in hud and 'map_->BoundRect().in(real.x,real.y)' in hud
assert 'managed_party_radar::legend' in hud and 'GetBaseTextureResolution(texture_size)' in hud
assert 'row.world' in hud and 'native_guest_actor::valid(clock)' in hud
radar=read('adapters/openxray16/managed_party_radar_display.hpp')
assert 'std::optional<std::array<std::int32_t,3>> world' in radar and 'actor.cm});' in radar and 'row.cm});' in radar
scene=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(scene,'remote_native_minimap::Minimap minimap_', 'party_radar_=managed_party_radar::capture_checkpoint', 'checkpoint_native_game_view(exact->grant.scope)', 'minimap_.prepare(', 'void OnFrame()override','minimap_.disarm()', 'void OnRender()override','scope_mask_.draw','minimap_.draw(')
assert scene.count('minimap_.clear()')>=2 and '!minimap_drawn' in scene
assert 'remote_native_minimap.hpp' in read('adapters/openxray16/static_surface_native.inc') and 'remote_native_minimap.hpp' in read('tools/patch_openxray.py')
original=(ENGINE/'src/xrGame/ui/UIMap.cpp').read_text(encoding='utf-8')
ordered(original,'void CUICustomMap::Update()', 'if (!Locked())','UpdateSpots();', 'void CUIMiniMap::UpdateSpots()', 'Level().MapManager().Locations()', 'void CUIMiniMap::Draw()')
if len(sys.argv)>2:
    with zipfile.ZipFile(sys.argv[2]) as z:
        for path,tag,ids in [('zone_map.xml','zone_layout',None),('textures_descr/ui_actor_hint_wnd.xml','radar_atlas',('ui_inGame2_Radar_main_window','ui_inGame2_Radar_compass')),('textures_descr/ui_common.xml','point_atlas',('ui_minimap_point',))]:
            b=z.read('configs/ui/'+path);m=re.search(r'XmlWitness '+tag+r'\{[^\n]*?,(\d+),\s*"([a-f0-9]{64})"',hud)
            assert m and len(b)==int(m[1]) and hashlib.sha256(b).hexdigest()==m[2]
            e=ET.fromstring(b)
            if ids is None:
                x=e.find('minimap');assert x is not None
                for name in ('background','clock_wnd','compass','center','level_frame'): assert x.find(name) is not None
            else:
                for name in ids:assert sum(1 for f in e for t in f if t.get('id')==name)==1
        print('PRIVATE_COP_MINIMAP_RESOURCE_OK original circle, compass, center and clock; no retail bytes copied')
print('REMOTE_NATIVE_MINIMAP_SOURCE_OK detached locked original game map and exact signed party positions, optional verified main-map resources, fallback radar and frame lifecycle')
