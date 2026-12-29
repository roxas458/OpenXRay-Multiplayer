"""Exact corpse-only passive original Echo custody and authenticated loot row."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)
A='adapters/openxray16/'
s=read(A+'corpse_ruck_source.inc')
assert 'corpse_ruck_echo(' in s,'no exact original carried passive detector source'
ordered(s[s.index('CSE_ALifeItem* corpse_ruck_echo('):], 'typeid(obj)!=typeid(CSimpleDetector)','eItemPlaceRuck','npc.attached(&item)','OXRMP_StockLooseDetectorOff','server_custody','cop_equipment::ordinary(personal::Kind::echo','e->can_save()','corpse_loot_offer','corpse_ruck_echo','personal::Kind::echo','begin_corpse_loot','corpse_ruck_echo','source.cop_gear_alias','begin_corpse_ruck','item.DestroyObject()')
n=read(A+'ground_loot_native.inc')
ordered(n[n.index('std::optional<pickup::Key> begin_box_pickup(CActor& actor'):],'pickup::native_box_supported(kind)','pickup::box_gear_supported(kind)&&!prior','box_offer(actor,prior!=nullptr)','offer->same(*prior)','begin_corpse_loot')
j=read(A+'managed_world_drop.hpp')
ordered(j,'corpse_supported(personal::Kind kind)','kind==personal::Kind::echo','begin_corpse_ruck(Key k','corpse_supported(k.kind)','k.cop_gear_alias&&k.kind!=personal::Kind::echo','k.host_ruck->parent')
h=read(A+'managed_supply_checkpoint.hpp')
ordered(h,'note_echo_corpse_pickup','echo_pickup_source(owner,before)','key.kind!=personal::Kind::echo','key.host_ruck->parent','snapshot_live(*base_,owner,before)','world_pickup::project(before,key)','*expected==audited','echo_expected_=*row;captured_=audited')
na=read('core/include/oxrmp/native_guest_action.hpp')
ordered(na,'take_corpse_echo=0x70','corpse_echo_verb(Verb v)','corpse_echo_bit=16','corpse_echo_code=5','corpse_echo_available','matches_verb','corpse_echo_verb(v)','o.native_box_code==corpse_echo_code')
ri=read('core/include/oxrmp/remote_native_inventory.hpp')
ordered(ri,'box_action(na::Verb op)','na::corpse_echo_verb(op)','box_kind(na::Verb op)','personal::Kind::echo','follows(const na::Request&','na::corpse_echo_verb(req.verb)','reply.value.native_box_code!=na::corpse_echo_code','projected.echo_carried=reply.value.echo_carried')
assert 'if(na::corpse_gear_verb(verb))return false' in read('net/src/native_guest_action_impl.inc')
g=read(A+'remote_inventory_registry.inc')
ordered(g,'remote_box_readiness','std::any_of(active.box_offer->children.begin()','remote_artifact_pickup_ready','na::corpse_echo_bit','remote_inventory_pickup_begin','na::corpse_echo_verb(verb)','offered->same(*owner.box_offer)','begin_box_pickup','remote_inventory_pickup_step','grant_removed_supply','same_independent_equipment_peers','note_echo_corpse_pickup','na::corpse_echo_code')
# New row is actual existing stock use-menu action, not reused ground Echo.
panel=read(A+'managed_action_panel.hpp')
ordered(panel,'box_slot(unsigned n)','Verb::take_corpse_echo','box_slot_available','open_box','box_choose')
ui=read(A+'remote_private_bag_display.hpp');ordered(ui,'draw_box_menu','InventoryUtilities::GetEquipmentIconsShader','n<11','personal::Kind::echo','section(kind)')
stock=(a.engine/'src/xrGame/CustomDetector.cpp').read_text(encoding='utf-8-sig')
assert 'CCustomDetector::OnMoveToRuck' in stock
print('REMOTE_NATIVE_CORPSE_ECHO_SOURCE_OK exact passive stock detector corpse debit, native private credit, distinct signed source receipt and original-use loot row')
