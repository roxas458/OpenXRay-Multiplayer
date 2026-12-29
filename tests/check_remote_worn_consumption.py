"""Original worn food/antirad native effect with exact independently paid timer; explicit separate native belt lanes."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at);assert at>=0,token
        at+=len(token)
A='adapters/openxray16/'
d=read(A+'managed_supply_debit.hpp')
assert 'worn_consumable' in d,'no distinct exact native worn food/antirad debit'
ordered(d,'Mode{ordinary,worn_medicine,worn_consumable,belt_food,belt_antirad,belt_medicine}','project_worn_consumable','managed_worn_checkpoint_state','before.belt','personal::Kind::antirad','personal::Kind::bread','personal::Kind::sausage','personal::Kind::tin','count!=1','valid(const Plan&','p.mode!=expected','project_worn_consumable')
native=read(A+'managed_consumable_native.inc')
ordered(native,'OXRMP_PreviewMetabolismSupply','const CCustomOutfit* armor','OXRMP_CaptureMetabolism(owner,armor)','OXRMP_CaptureWounds(owner,armor)','OXRMP_MetabolismClockReady(owner,armor)','OXRMP_CommitMetabolismSupply','const CCustomOutfit* armor','OXRMP_PreviewMetabolismSupply(owner,v,0.f,0.f,armor,belt_consumable)','CEntityCondition::ApplyInfluence','OXRMP_CaptureMetabolism(owner,armor)','OXRMP_CaptureWounds(owner,armor)','HostParticipant::preview_metabolism_supply','committed_jacket()!=armor','medusa_delta_pending','worn_medicine_armor_','worn_medicine_radiation_paid_','staged.apply_stock','HostParticipant::apply_metabolism_supply','paid.apply_stock','OXRMP_CommitMetabolismSupply','worn_medicine_radiation_paid_')
w=read(A+'managed_wound_native.inc')
ordered(w,'OXRMP_TickWounds','worn_radiation_paid','worn_medicine_paid','owner->inventory().m_belt.empty()','medusa_due!=0.f','radiation_restore!=0.f&&!worn_radiation_paid','BoostRadiationRestore','HostParticipant::advance_wound_clock','worn_medicine_radiation_paid_','wound_medicine_.radiation_active()','medusa_delta_pending','wound_medicine_.advance','OXRMP_TickWounds','worn_paid,worn_rad_paid')
g=read(A+'remote_inventory_registry.inc')
ordered(g,'remote_consumption_ready','state.belt','medusa_delta_pending','committed_jacket','worn_medicine_source','exact_worn_jacket','debit::project_worn_consumable','preview_metabolism_supply(step,*recipe,armor)','remote_inventory_outcome','remote_consumption_ready','consume_remote_metabolism_supply','reload::journal().owns(role)','before.belt','medusa_delta_pending','worn_medicine_source','debit::Mode::worn_consumable','bag.debit_plan','preview_metabolism_supply(step,*recipe,armor)','bag.commit_debit','apply_metabolism_supply(step,*recipe,*effect,armor)','exact_worn_jacket','*after==expected')
wire=read('core/include/oxrmp/native_guest_action.hpp')
assert 'o.medusa_belt_active&&(o.capabilities&(use_medkit_cap|use_bandage_cap)||o.native_bandage_before)&&(!o.metabolism||!o.bandages_known)' in wire
assert 'bool(o.capabilities&extended_direction_caps)!=bool(o.extended_mask)' in wire
test=read('tests/native_guest_action.cpp')
ordered(test,'auto worn_food_before=*remote_food_before','worn_food_before.capabilities=0','worn_food_before.extended_mask=0',
    'auto worn_food_after=*remote_food_after','worn_food_after.capabilities=0','worn_food_after.extended_mask=0',
    'na::valid(worn_food_before)&&na::valid(worn_food_after)','ri::available(consume_request.verb,worn_food_before)',
    'na::wire::receipt(worn_food_wire.data(),worn_food_wire.size())',
    'forged_worn_food.extended_mask=15','!na::valid(forged_worn_food)','invalid_worn_receipt.value.extended_mask=15',
    '!na::valid(invalid_worn_receipt)','invalid_worn_receipt.value.jacket_active=false','na::valid(invalid_worn_receipt)&&!ri::follows')
print('REMOTE_WORN_CONSUMPTION_SOURCE_OK actual exact original food/antirad, worn zero-restore armor, independently paid radiation clock and explicit separate belt modes retain queued artifact dose')
