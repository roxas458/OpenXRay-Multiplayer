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
# Original HUD brief is derived only from a fresh personal receipt. Do not
# draw a reserve of zero for an alternate not represented by this receipt.
ordered(hud,'void update_brief(', 'reserve_[0]->Show(false)', 'if(!weapon.present||!weapon.hand)return',
        'recipe::ammo(', 'recipe::installed_modes(', 'reserve_[list->fmj_index]', 'weapon.reserve', 'mode_->Show(true)',
        'bag::icon_rect(ammo)', 'GetBaseTextureResolution(size)', 'icon_->SetTextureRect(*crop)', 'UI().get_current_kx()', 'icon_->Show(true)')
for k in ('static_fmj_ammo','static_ap_ammo','static_fire_mode','static_wpn_icon','!value.weapon.known','update_brief(value.weapon)'):
    assert k in hud,k
ordered(hud,'void update_survival(', 'value.radiation_bits', 'fis_zero(radiation,EPS)', 'radiation<.35f','radiation<.7f','value.satiety_bits','satiety>=*critical','ratio>.5f','ratio>0.f','ratio>-.5f')
for k in ('indicator_starvation','indicator_radiation','update_survival(*value.metabolism)','LALib.FindItem','LA_CYCLIC|LA_ONLYALPHA|LA_TEXTURECOLOR','InitTexture(name,false)','surface_live('):
    assert k in hud,k
if len(sys.argv)>1:
    with zipfile.ZipFile(sys.argv[1]) as z:
        for path,tag in [('maingame.xml','normal_hud'),('maingame_16.xml','wide_hud'),('textures_descr/ui_actor_hint_wnd.xml','atlas_hud')]:
            b=z.read('configs/ui/'+path);m=re.search(r'XmlWitness '+tag+r'\{[^\n]*?,(\d+),\s*"([a-f0-9]{64})"',hud)
            assert m and len(b)==int(m[1]) and hashlib.sha256(b).hexdigest()==m[2]
            e=ET.fromstring(b)
            if 'maingame' in path:
                h=e.find('hud_states');assert h is not None
                assert all(h.get(k)==v for k,v in (('x','0'),('y','0'),('width','1024'),('height','768')))
                assert all(e.find(k) is not None for k in ('indicator_radiation','indicator_starvation'))
                for name,font in (('static_fmj_ammo','graffiti19'),('static_ap_ammo','graffiti19'),('static_fire_mode','letterica16')):
                    assert h.find(name+'/text').get('font')==font
                assert h.find('static_wpn_icon') is not None
                for bar in ('progress_bar_health','progress_bar_stamina'):
                    p=h.find(bar);assert p.get('min')=='0' and p.get('max')=='100' and p.get('horz')=='1'
                    assert p.find('progress/texture').text in ('ui_inGame2_Patroni_HUD_red_bar','ui_inGame2_Patroni_HUD_blue_bar')
                assert h.find('back/texture').text=='ui_inGame2_Patroni_HUD_main_window' and h.find('static_cur_ammo/text') is not None
            else:
                for name in ('ui_inGame2_Patroni_HUD_main_window','ui_inGame2_Patroni_HUD_red_bar','ui_inGame2_Patroni_HUD_blue_bar'):
                    assert sum(1 for f in e if f.get('name')==r'ui\ui_actor_hint_wnd' for t in f if t.get('id')==name)==1
        for family in ('radiation','hunger'):
            for color in ('green','yellow','red'):
                key='ui_inGame2_circle_'+family+'_'+color
                assert sum(1 for f in e if f.get('name')==r'ui\ui_actor_hint_wnd' for t in f if t.get('id')==key)==1
        print('PRIVATE_COP_VITAL_HUD_WITNESSES_OK original mounted normal/wide layout and three atlas aliases; no resources copied')
if len(sys.argv)>2:
    src=Path(sys.argv[2])/'src'
    stock=(src/'xrGame/ui/UIHudStatesWnd.cpp').read_text(encoding='utf-8-sig')
    for tag in ('static_cur_ammo','static_fmj_ammo','static_ap_ammo','static_fire_mode','static_wpn_icon'):
        assert f'CreateStatic(xml, "{tag}"' in stock,tag
    for api in ('SetAmmoIcon(item_info.icon.c_str())','color_rgba(238, 155, 23, 255)','texture_rect.height() * 0.8f','2.01f * INV_GRID_WIDTH','w * UI().get_current_kx()'):
        assert api in stock,api
    api=(src/'xrUICore/Static/UIStatic.h').read_text(encoding='utf-8-sig')
    for arg in ('SetShader(const ui_shader&','SetTextColor(u32','SetTextureRect(const Frect&'):
        assert arg in api,arg
    original=(src/'xrGame/WeaponMagazined.cpp').read_text(encoding='utf-8-sig')
    ordered(original,'CWeaponMagazined::GetBriefInfo','HasFireModes()','m_iQueueSize == WEAPON_ININITE_QUEUE','info.fire_mode = "A"','info.fire_mode = ""','GetAmmoCount(0)','GetAmmoCount(1)','info.icon = ammo_type')
    native=read('adapters/openxray16/managed_stock_pm.hpp')
    assert 'this->m_iQueueSize!=modes.values[selected]' in native and 'weapon.m_ammoType!=cfg->ammo.fmj_index' in native
    conditions=(src/'xrGame/ui/UIMainIngameWnd.cpp').read_text(encoding='utf-8-sig')
    ordered(conditions,'const float radiation = actor->conditions().GetRadiation()','fis_zero(radiation, EPS)','radiation < 0.35f',
            'ui_inGame2_circle_radiation_green','ui_slow_blinking_alpha','radiation < 0.7f','ui_inGame2_circle_radiation_yellow',
            'ui_medium_blinking_alpha','ui_inGame2_circle_radiation_red','ui_fast_blinking_alpha','actor->conditions().GetSatiety()',
            'actor->conditions().SatietyCritical()','satiety >= satiety_critical ? 1 - satiety_critical : satiety_critical',
            'satiety_koef > 0.5','satiety_koef > 0.0f','satiety_koef > -0.5f')
    la=(src/'xrUICore/Static/UILanimController.h').read_text(encoding='utf-8-sig')
    assert 'GetColorAnimation()' in la and 'm_lanim_clr.m_lanim = LALib.FindItem(lanim)' in la
    print('PINNED_GUEST_SURVIVAL_INDICATORS_OK original stock thresholds, shader, condition section and native blink lifecycle')
    print('PINNED_GUEST_AMMO_BRIEF_API_OK actual font/static, icon dimensions and selected native queue')
print('REMOTE_NATIVE_VITAL_HUD_SOURCE_OK current authoritative guest health, fresh signed own stamina/ammo, original UI only, lifecycle and frame gates')
