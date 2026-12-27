"""Read-only pinned-stock proof for durable medicine with a native idle held PM."""
import argparse
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('--engine',type=Path,required=True)
a=p.parse_args()
q=Path(__file__).resolve().parents[1]/'adapters/openxray16'
def read(n):return (q/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start)
        assert at>=0,token
        start=at+len(token)
stock=a.engine/'src/xrGame'
eat=(stock/'Inventory.cpp').read_text(encoding='utf-8-sig').split('bool CInventory::Eat(PIItem pIItem)',1)[1]
eat=eat[:eat.index('if (!pItemToEat->UseBy(entity_alive))')]
ordered(eat,'smart_cast<CEatableItem*>','smart_cast<CEntityAlive*>(m_pOwner)','pInventory != this','pInventory != IO->m_inventory','H_Parent()->ID() != entity_alive->ID()')
assert 'GetActiveSlot' not in eat and 'ActiveItem' not in eat and 'NO_ACTIVE_SLOT' not in eat
use=(stock/'eatable_item.cpp').read_text(encoding='utf-8-sig').split('bool CEatableItem::UseBy(CEntityAlive* entity_alive)',1)[1].split('float CEatableItem::Weight()',1)[0]
ordered(use,'m_pInventory == IO->m_inventory','H_Parent()->ID() == entity_alive->ID()', 'ApplyInfluence(V,','ApplyBooster(B,','--m_iRemainingUses')
assert 'GetActiveSlot' not in use and 'ActiveItem' not in use
code=read('managed_medkit_native.inc')
assert 'bool medicine_slot_ready(const CActor& owner,bool durable)' in code,'durable medicine still requires holstering'
slot=code.split('bool medicine_slot_ready(const CActor& owner,bool durable)',1)[1].split('bool CActorCondition::OXRMP_MedkitCondition',1)[0]
ordered(slot,'inv.GetActiveSlot()','active==NO_ACTIVE_SLOT','!durable||(active!=INV_SLOT_2&&active!=INV_SLOT_3)','inv.GetNextActiveSlot()!=active','inv.GetPrevActiveSlot()!=NO_ACTIVE_SLOT','dynamic_cast<const oxrmp::managed_supply::LocalPM*>','inv.ActiveItem()','pm->native_weapon_slot()!=active','pm->stock_weapon()','weapon.m_pInventory==&inv','weapon.H_Parent()==&owner','weapon.CurrPlace()==eItemPlaceSlot','weapon.CurrSlot()==active','weapon.GetState()==CHUDState::eIdle','weapon.GetNextState()==CHUDState::eIdle','!weapon.IsPending()','!weapon.IsWorking()','!weapon.IsZoomed()')
ordered(code,'HostParticipant::medkit_condition','active_body_intact()','damage_wound_owner(armor)','OXRMP_MedkitCondition(actor_,continuation&&wound_clock_bound_,armor,belt_medicine)')
condition=code.split('bool CActorCondition::OXRMP_MedkitCondition',1)[1].split('bool CActorCondition::OXRMP_CommitMedkitHealth',1)[0]
ordered(condition,'owner!=g_actor','OXRMP_MotionConditionLoaded','GetOwner()','medicine_slot_ready(*owner,durable_wounds)','owner->GetOutfit()==armor','!owner->inventory().ItemFromSlot(OUTFIT_SLOT)','!owner->inventory().ItemFromSlot(HELMET_SLOT)','durable_wounds?OXRMP_CaptureWounds(owner,armor)','m_booster_influences.empty()')
# Production body witnesses prove the actual complete private local + CSE
# bag shape, not just the type checked by the condition primitive.
body=read('native_host_body_owner.inc')
ordered(body,'HostParticipant::body_native_exact','base_dormant()','oxrmp_host_participant_body_exact','HostParticipant::active_body_intact','body_native_exact(step)')
host=read('native_host_participant.inc')
assert 'ruck_?!ruck_->shape(*cse)' in host and 'ruck_?ruck_->local_shape(a)' in host
bag=read('managed_stock_ruck.hpp')
ordered(bag,'std::optional<RuckLayout> stock_layout()','GetNextActiveSlot()!=active','INV_SLOT_2','bool shape(const CSE_ALifeCreatureActor& row)','unit_ok(u,true,outside,held,worn,belted)','se_.children[k]!=u.entity->ID')
provider=read('managed_medkit_registry.inc').split('native_guest_action::Outcome consume_managed_medkit',1)[1].split('struct MetabolismSupplyResult',1)[0]
ordered(provider,'managed_medkit_inventory(r)','medkit_condition(known)','damage_wound_owner()','bag.debit_plan','selected_medicine','medkit_treatment_ready','bag.commit_debit','apply_medkit_treatment','*after==expected')
assert 'SetActiveSlot(' not in code and 'UseBy(' not in code
print('MANAGED_NATIVE_IDLE_PM_MEDICINE_SOURCE_OK exact steady held private PM, durable native conditions, original medicine has no holster gate; no slot mutation')
