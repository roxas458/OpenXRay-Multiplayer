#!/usr/bin/env python3
"""Original detached stock inventory layout and actually-painted gift selection oracle."""
from pathlib import Path
import hashlib,re,sys,zipfile,xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[1]
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
 p=0
 for token in tokens:
  q=s.find(token,p);assert q>=0,token;p=q+len(token)
bag=read('adapters/openxray16/remote_private_bag_display.hpp')
assert 'remote_inventory_grid::Frame stock_' in bag,'original native inventory backdrop/stock grid missing'
ordered(bag,'void mouse(int key)','painted_current()','painted_.item_at','painted_.edition','painted_.serial','painted_.target_at','remote_native_gift::selectable_for','intent_=remote_native_gift::Choice')
ordered(bag,'void draw(CGameFont* font)','painted_.clear()','stock_.draw()','draw_stock_grid','painted_.stamp')
assert 'painted_.clear()' in bag[bag.index('void suspend()'):bag.index('void update_targets(')]
frame=read('adapters/openxray16/remote_inventory_grid.hpp')
ordered(frame,'Witness stock_normal','Witness stock_wide','Witness stock_atlas','class Frame final','correct_file_name','parse','installed_atlas','dragdrop_bag','frame_=Device.dwFrame','*frame_!=Device.dwFrame')
assert 'StartPrimitive(l.cols*l.rows*6' in frame and 'p.x*.25f' in frame and 'fog_of_war' in frame and 'ui_grid' in frame
assert 'cells_.reset()' in frame and 'std::optional<ui_shader>' in frame
assert 'OnUIReset()override' in frame and 'Device.seqUIReset.Remove(this)' in frame
for forbidden in ('CUIActorMenu(', 'CInventoryItem(', 'F_entity_Create(', 'submit_checkpoint_'):
 assert forbidden not in frame
pack=read('core/include/oxrmp/inventory_cell_pack.hpp')
ordered(pack,'if(!w||!h||w>7||h>14)','if(p>=64)','if(occupied[(y+r)*7+x+c])free=false','if(!free)continue','occupied[(y+r)*7+x+c]=true','return Cell{p,x,y,w,h}')
assert 'CHECK(grid.pages()==3)' in read('tests/pending_inventory_actions.cpp')
assert "'remote_inventory_grid.hpp'" in read('tools/patch_openxray.py')
engine=Path(sys.argv[1]);stock=(engine/'src/xrGame/ui/UIDragDropListEx.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'CUICellContainer::CUICellContainer','hShader->create("hud" DELIMITER "fog_of_war", "ui" DELIMITER "ui_grid")','case 0: uv.set(0.00f, 0.0f)','void CUICellContainer::Draw()','constexpr auto tx = 0.25f','GEnv.UIRender->StartPrimitive','GEnv.UIRender->SetShader(*hShader)','GEnv.UIRender->FlushPrimitive()')
if len(sys.argv)>2:
 with zipfile.ZipFile(sys.argv[2]) as z:
  for p,tag in [('actor_menu.xml','stock_normal'),('actor_menu_16.xml','stock_wide'),('textures_descr/ui_actor_menu.xml','stock_atlas')]:
   b=z.read('configs/ui/'+p);m=re.search(r'Witness '+tag+r'\{[^\n]*?,(\d+),\s*"([a-f0-9]{64})"',frame);assert m and len(b)==int(m[1]) and hashlib.sha256(b).hexdigest()==m[2]
   if 'actor_menu_16' in p or p=='actor_menu.xml':
    s=re.sub(r'<!--.*?-->','',b.decode('cp1251'),flags=re.S)
    e=ET.fromstring(s);node=e.find('dragdrop_bag');assert node is not None and (node.get('rows_num'),node.get('cols_num'))==('14','7')
    assert e.find('main/auto_static/texture').text=='ui_inGame2_inventory_back' and e.find('left_background/texture').text=='ui_inGame2_left_side'
  print('PRIVATE_COP_ACTOR_MENU_ORACLE_OK exact original normal/wide inventory UI witnesses, no retail resources copied')
print('REMOTE_NATIVE_INVENTORY_GRID_SOURCE_OK stock frame, exact owner edition and serial, painted cells and painted target options')
