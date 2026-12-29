#!/usr/bin/env python3
"""Source and optional original-resource oracle for a read-only native guest HUD."""
from pathlib import Path
import hashlib,re,sys,zipfile,xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[1]
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    p=0
    for token in tokens:
        q=s.find(token,p)
        assert q>=0,token
        p=q+len(token)
endpoint=read('net/src/checkpoint_native_inventory_endpoint.inc')
assert 'Endpoint::checkpoint_native_inventory_hud_view' in endpoint,'missing independent fresh guest HUD receipt'
view=endpoint.split('Endpoint::checkpoint_native_inventory_hud_view',1)[1].split('Endpoint::',1)[0]
ordered(view,'owner.same(owner)','checkpoint_native_guest_receipt()', 'checkpoint_inventory_guest_ack(now)', 'inv.received_at', 'milliseconds(1500)', 'nr::follows', 'inv.reply->ack.solved.role', 'na::valid(value)', 'value.metabolism')
assert 'inv.pending->intent->ordinal' in view and 'value.weapon.known' in view
hud=read('adapters/openxray16/remote_native_vital_hud.hpp')
ordered(hud,'XmlWitness normal_hud','XmlWitness wide_hud','XmlWitness atlas_hud','parse_original','installed_atlas','InitWindow','InitStatic','InitProgressBar','ForceSetProgressPos','frame_=Device.dwFrame','*frame_!=Device.dwFrame','root_->Update();root_->Draw()')
assert 'managed_wound::value(value.metabolism->power_bits)' in hud and 'value.weapon.rounds' in hud
assert 'hp>1000' in hud and 'value.weapon.present&&value.weapon.hand' in hud
assert 'xr_new<CUIStatic>()' not in hud and 'auto* item=sprites[i]' in hud and 'ammo->GetFont()!=UI().Font().pFontGraffiti32Russian' in hud
assert hud.count('!g_statHint')>=2 and hud.count('!GEnv.UI||')>=2, 'stock CUIStatic::DrawText/OnFocusLost requires the live original hint owner'
assert 'OnUIReset()override' in hud and 'Device.seqUIReset.Remove(this)' in hud
for dangerous in ('Actor()', 'CurrentGameUI()', 'SetHealth(', 'SetPower(', 'submit_checkpoint_'):
    assert dangerous not in hud,dangerous
scene=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(scene,'VitalHud vital_hud_', 'persistent_.verified_health(now)', 'checkpoint_native_inventory_hud_view(*own)', 'vital_hud_.prepare(', 'void OnFrame()override','vital_hud_.disarm()', 'void OnRender()override','scope_mask_.draw','vital_hud_.draw(')
assert scene.count('vital_hud_.clear()')>=2
assert 'remote_native_vital_hud.hpp' in read('adapters/openxray16/static_surface_native.inc') and 'remote_native_vital_hud.hpp' in read('tools/patch_openxray.py')
if len(sys.argv)>1:
    with zipfile.ZipFile(sys.argv[1]) as z:
        for path,tag in [('maingame.xml','normal_hud'),('maingame_16.xml','wide_hud'),('textures_descr/ui_actor_hint_wnd.xml','atlas_hud')]:
            b=z.read('configs/ui/'+path);m=re.search(r'XmlWitness '+tag+r'\{[^\n]*?,(\d+),\s*"([a-f0-9]{64})"',hud)
            assert m and len(b)==int(m[1]) and hashlib.sha256(b).hexdigest()==m[2]
            e=ET.fromstring(b)
            if 'maingame' in path:
                h=e.find('hud_states');assert h is not None
                for bar in ('progress_bar_health','progress_bar_stamina'):
                    p=h.find(bar);assert p.get('min')=='0' and p.get('max')=='100' and p.get('horz')=='1'
                    assert p.find('progress/texture').text in ('ui_inGame2_Patroni_HUD_red_bar','ui_inGame2_Patroni_HUD_blue_bar')
                assert h.find('back/texture').text=='ui_inGame2_Patroni_HUD_main_window' and h.find('static_cur_ammo/text') is not None
            else:
                for name in ('ui_inGame2_Patroni_HUD_main_window','ui_inGame2_Patroni_HUD_red_bar','ui_inGame2_Patroni_HUD_blue_bar'):
                    assert sum(1 for f in e if f.get('name')==r'ui\ui_actor_hint_wnd' for t in f if t.get('id')==name)==1
        print('PRIVATE_COP_VITAL_HUD_WITNESSES_OK original mounted normal/wide layout and three atlas aliases; no resources copied')
print('REMOTE_NATIVE_VITAL_HUD_SOURCE_OK current authoritative guest health, fresh signed own stamina/ammo, original UI only, lifecycle and frame gates')
