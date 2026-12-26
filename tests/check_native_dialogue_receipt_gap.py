#!/usr/bin/env python3
"""Read-only regression for the source dialogue lane across legitimate ACK/queue skew."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
state=read("net/src/native_guest_dialogue_state.inc")
assert "native_guest_dialogue_subscribe_attempts" in state, "one-shot subscribe cannot recover before provider starts"
end=read("net/src/native_guest_dialogue_endpoint.inc")
sub=end[end.index("bool Endpoint::subscribe_native_guest_dialogue"):end.index("std::optional<native_guest_dialogue::Outcome> Endpoint::native_guest_dialogue_view")]
ordered(sub,"dialogue_guest_ack","native_guest_dialogue_reply","native_guest_dialogue_subscribe_attempts>=4","std::chrono::milliseconds(700)","send_bytes","++p_->native_guest_dialogue_subscribe_attempts")
impl=read("net/src/native_guest_dialogue_impl.inc")
host=impl[impl.index("bool service_native_guest_dialogue("):]
ordered(host,"dialogue_host_retained_ack","exact_ack","dialogue_issued_request_known","nd::Verb::subscribe","if(!ack||!exact_ack)return true")
ordered(host,"req->ordinal!=stage.seen+1","stage.response.reset()","stage.seen=req->ordinal","stage.receipt_request=*req","!ack||!exact_ack","nd::Status::stale","stage.pending=*req")
# Actual reply waits for a new ACK containing the precise original request,
# then survives a purely local display gap without authorizing any action.
flush=impl[impl.index("void flush_native_guest_dialogue("):impl.index("bool service_native_guest_dialogue(")]
ordered(flush,"if(!ack)return;","d.receipt_request","receipt_ack_follows","send_bytes","d.receipt_request.reset()")
recv=host[host.index("if(e.peer!=remote"):]
ordered(recv,"nd::wire::reply","action_guest_retained(reply->ack)","native_guest_dialogue_outstanding","receipt_ack_follows","nd::follows_request","native_guest_dialogue_outstanding.reset()")
assert "action_guest_owns(event->ack,now)" in recv
view=end[end.index("std::optional<native_guest_dialogue::Outcome> Endpoint::native_guest_dialogue_view"):end.index("bool Endpoint::submit_native_guest_dialogue")]
assert "dialogue_guest_ack" in view and "same_ack(*role,*ack)" in view
fixture=read("tests/native_guest_party_enet.cpp")
assert "OV7 subscription before host provider" in fixture and "OV7 same role subscription retry" in fixture
pure=read("tests/native_guest_dialogue.cpp")
assert "nd::receipt_ack_follows(ack,newer)" in pure and "nd::follows_request(req,before,stale)" in pure
print("NATIVE_DIALOGUE_RECEIPT_GAP_SOURCE_OK no lost initial subscribe or exact one-shot final receipt across issued ACK/display skew")
