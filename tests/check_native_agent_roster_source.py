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

# Compact encoding is an alternate closed OY4 child only, never an ordinary
# OV18 format or a new type of authority. Verify the unchanged canonical
# decoder, bounded expansion, exact life bits and real source age.
ordered(core,"inline void put_gap","inline std::optional<std::uint32_t> get_gap","if(!r.n)return {}",
        "i==4&&(byte&0xf0u)","value|=std::uint32_t(byte&127u)<<(7*i)",
        "if(i&&!(byte&127u))return {}", "inline Bytes encode_compact",
        "!f.complete||f.rows.empty()||!valid(f)","auto b=encode(f)","b.resize(header)",
        "const auto delta=row.first-previous", "(delta<<2)|std::uint32_t(row.second)",
        "if(b.size()+1>=fixed)return {}", "inline std::optional<Frame> decode_compact",
        "n>=limit", "count>max_campaign_agents", "n+1>=header+count*width",
        "const auto value=get_gap(gaps)","!delta||delta>max_campaign_agent_token-previous",
        "AgentLife(*value&3u)", "packed_agent_life::encode(row)", "if(gaps.n)return {}",
        "auto frame=decode(ordinary.data(),ordinary.size())","!frame||!frame->complete")
ordered(active,"d[2]==4", "census::wire::encode_compact(*f.roster)", "compact_wire?4:gadget_wire?3:animated?2:1",
        "if(compact_wire)b.push_back", "append(compact_wire?compact:census::wire::encode(*f.roster))",
        "if((flags&~3ull)||flags==2)return {}", "census::wire::decode_compact",
        "census::wire::decode(roster_part->d,roster_part->n)", "canonical.size()!=n-32", "std::equal")
# Independent binary oracle, not a C++ run. Canonical delta expansion
# validates lifetime slots as the unchanged ordinary decoder must.
def put_gap(v):
    assert 0<=v<=0xffffffff
    b=bytearray()
    while v>=128:
        b.append((v&127)|128);v>>=7
    b.append(v)
    return bytes(b)
def compact_body(rows):
    prev=0;data=bytearray()
    assert len({(i-1)%CAP for i,_ in rows})==len(rows)
    for i,life in rows:
        assert prev<i<=MAX and 1<=life<=3
        data+=put_gap(((i-prev)<<2)|life);prev=i
    return bytes(data)
def decode_body(data,count):
    if not count or count>CAP or len(data)<count or len(data)+1>=count*4:return None
    pos=0;previous=0;result=[];slots=set()
    for _ in range(count):
        value=0
        for i in range(5):
            if pos>=len(data):return None
            b=data[pos];pos+=1
            if i==4 and b&0xf0:return None
            value|=(b&127)<<(7*i)
            if not (b&128):
                if i and not b&127:return None
                break
        else:return None
        delta=value>>2;life=value&3
        if not delta or previous+delta>MAX or not life:return None
        previous+=delta;slot=(previous-1)%CAP
        if slot in slots:return None
        slots.add(slot);result.append((previous,life))
    return result if pos==len(data) else None
dense=[(n,n%3+1) for n in range(1,CAP+1)]
compact=compact_body(dense)
assert len(compact)==512 and decode_body(compact,CAP)==dense
# 512 full life entries save 1,536 roster bytes minus one OY mask byte.
saving=CAP*4-len(compact)-1
assert saving==1535
for base in (1,MAX-CAP+1):
    rows=[(base+n,n%3+1) for n in range(CAP)]
    data=compact_body(rows)
    assert decode_body(data,CAP)==rows
edge=compact_body([(MAX-1,2),(MAX,3)])
assert decode_body(edge,2)==[(MAX-1,2),(MAX,3)]
assert decode_body(edge[:-1]+bytes([11]),2) is None
for bad in (bytes([1])+compact[1:],bytes([4])+compact[1:],bytes([0x86,0])+compact[1:],
            compact[:-1],compact+bytes([5]),bytes([255])*5+compact[5:]):
    assert decode_body(bad,CAP) is None
assert decode_body(put_gap(5)+put_gap(CAP*4+1),2) is None
wide=compact_body([(n*((1<<27)+1),1) for n in range(1,4)])
assert len(wide)>=3*4 and decode_body(wide,3) is None
fixture=read("tests/native_guest_motion_input.cpp")
ordered(fixture,"scene_bytes[2]==4", "packed_roster.size()==ar::wire::header+max_campaign_agents",
        "ar::wire::decode_compact(packed_roster.data()", "!ar::wire::decode(packed_roster.data()",
        "reject_compact(malformed)", "max_campaign_agent_token-1", "ar::wire::decode_compact(edge.data()",
        "max_campaign_agents*4+1", "ar::wire::encode_compact(*sparse.roster).empty()", "sparse_bytes[2]==1",
        "packed_loss.apply(*parsed_scene", "newer_scene.serial=3", "packed_loss.apply(*newer_image",
        "!packed_loss.apply(*parsed_scene", "ar::life(recovered->roster,1)==AgentLife::dead",
        "!packed_loss.fresh", "!packed_loss.apply(*revived_frame")
print("CHECKPOINT_DENSE_ROSTER_SOURCE_OK complete 512 life rows, 1535 fewer signed scene bytes for contiguous IDs, malformed canonical gap/slot/life rejection, actual C++ lost-parent regression defined")
