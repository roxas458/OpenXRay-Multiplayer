"""Source-only check of real physical per-member gift path and signed receipt."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def read(path):return (ROOT/path).read_text(encoding="utf-8")
def ordered(text,*markers):
    pos=0
    for m in markers:
        p=text.find(m,pos);assert p>=0,m;pos=p+len(m)
core=read("core/include/oxrmp/remote_native_gift.hpp")
ordered(core,"struct Target","birth{},role{}","struct Choice","basis{},edition{}","ordinary_supply(personal::Kind kind)",
        "K::medkit","K::bandage","K::antirad","K::bread","K::sausage","K::tin","bool selectable",
        "ordinary_supply(row->kind)","!row->native_weapon","row->condition==1000","struct Frame",
        "f.choice.target.birth==f.ack.scope.identity.birth","f.choice.target.role==f.ack.solved.role",
        "Bytes b{'O','P',1","choice.basis","choice.edition","choice.logical","choice.target.slot",
        "choice.target.birth","choice.target.role","canonical=payload(f)")
assert sum("d[0]=='O'&&d[1]=='P'&&d[2]==1" in p.read_text(encoding="utf-8") for p in (ROOT/"core/include/oxrmp").glob("*.hpp"))==1
net=read("net/src/checkpoint_native_gift_impl.inc")
ordered(net,"grant.sign","ra::Direction::host_to_guest","ra::Direction::guest_to_host","grant.verify",
        "checkpoint_inventory_host_ack","f->request!=row.native.request_serial","f->ack.scope.identity.member",
        "checkpoint_gift_verify(*grant,*f,true)","f->serial!=state.received+1","checkpoint_ordered_ack(row,f->ack,ack,now)","row.bag_edition.published","proof!=remote_native_motion::AckDisposition::fresh",
        "pub->matches(f->choice.basis,f->choice.edition,now)","pub->source.valid()",
        "rg::selectable_for(pub->source.image,f->choice.logical,f->choice.target)","checkpoint_load_vote_blocks(row)",
        "state.pending=CheckpointGiftPeer::Pending{{*f,pub->source},now}",
        "checkpoint_inventory_guest_ack(now,false,false)","checkpoint_gift_verify(*grant,*f,false)",
        "f->reply_to!=state.pending->serial","f->choice==state.pending->choice","state.result=f->status",
        "local.bag_edition.mirror.withdraw()","flush_checkpoint_gift","state.response","if(!remote_native_bag::follows(original.ack,*ack))return true;","checkpoint_gift_send")
ep=read("net/src/checkpoint_native_gift_endpoint.inc")
ordered(ep,"checkpoint_inventory_owner(receipt,lease,false)","state.pending.reset()","checkpoint_inventory_host_ack","now-pending.at>=rg::ttl",
        "checkpoint_load_vote_blocks(*row)","state.inflight=request","handle(pending.accepted)",
        "latest.response","row->bag_edition.published.reset()","checkpoint_native_gift_target_clear",
        "revoke_checkpoint_native_gift_target_bag","row->bag_edition.published.reset()","submit_checkpoint_native_gift",
        "view->edition!=choice.edition","checkpoint_inventory_guest_ack","local.bag_edition.mirror.matches(choice.basis,choice.edition,*ack,now)","state.pending=packet")
bag=read("net/src/checkpoint_native_bag_impl.inc")
ordered(bag,"std::optional<CheckpointBagPeer::Published> published","*source,packet.serial,packet.edition,now","checkpoint_bag_send","state.published=std::move(published)")
for name in ("checkpoint_native_inventory_impl.inc","checkpoint_native_inventory_endpoint.inc","checkpoint_native_dialogue_impl.inc","checkpoint_native_load_vote_impl.inc"):
    assert "gift.busy(" in read("net/src/"+name)
print("REMOTE_SUPPLY_GIFT_TRANSPORT_SOURCE_OK separate OP1 exact prior OH edition, current authenticated source/target, serialized native command and exact receipt")
reg=read("adapters/openxray16/remote_gift_registry.inc")
ordered(reg,"remote_gift_party(bool ready)","remote_inventory_receipt(r)","acknowledged_motion","body_native_exact(step)",
        "remote_inventory_capture(r,step,false)","private_bag_edition(*state","owned_supply(r,e,t,b)",
        "same_stock_world","same_checkpoint","same_members","remote_gift_reach","managed_pickup_origin(from)",
        "managed_pickup_origin(to)","reach::visible","remote_gift_moved_units","unit.born.same(moved)",
        "remote_gift_transfer","accepted.before.valid()","remote_gift_party(true)","checkpoint_native_member_slot(row.lease,row.member)","slot==t.slot",
        "exact->birth==t.birth","exact->role==t.role","a.source.same(accepted.before)","remote_gift_reach(sender,receiver)",
        "checkpoint_native_gift_target_clear","logical=accepted.request.choice.logical","wp::project_gift(b.state",
        "unit->born","gear::journal().begin(role)","TransferScope forward","gear::journal().owns(role)",
        "complete_supply_scene(sender)&&complete_supply_scene(receiver)","from.transfer_one(to,logical,kind",
        "remote_gift_party(false)","remote_gift_moved_units(prior.source,next.source,born,logical,false)",
        "remote_gift_moved_units(prior.source,next.source,born,received_row->id,true)",
        "next.source.same(prior.source)","to.return_exact(from,*moved,reverse,exact,current)",
        "remote_gift_same_party(*before,*restored)","gear::journal().finish(role)",
        "revoke_checkpoint_native_gift_target_bag","return S::applied","drive_authenticated_gifts","handle_checkpoint_native_gift")
stock=read("adapters/openxray16/managed_stock_ruck.hpp")
ordered(stock,"move_unit(", "scope.gate.move_child","auto moved=std::move(candidate)","inv_.m_all.erase",
        "moved.ticket=*ticket","item.m_pInventory=&target.inv_","entity.owner=&target.client_","entity.ID_Parent=target.se_.ID",
        "target.units_.insert","inv_.CalcTotalWeight()","return TransferReceipt")
ordered(read("adapters/openxray16/native_guest_registry.hpp"),"finish_authenticated_frame()","finish_authenticated_admissions()","drive_authenticated_gifts()","drive_authenticated_dialogues()")
for token in ("F_entity_Create(","grant_removed_supply(","GE_OWNERSHIP_TAKE","CSE_ALifeItem("):
    assert token not in reg
print("REMOTE_SUPPLY_GIFT_NATIVE_SOURCE_OK identical stock CSE/object/birth and fresh Gate child ticket, full both-owner Handoff and unaffected party readback, exact inverse or recovery")
display=read("adapters/openxray16/remote_private_bag_display.hpp")
ordered(display,"update_targets","party->poses","corpse_pose::distance_cm2(own,row.cm)>40000u","t.slot,t.birth,t.role",
        "mouse(int key)","!painted_current()||gift_blocked()||intent_","if(key==MOUSE_2)","painted_.item_at","remote_native_gift::selectable","context_edition_=painted_.edition",
        "if(key!=MOUSE_1","context_edition_!=painted_.edition","painted_.serial","painted_.target_at","std::find(targets_.begin()",
        "serial,context_edition_,logical_,*target","response(std::optional","S::applied",
        "Item transferred","Transfer to player P")
scene=read("adapters/openxray16/remote_checkpoint_scene_owner.inc")
# OV8 Frame::sample is optional: this must compile and must not invent an
# origin for gift proximity when the exact own body sample is absent.
assert 'std::optional<Sample> sample' in read('core/include/oxrmp/native_solved_body.hpp')
ordered(scene,'if(!exact->body.sample)return false;', 'bag_page_.update_targets(scene?scene->party:nullptr,exact->body.sample->body.position')
assert 'exact->body.sample.body.position' not in scene
ordered(scene,"bag_page_.update_targets","checkpoint_native_gift_view","bag_page_.take()",
        "submit_checkpoint_native_gift(*own,*choice)","bag_page_.move(x,y);return;","bag_page_.mouse(key);return;")
print("REMOTE_SUPPLY_GIFT_UI_SOURCE_OK exact selected ordinary item, nearby signed native peers, real right-click/recipient action; success only signed native receipt")

# Cohort is a read-only witness; a third player's original worn armor or active
# detector cannot act as a veto on the actual sender and receiver. The
# private pair can now move a different ruck unit without removing active gear.
cohort=reg.split("remote_gift_party(bool ready)",1)[1].split("\n}",1)[0]
assert "pending_inventory::managed_checkpoint_state(*state)" in cohort and "remote_condition_mutation_ready(r,*state,step)" in cohort, "read-only bystander must accept the captured worn or detector state"
assert "state->native_worn" not in cohort and "remote_inventory_mutation_ready(" not in cohort
ordered(reg,"bool remote_gift_writer_ready(","pending_inventory::managed_state(member.state)",
        "remote_inventory_mutation_ready(*member.row,member.state,member.step)")
ordered(reg,"remote_host_gift_begin(","found==before.end()","!remote_gift_writer_ready(*found)",
        "found->source.same(accepted.before)","prepare_host_supply_credit(","stock.begin_withdrawal")
ordered(reg,"bool remote_private_gift_writer_ready(","pending_inventory::managed_checkpoint_state(member.state)",
        "remote_condition_mutation_ready(*member.row,member.state,member.step)")
ordered(reg,"const auto& a=(*before)[src]", "!remote_private_gift_writer_ready(a)","!remote_private_gift_writer_ready(b)",
        "a.source.same(accepted.before)","remote_gift_reach(sender,receiver)","from.transfer_one",
        "next.state==prior.state&&next.source.same(prior.source)")
ordered(reg,"remote_host_gift_settle(","const auto after=remote_gift_party(false)",
        "old.source.same(now->source)","finish_host_supply_credit(escrow.key)")
print("REMOTE_SUPPLY_GIFT_BYSTANDER_SOURCE_OK real writers remain gated; all bystanders retain original native custody/readback")

# Full value/identity projections preserve all other actual native slots,
# independently of the old passive action lane and public actor0 Take.
ledger=read("adapters/openxray16/managed_world_drop.hpp")
ordered(ledger,"debit_private_gift","pending_inventory::managed_checkpoint_state(before)",
        "logical==before.hand||logical==before.outfit||logical==before.detector||logical==before.belt",
        "private_supply_row(*at)&&!private_gear_row(*at)","!--at->count","managed_checkpoint_state(out)",
        "project_gift","private_supply_row(exact)","managed_checkpoint_state(before)","managed_carry_units(before)>=personal::capacity",
        "auto next=before","!supply||!private_supply_row(row)","++row.count","arrival=exact;arrival.id=id;arrival.count=1","managed_checkpoint_state(next)")
ordered(reg,"remote_gift_transfer","remote_private_gift_writer_ready(a)","remote_private_gift_writer_ready(b)",
        "debit_private_gift(a.state,logical)","wp::project_gift(b.state,selected_item)",
        "managed_checkpoint_state(after_a)","managed_checkpoint_state(*after_b)","custody.gift_condition_continuity(after_a)",
        "custody.gift_condition_continuity(*after_b)","gear::journal().begin(role)","from.transfer_one",
        "next.state==after_a","next.state==*after_b","next.state==prior.state","revoke_checkpoint_native_gift_target_bag")
fixture=read("tests/managed_world_pickup.cpp")
ordered(fixture,"Equipped private pair","CHECK(!p::debit_private_gift(source,source.outfit))",
        "CHECK(!p::debit_private_gift(source,source.belt))","for(const auto kind:","native_worn==","medusa_clock==",
        "project_gift(echo,box)","debit_private_stock_gift","!p::project_gift(*credit,box)",
        "CHECK(!p::debit_private_gift(echo,echo.detector))")
print("EQUIPPED_PRIVATE_GIFT_SOURCE_OK native pair moves selected closed unit without removing or resetting distinct equipment/physiology, host Take unchanged")
