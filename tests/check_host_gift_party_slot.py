"""Original host inventory names are presentation, never a custody selector."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for t in tokens:at=s.index(t,at)+len(t)
ep=read("net/src/checkpoint_native_party_endpoint.inc")
ordered(ep,"std::string Endpoint::checkpoint_native_member_nickname(",
    "checkpoint_native_member_slot(lease,member)","checkpoint_remote_peer(lease)",
    "party_subscription","pn::valid(*own)","pn::follows(own->ack,ack)","valid_nickname")
reg=read("adapters/openxray16/native_guest_registry.hpp")
ordered(reg,"stock_menu_transfer_targets(", "host_ruck_transfer_source(item)",
    "remote_host_transfer_target(*row,step,false,source->kind,source->outfit,source->weapon,source->ammo)",
    "can_pickup(*state", "},source->kind,source->weapon,source->outfit,source->ammo)",
    "checkpoint_native_member_slot(row->lease,row->member)",
    "targets.push_back", "pickup_bag(),source->kind,*slot", "checkpoint_native_member_nickname(row->lease,row->member),source->outfit,source->weapon,source->ammo}",
    "std::sort(targets.begin(),targets.end()", "std::adjacent_find(",
    "stage_stock_menu_transfer", "candidate.peer==target.peer","candidate.role.same(target.role)",
    "candidate.bag.same(target.bag)","candidate.kind==target.kind","candidate.outfit==target.outfit","candidate.weapon==target.weapon","candidate.ammo==target.ammo","candidate.slot==target.slot",
    "target.bag,ru,target.kind,target.slot,target.outfit,target.weapon,target.ammo")
provider=read("adapters/openxray16/remote_inventory_registry.inc")
ordered(provider,"remote_host_transfer_begin(", "intent.role", "intent.bag",
    "checkpoint_native_member_slot(r.lease,r.member)", "intent.slot",
    "remote_host_transfer_target(r,step,true,intent.kind,intent.outfit,intent.weapon,intent.ammo)",
    "const auto outfit=intent.outfit","host_ruck_transfer_source(*item)!=std::optional<wp::HostTransferItem>{wp::HostTransferItem{intent.kind,outfit,intent.weapon,intent.ammo}}",
    "ground_native::begin_host_ruck_transfer(*item,*r.participant->actor_,intent.bag,intent.kind,outfit,intent.weapon,intent.ammo)", "key->outfit!=outfit")
ui=read("adapters/openxray16/coop_transfer_preview.hpp")
opening=ui.split("if(native::shared_campaign()){",1)[1].split("if(!native::handoff_enabled()",1)[0]
assert "std::to_string(rows.stock_targets[n].peer)" not in opening
ordered(opening,"std::to_string(rows.stock_targets[n].slot)","rows.stock_targets[n].nickname",
    "dialogue_view::for_font(label")
# Small model: durable approved role slots survive absent players/reconnect;
# changing a display nickname does not grant custody to another member.
approved=["memberA","memberB","memberC"]
def present(rows):
    return sorted(((approved.index(m)+2,peer,birth,nick) for m,peer,birth,nick in rows))
assert present([("memberC",8,5,"Timur"),("memberA",10,2,"Timur")])==[(2,10,2,"Timur"),(4,8,5,"Timur")]
before=present([("memberA",10,2,"Timur")])[0]
same_role=present([("memberA",10,2,"NewName")])[0]
replaced=present([("memberA",11,3,"Timur")])[0]
assert before[:3]==same_role[:3] and before[:3]!=replaced[:3]
print("HOST_GIFT_PARTY_SLOT_SOURCE_OK stable P2-P4 display, current authenticated nickname only, exact role/bag, pinned slot and original outfit variant rechecked")
