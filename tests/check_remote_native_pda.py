#!/usr/bin/env python3
"""Read-only original PDA layout/owner and installed resources oracle."""
from pathlib import Path
import hashlib,re,sys,zipfile,xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[1]; ENGINE=Path(sys.argv[1])
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    p=0
    for token in tokens:
        q=s.find(token,p);assert q>=0,token;p=q+len(token)
view=read('adapters/openxray16/observer_journal_display.hpp')
assert 'remote_native_pda::Frame pda_' in view,'original detached PDA UI is missing'
ordered(view,'open_key(int key)','GetBindedAction(key)==kACTIVE_JOBS','class View','remote_native_pda::Frame pda_', 'void clear()', 'pda_.clear()', 'void update(JournalPtr next)', 'if(paged_.visible())(void)pda_.prepare()', 'if(next==book_', 'float draw(', 'pda_.draw()', 'paged_.page(ru_,content_width,slots-', 'font->Out(content_left,y')
frame=read('adapters/openxray16/remote_native_pda.hpp')
ordered(frame,'XmlWitness pda_normal','XmlWitness pda_wide','XmlWitness pda_atlas','XmlWitness widescreen_atlas','class Frame final','parse_original','installed_atlas','InitWindow','InitStatic','GetChildNum()','frame_=Device.dwFrame','*frame_!=Device.dwFrame','root_->Update();root_->Draw()')
assert 'g_statHint' in frame and 'OnUIReset()override' in frame and 'Device.seqUIReset.Remove(this)' in frame
for forbidden in ('MapManager()', 'Actor()', 'CurrentGameUI()', 'submit_checkpoint_', 'AddMapLocation(', 'xr_new<CUIPdaWnd>'):
    assert forbidden not in frame,forbidden
for f in ('remote_checkpoint_scene_owner.inc','static_surface_native.inc'):
    s=read('adapters/openxray16/'+f)
    assert 'observer_journal_display::open_key(key)' in s and 'if(!was&&!observer_journal_display::open_key(key))return false;' in s
assert 'remote_native_pda.hpp' in read('tools/patch_openxray.py')
stock=(ENGINE/'src/xrGame/ui/UIPdaWnd.cpp').read_text(encoding='utf-8')
ordered(stock,'void CUIPdaWnd::Init()', 'uiXml.Load(CONFIG_PATH, UI_PATH, UI_PATH_DEFAULT, PDA_XML)', 'CUIXmlInit::InitWindow(uiXml, "main", 0, this)', 'UIHelper::CreateStatic(uiXml, "background_static", this)')
assert 'case kACTIVE_JOBS:' in (ENGINE/'src/xrGame/UIGameSP.cpp').read_text(encoding='utf-8')
if len(sys.argv)>2:
    with zipfile.ZipFile(sys.argv[2]) as z:
        for path,tag,ids in [('pda.xml','pda_normal',None),('pda_16.xml','pda_wide',None),('textures_descr/ui_actor_pda.xml','pda_atlas',('ui_inGame2_pda_texture',)),('textures_descr/ui_actor_menu.xml','widescreen_atlas',('ui_inGame2_widescreen_sidepanels_right','ui_inGame2_widescreen_sidepanels_left'))]:
            b=z.read('configs/ui/'+path);m=re.search(r'XmlWitness '+tag+r'\{[^\n]*?,(\d+),\s*"([a-f0-9]{64})"',frame)
            assert m and len(b)==int(m[1]) and hashlib.sha256(b).hexdigest()==m[2]
            e=ET.fromstring(b)
            if ids is None:
                bg=e.find('background_static');assert bg.findtext('texture')=='ui_inGame2_pda_texture';assert len(bg.findall('auto_static'))==(2 if tag=='pda_wide' else 0)
                assert e.find('noice_static') is not None and e.find('caption_static/text') is not None
            else:
                for name in ids:assert sum(1 for f in e for t in f if t.get('id')==name)==1
        print('PRIVATE_COP_PDA_LAYOUT_ORACLE_OK original 4:3/wide PDA frame and three exact atlas aliases')
pure=read('adapters/openxray16/observer_journal_view.hpp')
ordered(pure,'tracked_marker(', 'level!=', 'edition_header', 'row.selected', 'QuestPhase::active', 'native_quest_markers::selected')
assert 'position_?observer_journal_display::tracked_marker' in view
mini=read('adapters/openxray16/remote_native_minimap.hpp')
assert 'goal_.reset()' in mini and 'goal_=std::move(goal)' in mini and 'goal_->x_cm' in mini and 'goal_->z_cm' in mini and '0xffffd78b' in mini
assert 'journal_.tracked_target(campaign_level_id(live_offer_->target.adapter))' in read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
print('REMOTE_NATIVE_PDA_SOURCE_OK original local stock frame, actual PDA binding and verified host journal contained within screen; no stock GameUI or tasks')
