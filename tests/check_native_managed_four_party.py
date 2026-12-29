"""Read-only source contracts for a complete host + three native guests."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(name):return (r/name).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
b=read("core/include/oxrmp/dropin_bootstrap.hpp")
d=read("net/src/dropin_impl.inc")
a=read("net/src/native_guest_actor_endpoint.inc")
role=read("net/src/native_guest_role_endpoint.inc")
e=read("net/include/oxrmp/endpoint.hpp")
assert "constexpr unsigned max_managed_guests=3;" in b
ordered(d,"if(e.type==ENET_EVENT_TYPE_CONNECT)","e.data==native_guest_actor::capability","managed_probe_count()>=max_managed_guests","drop_probe(e.peer)","probes[e.peer]")
ordered(a,"if(s.source&&(!s.source->same(proof.source_)","for(const auto& other:p_->probes)","other.first!=x.first","same_party_actor","overlaps_native_owner","s.identity=*row")
ordered(role,"const auto sample=proof.read()","for(const auto& other:p_->probes)","other.first!=x.first","other_role.solved->role==sample->role","overlaps_native_role","r.solved=*sample")
ordered(e,"struct NativePartyMember","observer_control::Lease lease","personal::Binding binding","native_guest_role::Frame acknowledged","native_guest_party_members()const")
cohort=role[role.index("Endpoint::native_guest_party_members()const"):role.index("bool Endpoint::request_native_guest_role(")]
ordered(cohort,"p_->members.empty()","max_managed_guests","p_->host->peerCount","ENET_PEER_STATE_DISCONNECTED","ENET_PEER_STATE_CONNECTED","p_->probes.find(peer)","native_guest_role_current(lease)","observer_action_binding(lease)","same_party_actor","out.push_back","out.size()!=p_->probes.size()")
fixture=read("tests/native_guest_four_party_enet.cpp")
for phrase in ["three independent acknowledged owner leases", "fourth native guest rejected", "ambiguous native actor identity rejected", "duplicate solver identity rejected", "one disconnected guest cannot invalidate the others"]:assert phrase in fixture
print("NATIVE_MANAGED_FOUR_PARTY_SOURCE_OK exact three remote owner lanes, capacity and ambiguity fences; no native runtime claim")
# endpoint.hpp only forward declares the leased Book. The full fixture must
# directly include its actual definition, not rely on transitive includes.
assert '#include "pending_resident_book.hpp"' in fixture
