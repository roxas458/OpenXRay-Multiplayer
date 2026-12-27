"""Pinned actor weapon animation identity audit, native presentation only."""
from pathlib import Path
import argparse,subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
assert subprocess.check_output(['git','-C',str(a.engine),'rev-parse','HEAD'],text=True).strip()=='e973013044fd9afcfa4eb214a811988d14b71a0d'
stock=(a.engine/'src/xrGame/ActorAnimation.cpp').read_text(encoding='utf-8-sig')
assert '"_aim_1"' in stock and '"_aim_2"' in stock and '"_aim_3"' in stock and '"_attack_0"' in stock and '"_reload_2"' in stock
assert 'H->animation_slot() - 1' in stock and 'W->IsZoomed() ? TW->attack_zoom : TW->attack' in stock
overlay=(root/'adapters/openxray16/visual_overlay_native.hpp').read_text()
assert 'stock_weapon_animation::action_names' in overlay and 'required' in overlay, 'actual actor clip must name its current visible stock CWeapon slot, not any old blended attack'
actual=(root/'adapters/openxray16/managed_weapon_visual_native.hpp').read_text()
assert 'held_custody' in actual and 'CSE_ALifeItemWeapon' in actual and 'inv.ActiveItem()' in actual
assert 'OXRMP_ExactHostParticipant(&actor)' in actual and 'Level().Objects.net_Find(object.ID())!=&object' in actual
assert 'held->ID_Parent==se->ID' in actual and 'held->owner==se->owner' in actual
source=(root/'adapters/openxray16/stock_weapon_animation_native.hpp').read_text()
assert 'expected.m_pInventory!=&inv' in source and 'inv.ActiveItem()!=&expected' in source
assert 'weapon->animation_slot()' in source and 'pSettings->r_u32(section,"animation_slot")!=group' in source
assert 'weapon->IsZoomed()' in source and 'weapon->GetReloadState()' in source
assert 'ids[i]==b.motionID&&tokens[i]==token' in overlay
body=(root/'adapters/openxray16/native_host_body_owner.inc').read_text()
assert 'managed_weapon_visual::sample(a,identity_)' in body and 'r.animation.apply' in body
animation=(root/'adapters/openxray16/managed_avatar_native.hpp').read_text()
assert 'stock_weapon_animation::hold_name' in animation and 'preserve_actual_action' in animation
assert 'if(i==1&&!start_paid&&(preserved||keep_paid)){if(!playing(i))return false;continue;}' in animation, 'never play a newly synthesized event clip from a wire/weapon label'
assert 'g_SetAnimation(' not in animation and '->FireStart(' not in animation and '->Reload(' not in animation
assert 'blend->Callback||blend->CallbackParam' in animation
pending=(root/'adapters/openxray16/pending_resident_actor.hpp').read_text()
assert 'body->solved.rig&&managed_avatar::matches_held(*body->solved.rig,row.native_item,row.held,row.stock.held_model,row.addons)' in pending
assert 'rig->held=managed_avatar::Held{h.native_item,h.held,h.model,h.addons}' in body
print('exact stock ActorAnimation slot/stance/phase, passive actual equipped rig and actual-only action blend; no gameplay weapon mutation')
