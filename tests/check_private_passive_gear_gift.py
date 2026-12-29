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
ordered(wire,"private_passive_gear(personal::Kind kind)","personal::Kind::echo||kind==personal::Kind::medusa","bool selectable","private_passive_gear(row->kind)","row->count==1","row->id!=image.hand","row->id!=image.outfit","row->id!=image.detector","selectable_for","target.slot!=1","ordinary_supply(row->kind)||public_ammo_row(*row)||public_equipment_row(*row)")
for n in ("checkpoint_native_gift_impl.inc","checkpoint_native_gift_endpoint.inc"):
    assert "rg::selectable_for(" in read("net/src/"+n)
ui=read(A+"remote_private_bag_display.hpp")
ordered(ui,"if(key==MOUSE_2)","painted_.item_at","selectable_for(view_->image,*selected,target)","offered_.empty()","logical_=*selected","painted_.target_at","selectable_for(view_->image,logical_,*target)")
stock=read(A+"managed_stock_ruck.hpp")
ordered(stock,"move_unit(","private_passive_gear(units_[n].kind)","capture(exact)","unit_ok(candidate,true)","private_passive_gear(kind)&&std::any_of(target.units_", "source_layout->held==n","source_layout->outfit==n","source_layout->escrow==n","scope.gate.move_child","moved.ticket=*ticket","moved.local->parent(&target.actor_)","entity.owner=&target.client_","entity.ID_Parent=target.se_.ID","target.units_.insert","shape(se_)","return TransferReceipt","transfer_one","private_passive_gear(kind)","move_unit(to")
# Paired expectation update is not a public stamp, fake pickup, or side effect of capture.
handoff=read(A+"managed_supply_checkpoint.hpp")
ordered(handoff,"class Handoff {","friend class native_guest::Registry","note_private_gear_gift_pair","&source==&target","kind!=personal::Kind::echo&&kind!=personal::Kind::medusa","same_checkpoint(source.base_->checkpoint,target.base_->checkpoint)","same_members(source.base_->group,target.base_->group)","managed_checkpoint_state(before_source)","managed_checkpoint_state(before_target)","source.snapshot_live","target.snapshot_live","source.echo_expected_:source.medusa_expected_","target.echo_expected_:target.medusa_expected_","!old||next","old->id!=logical","echo_recipe::item(*old)","world_pickup::debit_private_gift(before_source,logical)","world_pickup::project_gift(before_target,*old)","after_source==*expected_source","after_target==*expected_target","echo_recipe::item(*received)","is_nothrow_copy_assignable_v","next=value;old.reset()","public:")
provider=read(A+"remote_gift_registry.inc")
ordered(provider,"remote_host_gift_begin","!rg::ordinary_supply(item->kind)","remote_gift_transfer","selectable_for(accepted.before.image","checkpoint_native_gift_target_clear","private_passive_gear(item->kind)","wp::project_gift(b.state,selected_item)","gear::journal().begin(role)","from.transfer_one","if(moved&&(rg::private_passive_gear(kind)||typed))","if(!current())return fault()","from.private_bag_edition(after_a","owned_supply(sender,e,t,b)","to.private_bag_edition(*after_b","owned_supply(receiver,e,t,b)","remote_gift_moved_units(a.source,*one,born,logical,false)","remote_gift_moved_units(b.source,*two,born,received_row->id,true)","note_private_gear_gift_pair","if(!gear_committed)","to.return_exact(from,*moved,reverse,exact,current)","remote_gift_same_party(*before,*restored)","const auto actual=remote_gift_party(false)","if(gear_committed)return fault()","gear::journal().finish(role)","revoke_checkpoint_native_gift_target_bag","return S::applied")
assert "note_echo_pickup(" not in provider and "note_medusa_pickup(" not in provider and "CALifeSimulator__spawn_item2(" not in provider
print("PRIVATE_PASSIVE_GEAR_GIFT_SOURCE_OK actual same private Echo/Medusa child reticket/reparent, no active slot/host factory, paired immutable Handoff exact native images or common recovery")

# Preserve the original suit subtype and wear, including an independently
# acquired exact partially worn suit. Never substitute a public world
# pickup's pristine value or allow an active native OUTFIT_SLOT to move.
ordered(wire,"private_passive_gear(personal::Kind kind)","personal::Kind::jacket","bool selectable",
    "const bool jacket=row->kind==personal::Kind::jacket","jacket?personal::condition_value(*row).has_value()",
    "row->id!=image.outfit","selectable_for","target.slot!=1","ordinary_supply(row->kind)||public_ammo_row(*row)||public_equipment_row(*row)")
ledger=read(A+"managed_world_drop.hpp")
ordered(ledger,"private_gear_row","jacket_recipe::owned_item(row)",
    "project_gift(const personal::State& before,const personal::Item& exact)",
    "!private_gear_row(exact)","auto next=before","if(!supply||!private_supply_row(row))return {}",
    "arrival=exact;arrival.id=id;arrival.count=1","pending_inventory::managed_checkpoint_state(next)")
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

