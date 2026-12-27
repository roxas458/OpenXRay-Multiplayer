"""Exact native private PM hand transition and stock-model observation source audit."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=engine/'src/xrGame'
inv=(stock/'Inventory.cpp').read_text(encoding='utf-8-sig')
assert 'm_slots[slot_id].m_pIItem = pIItem;' in inv and 'pIItem->m_ItemCurrPlace.type = eItemPlaceSlot;' in inv
assert 'pIItem->object().processing_activate();' in inv and 'm_pOwner->OnItemSlot(pIItem, pIItem->m_ItemCurrPlace);' in inv
native=(root/'adapters/openxray16/managed_stock_pm.hpp').read_text()
patch=(root/'tools/patch_host_participant.py').read_text()
assert 'namespace oxrmp::managed_supply { class LocalPM; template<class> class LocalStock; class LocalEcho; class LocalJacket; }' in patch and 'friend class oxrmp::managed_supply::LocalPM;' in patch, 'actual native private inventory slot access is absent'
assert 'bool set_hand(CInventory& inv,CSE_ALifeItem& base,const personal::Item& expected,bool equip,std::size_t all_index,std::size_t ruck_index)override' in native
hand=native[native.index('bool set_hand(CInventory& inv'):native.index('public:\n    ~LocalStock')]
for token in ('expected==row_', 'exact(base,expected.id)', 'pm_native::actor_hold_rig(*actor,config_.animation_slot)', 'inv.IsSlotsUseful()', 'CanBeActivated()', 'inv.IsSlotBlocked(config_.native_slot)', 'inv.m_ruck.capacity()', 'ruck_index', 'inv.m_all', 'inv.m_slots[config_.native_slot].m_pIItem', 'inv.SetActiveSlot(', 'eItemPlaceSlot', 'eItemPlaceRuck','eIdle','eHidden','entity->wpn_state', 'SetState(', 'SetNextState(', 'inv.CalcTotalWeight()', 'inv.InvalidateState()', 'set(!equip)', 'std::terminate()'):
    assert token in hand, token
assert 'slot_exact()' in native and 'e.wpn_state!=native_state' in native
rig=native[native.index('inline bool actor_hold_rig('):native.index('// Actual private stock CWeaponPM')]
for token in ('actor.Visual()', 'ID_Cycle_Safe', 'def->StopAtEnd()', 'norm_torso_0_aim_0', 'cr_torso_0_aim_0', 'wa::hold_name', 'wa::HoldMotion::run', 'CallbackParam'):
    assert token in rig, token
assert 'equipped_||this->m_pInventory||this->H_Parent()' in native
visual=(root/'adapters/openxray16/managed_weapon_visual_native.hpp').read_text()
assert 'private_pm(' in visual and 'dynamic_cast<const managed_supply::LocalPM*>' in visual
private=visual[visual.index('inline std::optional<stock_weapon_animation::Actual> private_pm('):visual.index('struct Sample')]
for token in ('OXRMP_ExactHostParticipant(&actor)', 'Level().Objects.net_Find(object.ID())', 'held->ID_Parent==se->ID', 'held->owner==se->owner', 'se->owner->ID.value()==pose.native_client', 'std::count(se->children.begin()', 'pm->held_exact(*held)', 'stock_weapon_animation::actual_held_model', 'Phase::idle'):
    assert token in private, token
assert 'object.getReady()' in visual and 'Level().Objects.net_Find(object.ID())!=&object' in visual, 'ordinary stock custody must remain unchanged'
combat=(root/'adapters/openxray16/native_combat_capture.hpp').read_text()
assert 'equipment->private_pm' in combat and 'vo::Kind::idle,0,equipment->held->model,pose.body.health,false' in combat
for s in (hand,private):
    s='\n'.join(line.split('//',1)[0] for line in s.splitlines())
    for forbidden in ('->net_Spawn(', '->FireStart(', '->Reload(', '->SwitchState(', '->Activate(', '.Activate(', '->Slot(', '.Slot(', '->setReady(', 'processing_activate(', 'OnItemSlot(', 'OnMoveToSlot('):
        assert forbidden not in s, forbidden
print('real private CInventory pistol slot and exact inverse, same stock item/CSE, genuine local idle pose, no generic stock weapon activation')
