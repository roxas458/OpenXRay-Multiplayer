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
ordered(handoff,"class Handoff {","friend class native_guest::Registry","note_private_gear_gift_pair","&source==&target","kind!=personal::Kind::echo&&kind!=personal::Kind::medusa","same_checkpoint(source.base_->checkpoint,target.base_->checkpoint)","same_members(source.base_->group,target.base_->group)","source.detector_expected_","source.worn_expected_","source.snapshot_live","target.snapshot_live","source.echo_expected_:source.medusa_expected_","target.echo_expected_:target.medusa_expected_","!old||next","old->id!=logical","echo_recipe::item(*old)","expected_source.items.erase(at)","world_pickup::project(before_target,kind)","after_source==expected_source","after_target==*expected_target","echo_recipe::item(*received)","is_nothrow_copy_assignable_v","next=value;old.reset()","public:")
provider=read(A+"remote_gift_registry.inc")
ordered(provider,"remote_host_gift_begin","!rg::ordinary_supply(item->kind)","remote_gift_transfer","selectable_for(accepted.before.image","checkpoint_native_gift_target_clear","private_passive_gear(item->kind)","wp::project(b.state,kind)","gear::journal().begin(role)","from.transfer_one","if(moved&&rg::private_passive_gear(kind))","if(!current())return fault()","from.private_bag_edition(after_a","owned_supply(sender,e,t,b)","to.private_bag_edition(*after_b","owned_supply(receiver,e,t,b)","remote_gift_moved_units(a.source,*one,born,logical,false)","remote_gift_moved_units(b.source,*two,born,received_row->id,true)","note_private_gear_gift_pair","if(!gear_committed)","to.return_exact(from,*moved,reverse,exact,current)","remote_gift_same_party(*before,*restored)","const auto actual=remote_gift_party(false)","if(gear_committed)return fault()","gear::journal().finish(role)","revoke_checkpoint_native_gift_target_bag","return S::applied")
assert "note_echo_pickup(" not in provider and "note_medusa_pickup(" not in provider and "CALifeSimulator__spawn_item2(" not in provider
print("PRIVATE_PASSIVE_GEAR_GIFT_SOURCE_OK actual same private Echo/Medusa child reticket/reparent, no active slot/host factory, paired immutable Handoff exact native images or common recovery")
