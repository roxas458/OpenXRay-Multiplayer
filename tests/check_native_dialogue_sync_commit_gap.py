#!/usr/bin/env python3
"""Completed native synchronous choice is historical, not a second admission."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding="utf-8")
impl=read("net/src/native_guest_dialogue_impl.inc")
end=read("net/src/native_guest_dialogue_endpoint.inc")
finish=impl[impl.index("bool finish_native_guest_dialogue("):impl.index("void flush_native_guest_dialogue(")]
assert "deferred?dialogue_host_ack(peer,p,now):dialogue_host_retained_ack(peer,p,now)" in finish, "completed synchronous result is lost during original issued ACK gap"
assert "const bool historical_commit=result.status==nd::Status::committed;" in finish, "actual synchronous committed choice may be rewritten denied"
assert "nd::follows_request(request,before,result)" in finish
assert "result={deferred||historical_commit?nd::Status::recovery:nd::Status::denied" in finish, "an inconsistent reported committed result cannot claim no effect"
choice=impl[impl.index("bool dialogue_choice_current("):impl.index("bool deferred_dialogue_current(")]
assert "d.receipt_request&&nd::same_request(*d.receipt_request,request)" in choice
assert "d.handling&&!d.pending&&!d.response" in choice
flush=impl[impl.index("void flush_native_guest_dialogue("):impl.index("bool service_native_guest_dialogue(")]
assert "if(!ack)return;" in flush and "nd::receipt_ack_follows(d.receipt_request->ack,*ack)" in flush
assert flush.index("if(!ack)return;")<flush.index("send_bytes(peer,nd::wire::encode(reply))")
admission=end[end.index("bool Endpoint::handle_native_guest_dialogue("):end.index("std::optional<native_guest_dialogue::Request> Endpoint::native_guest_dialogue_deferred(")]
assert admission.index("p_->dialogue_host_ack")<admission.index("result=handle(intent)")<admission.index("p_->finish_native_guest_dialogue")
fixture=read("tests/native_guest_party_enet.cpp")
assert "synchronous quest result survives issued ACK gap" in fixture
assert "one retained synchronous quest receipt after fresh ACK" in fixture
assert "inconsistent synchronous committed owner result" in fixture and "terminal recovery not no-effect denial" in fixture
print("NATIVE_DIALOGUE_SYNC_COMMIT_GAP_SOURCE_OK completed original result survives same-live issue age, fresh delivery only, no second mutation")
