#!/usr/bin/env python3
"""Read-only source regression: current signed held game item vs local view only."""
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parents[1]
ENGINE=Path(sys.argv[1])
def read(path):return (ROOT/path).read_text(encoding='utf-8')
def ordered(text,*needles):
    p=-1
    for s in needles:
        q=text.find(s,p+1)
        assert q>p,s
        p=q

recv=read('net/src/checkpoint_native_inventory_impl.inc').split('bool checkpoint_inventory_guest_frame(')[1].split('bool service_checkpoint_inventory(')[0]
ordered(recv,'checkpoint_inventory_guest_ack(now,false,false)','checkpoint_inventory_verify(*grant,packet,false)',
        'packet.basis!=inventory.pending->serial','!ri::follows(',
        'const bool live_receipt=bool(checkpoint_inventory_guest_ack(now,false))','inventory.reply=*packet.result','inventory.received=packet.serial','inventory.received_at=live_receipt?now:Clock::time_point{}','inventory.pending.reset()')
getter=read('net/src/checkpoint_native_inventory_endpoint.inc').split('Endpoint::checkpoint_native_inventory_optic_view(')[1].split('Endpoint::submit_checkpoint_native_inventory(')[0]
ordered(getter,'owner.same(owner)','checkpoint_native_guest_receipt()', 'checkpoint_inventory_guest_ack(now)',
        '!inv.reply','!inv.received','inv.pending&&(!inv.pending->intent||inv.pending->intent->ordinal)',
        'now<inv.received_at','now-inv.received_at>=std::chrono::milliseconds(1500)',
        '!nr::follows(inv.reply->ack.scope,ack->scope)','inv.reply->ack.solved.role!=ack->solved.role','inv.reply->ack.solved.step>ack->solved.step',
        'value.status!=na::Status::idle&&value.status!=na::Status::applied','!na::valid(value)','!value.inventory_known',
        'value.echo_active','!value.weapon.known','!value.weapon.present','!value.weapon.hand','return value.weapon')
assert 'checkpoint_native_inventory_view(' not in getter # no displayed fallback, capability, clocks renewed by view
assert 'received_at=now' not in getter and 'submit_' not in getter
cfg=read('adapters/openxray16/remote_native_optic.hpp')
ordered(cfg,'native_guest_action::valid(actual)','actual.known','actual.present','actual.hand',
        'nw::Section::none?nw::Section::pm:actual.section','nw::private_spec(section)','nw::find(section)',
        'stock->family!=catalog->family','magazine_capacity(actual)!=stock->capacity',
        'bag::installed_value(name,"class")','bag::installed_number(name,"slot")','bag::installed_number(name,"ammo_mag_size")',
        'bag::installed_number(name,"scope_status")','bag::stock_family(stock->family)',
        'bag::listed_ammo(*ammunition,ammo)','nw::private_fixed_scope(section)',
        'if(fixed?*scope!=1u:*scope==1u)','*texture!=scope_tag(style)','installed_flag(name,"zoom_enabled",false)',
        'installed_flag(name,"scope_dynamic_zoom",false)','pSettings->line_exist(name,"scope_nightvision")',
        'pSettings->line_exist(name,"scope_alive_detector")','bag::installed_value(name,"scope_zoom_factor")',
        'body_config::detail::scalar(*raw)','pSettings->r_float(name,"scope_zoom_factor")!=*original','*original*0.75f','fov>=1.f&&fov<normal')
assert 'ScopeStyle::g36' in cfg and 'ScopeStyle::l85' in cfg and 'ScopeStyle::classic' in cfg
for forbidden in ['->OnZoomIn(', '->OnZoomOut(', '->IsZoomed(', '->SetZoomFactor(', '->Action(', 'F_entity_Create(', 'submit_checkpoint_']:
    assert forbidden not in cfg,forbidden
actor=(ENGINE/'src/xrGame/Actor.cpp').read_text(encoding='utf-8').split('float CActor::currentFOV()')[1].split('void CActor::UpdateCL()')[0]
assert 'pWeapon->GetZoomFactor() * (0.75f)' in actor
weapon=(ENGINE/'src/xrGame/WeaponMagazined.cpp').read_text(encoding='utf-8').split('void CWeaponMagazined::InitAddons()')[1]
assert 'm_zoom_params.m_fIronSightZoomFactor = pSettings->r_float(cNameSect(), "scope_zoom_factor")' in weapon
weapon=(ENGINE/'src/xrGame/Weapon.cpp').read_text(encoding='utf-8')
assert 'm_zoom_params.m_fScopeZoomFactor = pSettings->r_float(cNameSect(), "scope_zoom_factor")' in weapon
scene=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(scene,'const bool inventory_focus=input_active_', '!bag_visible()', '!journal_.visible()', '!dialogue_.active()',
        'inventory_actions_.take()', 'submit_checkpoint_native_inventory(*own,*verb)',
        'if(!actual||!installed||!input_.activate(*installed))return false;', 'std::optional<float> installed_optic;',
        'inventory_focus&&!inventory_actions_.box_visible()&&!closing_&&input_.precision_held()',
        'checkpoint_native_inventory_optic_view(*own)', 'installed_fov(*held,g_fov)',
        'apply_remote_prepared_camera(*source_.socket,*live_offer_,own->socket,*actual,installed_optic)', 'renderer_.camera_ready(true)',
        'auto intent=movement_allowed()?input_.sample():std::nullopt', 'submit_checkpoint_native_motion(*own,*intent)')
input_source=read('adapters/openxray16/managed_view_input.hpp')
assert 'precision_held()const noexcept{return focused_&&armed_&&last_&&keys_[precision];}' in input_source
assert 'void focus(bool active)noexcept{focused_=active;if(!active)clear();}' in input_source
assert 'if(!down){keys_[key]=false;' in input_source
view=read('adapters/openxray16/remote_npc_display.hpp')
assert 'fov<(installed_optic?1.f:10.f)' in view
assert 'return present_camera_basis(at,v(frame.direction),v(frame.top),g_fov); // stock no-item first-eye local FOV' in view
ordered(view,'bool apply_remote_prepared_camera(', 'bind_remote(peer,verified,link)','GetBoundingVolume().contains(at)',
        'installed_optic.value_or(g_fov),bool(installed_optic)')
assert '#include "remote_native_optic.hpp"' in read('adapters/openxray16/static_surface_native.inc')
assert "'remote_native_optic.hpp'" in read('tools/patch_openxray.py')
print('REMOTE_NATIVE_OPTIC_SOURCE_OK current exact signed held owner + installed original stock local camera only; stale/modal/mutating context returns base FOV')
