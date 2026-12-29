"""Read-only original passive Echo/Medusa exact pair custody source checks."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def read(n):return (ROOT/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    p=0
    for token in tokens:
        i=s.find(token,p);assert i>=0,token;p=i+len(token)
A="adapters/openxray16/"
wire=read("core/include/oxrmp/remote_native_gift.hpp")
ordered(wire,"private_passive_gear(personal::Kind kind)","personal::Kind::echo||kind==personal::Kind::medusa","bool selectable","private_passive_gear(row->kind)","row->count==1","row->id!=image.hand","row->id!=image.outfit","row->id!=image.detector","selectable_for","target.slot!=1","ordinary_supply(row->kind)")
for n in ("checkpoint_native_gift_impl.inc","checkpoint_native_gift_endpoint.inc"):
    assert "rg::selectable_for(" in read("net/src/"+n)
ui=read(A+"remote_private_bag_display.hpp")
ordered(ui,"if(key==MOUSE_2)","selectable_for(view_->image,row.id,target)","offered_.empty()","logical_=row.id","selectable_for(view_->image,logical_,offered_[n])")
stock=read(A+"managed_stock_ruck.hpp")
ordered(stock,"move_unit(","private_passive_gear(units_[n].kind)","capture(exact)","unit_ok(candidate,true)","private_passive_gear(kind)&&std::any_of(target.units_", "source_layout->held==n","source_layout->outfit==n","source_layout->escrow==n","scope.gate.move_child","moved.ticket=*ticket","moved.local->parent(&target.actor_)","entity.owner=&target.client_","entity.ID_Parent=target.se_.ID","target.units_.insert","shape(se_)","return TransferReceipt","transfer_one","private_passive_gear(kind)","move_unit(to")
# Paired expectation update is not a public stamp, fake pickup, or side effect of capture.
handoff=read(A+"managed_supply_checkpoint.hpp")
ordered(handoff,"class Handoff {","friend class native_guest::Registry","note_private_gear_gift_pair","&source==&target","kind!=personal::Kind::echo&&kind!=personal::Kind::medusa","same_checkpoint(source.base_->checkpoint,target.base_->checkpoint)","same_members(source.base_->group,target.base_->group)","source.detector_expected_","source.worn_expected_","source.snapshot_live","target.snapshot_live","source.echo_expected_:source.medusa_expected_","target.echo_expected_:target.medusa_expected_","!old||next","old->id!=logical","echo_recipe::item(*old)","expected_source.items.erase(at)","world_pickup::project_gift(before_target,*old)","after_source==expected_source","after_target==*expected_target","echo_recipe::item(*received)","is_nothrow_copy_assignable_v","next=value;old.reset()","public:")
provider=read(A+"remote_gift_registry.inc")
ordered(provider,"remote_host_gift_begin","!rg::ordinary_supply(item->kind)","remote_gift_transfer","selectable_for(accepted.before.image","checkpoint_native_gift_target_clear","private_passive_gear(item->kind)","wp::project_gift(b.state,selected_item)","gear::journal().begin(role)","from.transfer_one","if(moved&&rg::private_passive_gear(kind))","if(!current())return fault()","from.private_bag_edition(after_a","owned_supply(sender,e,t,b)","to.private_bag_edition(*after_b","owned_supply(receiver,e,t,b)","remote_gift_moved_units(a.source,*one,born,logical,false)","remote_gift_moved_units(b.source,*two,born,received_row->id,true)","note_private_gear_gift_pair","if(!gear_committed)","to.return_exact(from,*moved,reverse,exact,current)","remote_gift_same_party(*before,*restored)","const auto actual=remote_gift_party(false)","if(gear_committed)return fault()","gear::journal().finish(role)","revoke_checkpoint_native_gift_target_bag","return S::applied")
assert "note_echo_pickup(" not in provider and "note_medusa_pickup(" not in provider and "CALifeSimulator__spawn_item2(" not in provider
print("PRIVATE_PASSIVE_GEAR_GIFT_SOURCE_OK actual same private Echo/Medusa child reticket/reparent, no active slot/host factory, paired immutable Handoff exact native images or common recovery")

# Preserve the original suit subtype and wear, including an independently
# acquired exact partially worn suit. Never substitute a public world
# pickup's pristine value or allow an active native OUTFIT_SLOT to move.
ordered(wire,"private_passive_gear(personal::Kind kind)","personal::Kind::jacket","bool selectable",
    "const bool jacket=row->kind==personal::Kind::jacket","jacket?personal::condition_value(*row).has_value()",
    "row->id!=image.outfit","selectable_for","target.slot!=1","ordinary_supply(row->kind)")
ledger=read(A+"managed_world_drop.hpp")
ordered(ledger,"project_gift(const personal::State& before,const personal::Item& exact)",
    "!jacket_recipe::owned_item(exact)","project(before,exact.kind,{},exact.native_outfit)",
    "const auto id=arrived->id;*arrived=exact;arrived->id=id","pending_inventory::managed_state(*projected)")
ordered(stock,"move_unit(","source_layout->outfit==n","dynamic_cast<LocalJacket*>(candidate.local.get())",
    "jacket->row_.id!=old","jacket->wear_capture_ready()","jacket->exact(*candidate.entity,old)","scope.gate.move_child","if(!ticket)return {}",
    "if(jacket)jacket->row_.id=logical","moved.logical=logical","moved.local->parent(&target.actor_)","target.units_.insert","target.shape")
ordered(stock,"return_exact(","move_unit(original","receipt.original_")
ordered(handoff,"gift_condition_continuity","base_->member.state","captured_","note_private_gear_gift_pair",
    "kind!=personal::Kind::jacket","source.jacket_expected_","target.jacket_expected_","jacket_recipe::owned_item(*old)",
    "project_gift(before_target,*old)","source.gift_condition_continuity(after_source)","target.gift_condition_continuity(after_target)",
    "jacket_recipe::owned_item(*received)","next=value;old.reset()")
ordered(provider,"remote_gift_transfer","jacket_recipe::owned_item(*item)","selected_item=*item","project_gift(b.state,selected_item)",
    "custody.gift_condition_continuity(after_a)","custody.gift_condition_continuity(*after_b)","gear::journal().begin(role)","from.transfer_one",
    "remote_gift_moved_units(a.source,*one,born,logical,false)","remote_gift_moved_units(b.source,*two,born,received_row->id,true)",
    "note_private_gear_gift_pair","to.return_exact(from,*moved,reverse,exact,current)")
print("PRIVATE_ORIGINAL_OUTFIT_GIFT_SOURCE_OK actual passive novice / Sunrise row with same CSE/mesh/condition, owner-local rekey, precise inverse")
