#!/usr/bin/env python3
"""Original detached quick-slot HUD source, exact original resource and signed own counts."""
from pathlib import Path
import sys,zipfile,hashlib,re,xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[1]
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
 p=0
 for t in tokens:
  q=s.find(t,p);assert q>=0,t;p=q+len(t)
scene=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
assert 'remote_native_quick_hud::QuickHud quick_hud_' in scene,'stock quick slot HUD missing'
ordered(scene,'checkpoint_native_inventory_hud_view(*own)','quick_hud_.prepare(*status)','quick_hud_.clear()','quick_hud_.disarm()','quick_hud_.draw(movement_allowed())')
frame=read('adapters/openxray16/remote_native_quick_hud.hpp')
ordered(frame,'XmlWitness counter_atlas','count_alias','frame_aliases','class QuickHud final','parse_original','installed_atlas','InitStatic','quick_slot','counter','GetChildNum()','checkpoint_counts','actual.inventory_known','g_quick_use_slots','native_quick_use::section','icon_rect','frame_=Device.dwFrame','*frame_!=Device.dwFrame','root_->Update();root_->Draw()')
assert 'OnUIReset()override' in frame and 'Device.seqUIReset.Remove(this)' in frame
assert 'CUIActorMenu(' not in frame and 'inventory().Eat' not in frame and 'Actor()' not in frame
assert "'remote_native_quick_hud.hpp'" in read('tools/patch_openxray.py')
stock=(Path(sys.argv[1])/'src/xrGame/ui/UIMainIngameWnd.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'quick_slot%d','UIHelper::CreateStatic','\\":counter' if False else '":counter"','quick_slot%d_text','void CUIMainIngameWnd::UpdateQuickSlots','g_quick_use_slots[i]','dwfGetSameItemCount','SetTextureRect')
if len(sys.argv)>2:
 with zipfile.ZipFile(sys.argv[2]) as z:
  for p in ('maingame.xml','maingame_16.xml'):
   data=z.read('configs/ui/'+p);s=re.sub(r'<!--.*?-->','',data.decode('cp1251'),flags=re.S);root=ET.fromstring(s)
   for i in range(4):
    node=root.find(f'quick_slot{i}');assert node is not None and node.findtext('counter/texture')=='ui_item_count_back' and node.findtext('auto_frameline/texture')=='ui_inGame2_Patroni_HUD_active_items_icon';assert root.findtext(f'quick_slot{i}_text/text')==f'quick_use_str_{i+1}'
  raw=z.read('configs/ui/textures_descr/ui_ingame2_common.xml');assert len(raw)==15805 and hashlib.sha256(raw).hexdigest()=='01870234bcff1f024ec4eb2649f5d42330d739cca98248dcdb338f8ebc39c32b'
print('REMOTE_NATIVE_QUICK_HUD_SOURCE_OK original local quick slots, solved signed own counts, bounded original UI resources, no stock game UI')
