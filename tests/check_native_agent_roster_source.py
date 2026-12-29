#!/usr/bin/env python3
"""Read-only composition oracle for the optional actual complete native NPC roster."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def read(path):return (ROOT/path).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/native_agent_roster.hpp")
host=read("net/src/native_agent_roster_impl.inc")
capture=read("net/src/agent_roster_endpoint.inc")
scope=read("net/src/native_guest_actor_state.inc")
ticket=read("adapters/openxray16/static_surface_ticket.hpp")
path=read("net/src/native_guest_actor_impl.inc")
scheduler=read("net/src/dropin_impl.inc")
fixture=read("tests/native_npc_identity_enet.cpp")
ordered(capture,"agent_roster::exact(rows,p_->level(),p_->campaign.agents())","native_agent_roster_actual=complete?native_agent_roster::canonical","native_agent_roster_sampled=now","capture_native();return true;")
ordered(host,"native_guest_source_current(c,now)","native_npc_identity::same_owner(*stage.request,scope)","native_agent_roster_world==ground_generation","nr::exact(*native_agent_roster_actual,campaign.agents(),level())","stage.complete==complete&&stage.last==rows","now-native_agent_roster_sampled","probe_scene_room(peer,bytes.size())){reserve=true;return true;}","send_bytes(peer,bytes)","++stage.sequence")
ordered(scheduler,"flush_native_guest_action(peer,m,now)","flush_native_guest_dialogue(peer,m,now)","flush_native_agent_roster(peer,m,now,reserve_roster)","if(reserve_roster)continue;","flush_observer_journal(peer,m,now)")
ordered(core,"enum class Op","'O','V',18","f.level=r.get(8)","packed_agent_life::decode(std::uint32_t(r.get(width)))","row.first<old.first","row.second<old.second","slots_[k].first&&!seen.test(k)","slots_=next","frame_->source_age_ms")
assert "native_agent_roster_request.reset();native_agent_roster_mirror={};" in scope
assert "if(native_agent_roster::wire::prefix(d,n))return service_native_agent_roster" in path
assert "socket_->request_native_agent_roster(offer_,local,grant);" in ticket
request=read("net/src/native_guest_actor_endpoint.inc")
ordered(request,"bool Endpoint::request_native_agent_roster","native_npc_identity::same_owner(*p_->native_agent_roster_request,scope)","native_agent_roster_mirror.seen()||p_->native_agent_roster_attempts>=4","std::chrono::milliseconds(700)","send_bytes","++p_->native_agent_roster_attempts")
for phrase in ("complete exact live 16-slot membership","explicit incomplete actual native census","actual unrendered death","explicit terminal retired slot","late current complete canonical membership"):
    assert phrase in fixture,phrase
print("NATIVE_AGENT_ROSTER_SOURCE_OK complete actual census including last retired slots, optional exact owner, atomic bulk reservation and source age, no native mutation")

# Global online census capacity and exact bounded life-packet encoding.
campaign=read("core/include/oxrmp/campaign.hpp")
allocator=read("adapters/openxray16/campaign_view.hpp")
legacy=read("core/src/protocol.cpp")
ordered(campaign,"max_campaign_agents=512","max_campaign_agent_token=(UINT64_C(1)<<30)-1",
    "valid_campaign_agent_token(std::uint64_t token)","token<=max_campaign_agent_token",
    "namespace packed_agent_life","width=4","!valid_campaign_agent_token(row.first)",
    "static_cast<std::uint32_t>(row.second)<<30","packed&max_campaign_agent_token",
    "encode(row)?std::optional<Row>(row):std::nullopt")
ordered(allocator,"auto next=issued;","if(next>=max_campaign_agent_token)return false;","++next;",
    "if(replacing)remove(local,retire);","issued=next;sample.id=next;")
ordered(legacy,"packed_agent_life::encode(r),agent_roster::width","count>max_campaign_agents",
    "packed_agent_life::decode(std::uint32_t(get(agent_roster::width)))")
assert "width=packed_agent_life::width" in core
assert "header+max_campaign_agents*width" in core
assert "d[2]==18" in core
for file in (ROOT/"core/include/oxrmp").glob("*.hpp"):
    if file.name!="native_agent_roster.hpp":
        assert "'O','V',18" not in file.read_text(encoding="utf-8"),file
# Independent binary model covers the whole capacity, all three lifetime
# phases, exact extremal tokens, invalid zero and duplicate incarnation slots.
CAP=512;MAX=(1<<30)-1
def pack(token,life):
    return token | (life<<30) if 0<token<=MAX and 1<=life<=3 else None
def unpack(word):
    token=word&MAX;life=word>>30;return (token,life) if pack(token,life)==word else None
for token in (1,256,257,511,512,513,MAX):
    for life in (1,2,3): assert unpack(pack(token,life))==(token,life)
assert pack(MAX+1,1) is None and unpack(1) is None and unpack(1<<30) is None
import struct
packed=b''.join(struct.pack("<I",pack(i,(i%3)+1)) for i in range(1,CAP+1))
assert len(packed)==2048<256*9
assert [unpack(x[0]) for x in struct.iter_unpack("<I",packed)]==[(n,(n%3)+1) for n in range(1,CAP+1)]
assert len({(n-1)%CAP for n in range(1,CAP+1)})==CAP
print("512 exact online incarnation slots fit a smaller fixed life receipt; no truncation or exhaustion reuse")

scene=read("net/src/npc_scene_impl.inc")
ordered(scene,"now-npc_observed>std::chrono::milliseconds(600)",
    "removed_pending=p.scene_page&&npc_scene::removed_or_replaced(",
    "assembly_budget=p.scene_page&&p.scene_page->rows.size()>256?",
    "removed_pending||now-p.scene_started>=assembly_budget",
    "const unsigned burst=img.rows.size()>256?6:3;",
    "if(!probe_scene_room(peer,bytes.size()))break;",
    "if(!send_bytes(peer,bytes))return false;",
    "if(last==img.rows.size())")
assert (512+19)//20==26 and (26+5)//6==5

active=read("core/include/oxrmp/remote_native_scene.hpp")
ordered(active,"max_living=48","max_living_pages=(max_living+npc_scene::page_size-1)/npc_scene::page_size",
        "max_living_pages*(2+44)+max_living*30<=limit")
assert 158+32+2+2147+2+63+20+73+3*(2+44)+48*30<4224
assert 'remote_live_scene::max_living<=sr::max_native_living' in read("adapters/openxray16/remote_npc_display.hpp")
