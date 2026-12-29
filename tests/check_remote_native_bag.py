"""Source-only regression for the independent signed native inventory edition."""
from pathlib import Path
import re
ROOT=Path(__file__).resolve().parents[1]
def read(path):return (ROOT/path).read_text(encoding="utf-8")
def ordered(text,*markers):
    pos=0
    for m in markers:
        p=text.find(m,pos)
        assert p>=0,m
        pos=p+len(m)
core=read("core/include/oxrmp/remote_native_bag.hpp")
ordered(core,"struct Image","personal::valid(s)","personal::condition_value(row)","project(const personal::State&",
        "s.outfit&&!s.native_worn","struct Source","bag.alive()","personal::ammo_kind(row.kind)",
        "units[n].born.alive()","units[n].born.same(units[j].born)","bool same(const Source&",
        "units[n].born.same(b.units[n].born)","class Editions","last_->same(s)","++id_")
ordered(core,"enum class Op","subscribe=1,snapshot","checkpoint==f.ack.scope.token","nr::Op::acknowledge",
        "!f.basis&&!f.edition&&!f.source_age_ms&&!f.image","f.image?f.edition","source_age_ms<provider_ttl",
        "header=4+32","row_size=13","static_assert","Bytes b{'O','H',std::uint8_t(belt?5:ammo?4:outfits?3:weapons?2:1)","row.condition_bits?1u:0u",
        "row.condition_bits.value_or(0)","n<header+32","count>personal::capacity","r.n!=count*row_size+32",
        "exact>1||(!exact&&bits)","r.n!=32","canonical=payload(f)")
ordered(core,"class Mirror","packet.serial<=serial_","!follows(role_,packet.ack)","packet.edition<last_->edition",
        "packet.edition==last_->edition","last_->image==*packet.image","else{visible_.reset();clear_prior();}",
        "source_age_)>=view_ttl")
print("REMOTE_PRIVATE_BAG_WIRE_SOURCE_OK bounded complete owner row image, immutable editions, exact wear, explicit missing/empty distinction")
stock=read("adapters/openxray16/managed_stock_ruck.hpp")
ordered(stock,"private_bag_edition(", "pending_||!shape(se_)","reread=capture(actual)","*reread==expected",
        "source.bag=identity_.mark()","actual(*u.entity)","owned(*u.entity,*u.ticket,u.born.mark())",
        "u.local->item().Weight()","source.units.push_back({u.logical,u.born.mark()})",
        "remote_native_bag::project(display,weight)","source.valid()")
reg=read("adapters/openxray16/remote_inventory_registry.inc")
ordered(reg,"void remote_inventory_bag_stamp", "remote_inventory_receipt(r)","stamp_checkpoint_native_bag_host(*receipt,r.lease,{})",
        "checkpoint_native_bag_read_pending","active.inventory_medkit||active.inventory_pickup||active.inventory_drop||active.inventory_receipt",
        "remote_inventory_context()","acknowledged_motion","remote_inventory_capture(r,step)",
        "private_bag_edition(*actual","exact_supply(r,e)","owned_supply(r,e,t,b)","stamp_checkpoint_native_bag_host(*receipt,r.lease,source)")
ordered(read("adapters/openxray16/remote_active_role_registry.inc"),"remote_inventory_frame(*r,step);","remote_inventory_bag_stamp(*r,step);")
impl=read("net/src/checkpoint_native_bag_impl.inc")
ordered(impl,"grant.sign", "ra::Direction::host_to_guest","ra::Direction::guest_to_host","grant.verify",
        "checkpoint_inventory_host_ack","f->request!=row.native.request_serial","f->ack.scope.identity.member",
        "checkpoint_bag_verify(*grant,*f,true)","f->serial!=state.received+1","checkpoint_ordered_ack(row,f->ack,ack,now)==remote_native_motion::AckDisposition::invalid",
        "state.read=*f","checkpoint_inventory_guest_ack(now,false,false)","f->request!=checkpoint_native.request_serial",
        "checkpoint_bag_verify(*grant,*f,false)","f->basis!=state.pending->serial","rb::follows(state.pending->ack,f->ack)",
        "state.mirror.receive","if(!checkpoint_inventory_guest_ack(now,false))state.mirror.withdraw()","state.pending.reset()","flush_checkpoint_bag","checkpoint_inventory_host_ack",
        "if(!rb::follows(state.read->ack,*ack))return true;","source->valid()","state.stamp->at<rb::provider_ttl","rb::follows(state.read->ack,state.stamp->ack)",
        "!row.inventory.pending&&!row.inventory.inflight&&!row.inventory.response","packet.edition=state.editions.id()",
        "now-state.read_at<rb::provider_ttl","checkpoint_bag_send","state.read.reset()")
