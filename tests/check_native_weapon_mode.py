"""Read-only verified original-game idle mode selection, not automatic fire."""
from pathlib import Path
import sys
R=Path(__file__).resolve().parents[1];E=Path(sys.argv[1]) if len(sys.argv)>1 else R/'engines/openxray16';A='adapters/openxray16/'
def read(n):return (R/n).read_text()
def ordered(s,*tokens):
    i=0
    for token in tokens:
        idx=s.find(token,i);assert idx>=0,token;i=idx+len(token)
stock=(E/'src/xrGame/WeaponMagazined.cpp').read_text(encoding='utf-8-sig')
real=stock[stock.index('void CWeaponMagazined::OnNextFireMode()'):stock.index('void CWeaponMagazined::OnH_A_Chield()')]
ordered(real,'OnNextFireMode()','!m_bHasDifferentFireModes','GetState() != eIdle','m_iCurFireMode = (m_iCurFireMode + 1','SetQueueSize(GetCurrentFireMode())',
        'OnPrevFireMode()','!m_bHasDifferentFireModes','GetState() != eIdle','m_iCurFireMode = (m_iCurFireMode - 1','SetQueueSize(GetCurrentFireMode())')
for forbidden in ('FireStart(','FireTrace(','PlaySound(','SwitchState(','HUD','callback('):assert forbidden not in real,forbidden
local=read(A+'managed_stock_pm.hpp')
mode=local[local.index('bool mode_ready(const CSE_ALifeItem& base'):local.index('// StockRuck must prove the current owned bag')]
ordered(mode,'!equipped_','!config_.explicit_mode','exact(base,row_.id)','stock_mode_exact()','set_mode(CSE_ALifeItem& base','mode_ready(base,expected)',
        'next_private_mode(*row_.native_weapon,forward)','this->OnNextFireMode()','this->OnPrevFireMode()',
        'm_iCurFireMode!=int(index)','m_iQueueSize!=config_.modes.values[index]','entity->m_u8CurFireMode=u8(index);row_=observed','exact(base,observed.id)',
        'transition(forward,updated)','transition(!forward,original)','std::terminate()')
for forbidden in ('FireStart(','FireTrace(','SetQueueSize(','SetAmmoElapsed(','PlaySound('):assert forbidden not in mode,forbidden
ruck=read(A+'managed_stock_ruck.hpp');ordered(ruck,'can_cycle_weapon_mode','capture(actual)','hand::project_mode','stock_layout','mode_ready','cycle_carried_weapon_mode','capture(actual)',
        'hand::project_mode','owned(*u.entity,*u.ticket,u.born.mark())','pm_exact','pm->set_mode(*u.entity,*prior,true)','auto after=capture(actual)','*after==*projected','pm->set_mode(*u.entity,*changed,false)','return deny()')
h=read(A+'managed_supply_checkpoint.hpp');ordered(h,'!(pm->native_weapon==at->native_weapon)','note_weapon_mode','snapshot_live(*base_,owner,before)','hand::project_mode(before)','*next==audited','captured_=audited','bool retire')
assert 'native_weapon::retains_identity(old.native_weapon,item->native_weapon)' in read('core/include/oxrmp/personal_profile.hpp')
registry=read(A+'remote_inventory_registry.inc');ordered(registry,'value.weapon_mode_available=!worn','can_cycle_weapon_mode','remote_inventory_gear','mode=na::weapon_mode_verb(verb)',
        'gear::journal().begin(role)','stock.cycle_carried_weapon_mode','custody.note_weapon_mode(role,before,*result.state)','remote_inventory_capture(r,step)','same_independent_equipment_peers','gear::journal().finish(role)','reply.native_weapon_mode=true','na::weapon_follows')
assert 'if(na::weapon_mode_verb(verb))return false;' in read('net/src/native_guest_action_impl.inc')
wire=read('core/include/oxrmp/native_guest_action.hpp');ordered(wire,'cycle_weapon_mode=0x74','weapon_mode_verb','next_mode(WeaponState','weapon_mode_available{},native_weapon_mode{}',
        'o.native_weapon_mode&&(o.status!=Status::applied','before.weapon_mode_available&&after.native_weapon_mode&&next&&b.fire_mode==*next',
        'mode_extension=r.value.weapon_mode_available||r.value.native_weapon_mode','start(provider_repair?29:repair?28:typed_box?27:sixth_reserve?26:mode_extension?25:fifth_reserve?24:belt?23','if(mode_extension||sixth_reserve)c::put','ack=read(d,n,25)',
        'mode_extension?1:0','if(mode_extension){const auto flags=r.get(1);if((!flags&&!sixth_reserve)||flags>15)return {}')
assert 'na::weapon_mode_verb(req.verb)' in read('core/include/oxrmp/remote_native_inventory.hpp')
assert 'inventory_actions_.weapon_mode_key(down)' in read(A+'remote_checkpoint_scene_owner.inc')
assert 'if(weapon_mode_held_)return;weapon_mode_held_=true' in read(A+'managed_action_panel.hpp')
assert 'mode_custody.note_weapon_mode' in read('tests/pending_inventory_actions.cpp') and 'const auto mode25_read=na::wire::receipt' in read('tests/native_guest_action.cpp')
print('NATIVE_WEAPON_MODE_SOURCE_OK real original stock idle next/previous mode and same owner/CSE/bag/Handoff, signed-only OV25 with key edge and exact prior editions; no automatic/burst firing')
