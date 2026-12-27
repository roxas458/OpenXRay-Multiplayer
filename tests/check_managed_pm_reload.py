"""Source oracle for actual stock ammo transfer; no compilation/gameplay claim."""
import argparse
from pathlib import Path
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);args=p.parse_args()
stock=args.engine/'src'/'xrGame'
def source(name): return (root/'adapters'/'openxray16'/name).read_text()
def ordered(text,*needles):
    pos=0
    for needle in needles: pos=text.index(needle,pos)+len(needle)
box=(stock/'WeaponAmmo.cpp').read_text(encoding='utf-8-sig');box=box[box.index('bool CWeaponAmmo::Get('):box.index('void CWeaponAmmo::renderable_Render')]
ordered(box,'if (!m_boxCurr)','cartridge.m_ammoSect = cNameSect()','cartridge.param_s = cartridge_param','cartridge.m_flags.set','--m_boxCurr','m_pInventory->InvalidateState()')
weapon=(stock/'Weapon.cpp').read_text(encoding='utf-8-sig');weapon=weapon[weapon.index('void CWeapon::SetAmmoElapsed('):weapon.index('u32 CWeapon::ef_main_weapon_type()')]
ordered(weapon,'iAmmoElapsed = ammo_count','l_cartridge.Load(m_ammoTypes[m_ammoType].c_str(), m_ammoType)','m_magazine.push_back(l_cartridge)','m_magazine.pop_back()')
plan=source('managed_pm_reload.hpp');assert 'std::min<unsigned>(pm_recipe::capacity_for(*pm)-pm->rounds,ammo->count)' in plan and 'plan.ammo_after.reset()' in plan
assert 'unsigned(plan.pm_before.rounds)+plan.ammo_before.count!=unsigned(plan.pm_after.rounds)' in plan
ruck=source('managed_stock_ruck.hpp');call=ruck[ruck.index('reload::Outcome reload_carried_pm('):ruck.index('bool can_pickup(')]
ordered(call,'world_drop::journal().blocked()','world_pickup::journal().blocked()','npc_handoff::journal().blocked()','before=capture(actual)','reload::project(*before)','dynamic_cast<LocalPM*>','dynamic_cast<LocalAmmo*>','owned(*weapon.entity','owned(*ammo.entity','pm_exact(*weapon.local','ammo_exact(*ammo.local','cartridges[n].Load','cartridge_recipe::matches','auto inverse=','pm->set_rounds(*weapon.entity,pm_after,pm_before.rounds)','box->m_boxCurr=ammo_before.count;entity->a_elapsed=ammo_before.count','restored=capture(actual)','box->Get(cartridges[n])','cartridge_recipe::matches','entity->a_elapsed=box->m_boxCurr','pm->set_rounds(*weapon.entity,pm_before,pm_after.rounds)','pm_exact(*weapon.local','unsigned(p->rounds)+box->m_boxCurr','!plan->ammo_after','box->Useful()','committed_empty=true','inv_.m_all.erase','inv_.m_ruck.erase','se_.children.erase','entity->owner=nullptr','remove(*entity,*ammo.ticket)','units_.erase','after=capture(actual)','*after==plan->after','S::applied')
for forbidden in ('FireStart(', 'FireTrace(', 'u_EventGen(', 'Process_spawn(', 'net_Spawn(', 'create_ammo_local(', 'create_pm_local(', 'SetActiveSlot('): assert forbidden not in call
# Complete combined tree contains the actual native PM friend credit. This is
# checked together with the bag method, not assumed from the portable oracle.
pm=source('managed_stock_pm.hpp');ordered(pm,'friend class StockRuck;','bool set_rounds(','exact(base,expected.id)','SetAmmoElapsed(count)','entity->a_elapsed=count;row_.rounds=count','set(rounds);if(exact','set(old);if(exact')
runtime=source('pending_inventory_native.inc');ordered(runtime,'world_busy()noexcept{return wd::journal().blocked()||wp::journal().blocked()||nh::journal().blocked()||rl::journal().blocked()','rl::journal().fail();mark_capture_failed();frozen_=true','bind_reload(lifetime::Mark owner','custody_.owns(owner)','reload_context(const guest_story::Scope& exact)','!world_busy()','!typed_stock_quest::native::transaction_active()','ReloadOutcome reload_pm(','reload_context(exact)','before=view(exact)','rl::project(*before)','rl::journal().begin(owner)','apply(exact,*before)','rl::journal().owns(owner)','current=view(exact)','*current==plan->after','rl::journal().finish(owner)','return {outcome.status,std::move(current)}','rl::journal().reset_world()')
registry=source('managed_ruck_registry.inc');ordered(registry,'const auto drop_owner=','verified_managed_motion_scope','acknowledged_motion','bind_managed_reload(owner','managed_action_context()','rl::journal().owns(owner)','drop_owner(exact)','bag.reload_carried_pm','exact_supply','owned_supply','remove_supply','row=find(h)','complete_supply_scene(*row)')
rollback=source('party_rollback_runtime.inc');assert 'if(pending_inventory::managed_world_drop_blocked())return true;' in rollback
dispatcher=source('managed_medkit_registry.inc');ordered(dispatcher,'managed_reload_pm_provider_available(exact)','na::reload_pm_cap','if(na::weapon_verb(verb))','caps&na::capability(verb)','pending_inventory::managed_reload_pm(*admitted)','pending_inventory::managed_pm_hand(*admitted','managed_medkit_inventory(*row)','native_result.state','na::weapon_follows(verb,source,applied)')
for forbidden in ('FireStart(', 'FireTrace(', 'u_EventGen(', 'SetActiveSlot('): assert forbidden not in dispatcher
print('MANAGED_PM_RELOAD_SOURCE_OK stock cartridge Get + actual PM magazine + exact CSE mirrors/conservation/empty box inverse; no firing or stock HUD')