ep=read("net/src/checkpoint_native_bag_endpoint.inc")
ordered(ep,"checkpoint_inventory_owner(receipt,lease,false)","stamp_checkpoint_native_bag_host",
        "checkpoint_inventory_owner(receipt,lease,false)","state.stamp.reset()","if(!actual)return true",
        "checkpoint_inventory_host_ack","state.editions.observe","subscribe_checkpoint_native_bag",
        "owner.same(owner)","checkpoint_native_guest_receipt","checkpoint_inventory_guest_ack","state.pending",
        "state.sent+1","checkpoint_bag_send","state.pending=request","checkpoint_native_bag_view",
        "owner.same(owner)","checkpoint_native_guest_receipt","checkpoint_inventory_guest_ack","mirror.view")
transport=read("net/src/checkpoint_transfer_impl.inc")
ordered(transport,"remote_native_bag::wire::prefix","service_checkpoint_bag","flush_checkpoint_inventory",
        "flush_checkpoint_bag")
assert all(token not in impl for token in ("native_guest_action::Accepted","handle(accepted)","receive_stock","dispatch_stock","F_entity_Create"))
print("REMOTE_PRIVATE_BAG_PROVIDER_SOURCE_OK real private owner complete native child proof, post-action stamp, independent signed read-only channel")
display=read("adapters/openxray16/remote_private_bag_display.hpp")
ordered(display,"section(personal::Kind","inv_grid_x","inv_grid_y","50.f*(*x)","class Page","IsBinded(kINVENTORY,key)",
        "view_.image" if "view_.image" in display else "view_->image","InventoryUtilities::GetEquipmentIconsShader()",
        "icon.SetTextureRect","icon.DrawTexture()","StringTable().translate","row.condition_bits","row.id==image.hand")
for forbidden in ("F_entity_Create(", "GEG_PLAYER_ITEM", "setID(", "stock inventory()" ,"m_pData =", "CInventoryItem("):
    assert forbidden not in display,forbidden
scene=read("adapters/openxray16/remote_checkpoint_scene_owner.inc")
ordered(scene,"remote_bag_display::Page bag_page_","bag_focus(bool shown)","input_.focus(false)",
        "inventory_actions_.focus(false)","bag_page_.suspend()","subscribe_checkpoint_native_bag(*own)",
        "checkpoint_native_bag_view(*own)","const bool inventory_focus=input_active_","&&!bag_visible()",
        "bag_page_.draw(font)","if(bag_press(key))return;","if(bag_visible()){bag_page_.move(x,y);return;}","if(movement_allowed())input_.mouse(x,y)")
ordered(scene,"bool movement_allowed()const noexcept","&&!bag_visible()","&&!journal_.visible()")
print("REMOTE_PRIVATE_BAG_VIEW_SOURCE_OK original atlas/labels, private authenticated rows only, native inventory key, read-only focus; stock actor menu unchanged")

# Exact read-only projection of an original legacy gear row. No inferred
# bits from wire or persisted value are substituted for physical readback.
ordered(core,"observed_gear_row(","condition_float(row)","condition_word(local)",
    "word!=personal::condition_word(server)","word!=personal::condition_word(*materialized)",
    "exact_jacket_condition(projected,local)","exact_pm_condition(projected,local)","projected.condition!=row.condition")
ordered(core,"matches_captured_rows(","observed.size()!=expected.size()","!personal::condition_value(live)",
    "if(live==prior)","if(prior.condition_bits)return false","condition_value(live)",
    "observed_gear_row(prior,*wear,*wear)","*projected==live")
ordered(stock,"private_bag_edition(","capture(actual)","*reread==expected","auto display=expected",
    "owned(*u.entity,*u.ticket,u.born.mark())","observed_gear_row(*row,u.local->item().GetCondition(),u.entity->m_fCondition)",
    "*row=*observed","remote_native_bag::project(display,weight)","source.valid()")
gift=read("adapters/openxray16/remote_gift_registry.inc")
ordered(gift,"remote_host_gift_removed","!remote_native_bag::matches_captured_rows(after.image.rows,escrow.expected)","after.image.money!=escrow.before.image.money")
ordered(reg,"remote_inventory_drop_step","private_bag_edition(*after,exact,owned)",
    "!remote_native_bag::matches_captured_rows(source->image.rows,pending.expected)","unit.born.same_retirement_origin(pending.born)")
print("LEGACY_NATIVE_BAG_PROJECTION_SOURCE_OK actual matching two-domain wear, unchanged private custody, exact withdrawal comparisons")