# New exact native stock gift, separate from ordinary stack or public
# actor0 conversion. Current OP1 signs the same prior OH image and logical
# choice. No extension adds a peer-supplied native entity/quantity.
ordered(wire,"private_stock_item(personal::Kind kind)","personal::weapon_kind(kind)||personal::ammo_kind(kind)",
    "private_stock_row(const personal::Item& row)","row.count==1","condition_float(row)","private_supported(*row.native_weapon)",
    "personal::ammo_kind(row.kind)&&row.count&&row.count<=64","private_cartridge_index(personal::ammo_type(row))",
    "bool selectable","const bool typed=private_stock_item(row->kind)","typed?private_stock_row(*row)",
    "row->id!=image.hand","row->id!=image.outfit","row->id!=image.detector","row->id!=image.belt","selectable_for","target.slot!=1","ordinary_supply(row->kind)||public_ammo_row(*row)||public_equipment_row(*row)")
ordered(ledger,"project_private_stock_gift","private_stock_row(exact)","managed_carry_units(before)>=personal::capacity",
    "arrival=exact;arrival.id=id","pending_inventory::managed_checkpoint_state(next)","debit_private_stock_gift",
    "logical==before.hand","private_stock_row(*at)","out.items.erase(at)","received_private_stock_gift",
    "prior.id==item.id","restored.id=exact.id","restored==exact","project_gift","private_stock_item(exact.kind)")
ordered(stock,"move_unit(","private_stock_item(units_[n].kind)","unit_ok(candidate,true)","const bool typed=remote_native_gift::private_stock_item(kind)",
    "debit_private_stock_gift(*prior,old)","project_private_stock_gift(*destination,*selected)","received_private_stock_gift",
    "if(!logical)logical=received->id","row.id==logical","restore->id=logical","std::sort(projected->items.begin()",
    "source_layout->held==n","dynamic_cast<LocalPM*>(candidate.local.get())","pm->equipped_native()",
    "pm_exact(*pm,*candidate.entity,old)","ammo_exact(*candidate.local,*candidate.entity,old)","scope.gate.move_child",
    "if(!ticket)return {}","if(pm)pm->rekey_after_private_gift(logical)","moved.ticket=*ticket","moved.local->parent(&target.actor_)",
    "entity.owner=&target.client_","entity.ID_Parent=target.se_.ID","target.units_.insert","target.shape",
    "transfer_one","private_stock_item(kind)","return_exact","move_unit(original","receipt.original_")
pm=read(A+"managed_stock_pm.hpp")
ordered(pm,"friend class StockRuck;","virtual void rekey_after_private_gift(u16 logical)noexcept=0","void rekey_after_private_gift(u16 logical)noexcept override",
    "if(!logical||equipped_)std::terminate()","row_.id=logical")
ordered(handoff,"note_private_stock_gift_pair","private_stock_item(kind)","same_checkpoint(source.base_->checkpoint,target.base_->checkpoint)",
    "same_members(source.base_->group,target.base_->group)","source.snapshot_live","target.snapshot_live",
    "private_stock_row(*selected)","debit_private_stock_gift(before_source,logical)","project_private_stock_gift(before_target,*selected)",
    "after_source==*expected_source","after_target==*expected_target","source.gift_condition_continuity(after_source)",
    "target.gift_condition_continuity(after_target)","is_nothrow_move_assignable_v<std::optional<personal::State>>",
    "next_source{after_source},next_target{after_target}","source.captured_=std::move(next_source);target.captured_=std::move(next_target)")
ordered(provider,"remote_gift_transfer","const bool typed=rg::private_stock_item(item->kind)","private_stock_row(*item)",
    "debit_private_stock_gift(a.state,logical)","wp::project_gift(b.state,selected_item)","received_private_stock_gift",
    "from.transfer_one","from.private_bag_edition(after_a","to.private_bag_edition(*after_b",
    "remote_gift_moved_units(a.source,*one,born,logical,false)","remote_gift_moved_units(b.source,*two,born,received_row->id,true)",
    "note_private_stock_gift_pair","if(!gear_committed)","to.return_exact(from,*moved,reverse,exact,current)",
    "remote_gift_same_party(*before,*restored)","if(gear_committed)return fault()","revoke_checkpoint_native_gift_target_bag")
ordered(ui,"const bool box=group!=view_->image.rows.end()&&personal::ammo_kind(group->kind)","!box&&group->count>1",
    "Transfer entire box to P")
fixture=read("tests/managed_world_pickup.cpp")
ordered(fixture,"for(const auto& spec:native_weapon::private_specs)","recipient already owns another of the same kind",
    "debit_private_stock_gift(sender,weapon.id)","received_private_stock_gift(receiver,*target_after,weapon)",
    "active.hand=weapon.id","!p::debit_private_stock_gift","for(const auto type:native_weapon::private_cartridges)",
    "arrived->count==7","!p::project_gift(*target_after,box)","legacy_pm","!arrived->condition_bits")
select=read("tests/native_guest_action.cpp")
ordered(select,"Exact OP/OH selection","for(const auto& spec:nw::private_specs)","rg::selectable_for(*view,row.id,guest_target)",
    "rg::selectable_for(*view,row.id,host_target)","matches_public_carrier","view->hand=row.id","!rg::selectable_for(*view,row.id,host_target)",
    "for(const auto ammo:nw::private_cartridges)",
    "rg::selectable_for(*view,row.id,guest_target)&&rg::selectable_for(*view,row.id,host_target)",
    "!rg::selectable_for(*view,row.id,host_target)","managed_armed_starter","rg::selectable_for(*view,1,guest_target)",
    "rg::selectable_for(*view,1,host_target)&&rg::selectable_for(*view,2,host_target)")
print("PRIVATE_NATIVE_STOCK_GIFT_SOURCE_OK same original private carrier and whole reserve box, exact recipient rekey, signed source/peer only and paired full Handoff commit or inverse")
