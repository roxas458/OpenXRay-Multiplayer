#!/usr/bin/env python3
"""Read-only source check: exact OC feedback may precede its own reliable permit."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(path):return (r/path).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/observer_control.hpp")
impl=read("net/src/observer_control_impl.inc")
endpoint=read("net/src/observer_control_endpoint.inc")
ordered(core,"class FeedbackCrossing final", "bool stage(", "f.token==bound", "f.input.op!=Op::feedback", "!(current->key==permit.key)", "permit.window!=current->window+1", "permit.window!=1", "f.input.seq<=pending_->frame.input.seq", "pending_=Pending{f,now}", "confirm(", "pending_.reset()", "!(held.frame.input.permit==permit)", "now-held.at>=std::chrono::milliseconds(hold_ms)", "held.at")
ordered(impl,"void reset_observer_guest()", "observer_feedback_crossing.clear()", "if(op==Op::stop)", "observer_feedback_crossing.clear_for(k)", "if(op==Op::permit)", "observer_permit=f->input.permit", "observer_feedback_crossing.confirm", "observer_feedback_seq=promoted->sequence", "observer_view_at=promoted->observation->at", "if(op==Op::feedback)", "observer_feedback_crossing.stage")
assert "observer_guest_current(f->token,now)" in impl and "event.channelID!=((op==Op::move||op==Op::feedback)?2u:0u)" in impl
assert "return has_observer_control(verified)&&p_->observer_view" in endpoint
pending=impl.split("}else if(current||(!observer_permit&&!observer_guest_serial)){",1)[1].split("\n        }",1)[0]
assert "observer_permit=" not in pending and "observer_feedback_seq=" not in pending and "observer_view=" not in pending
fixture=read("tests/observer_control_codec.cpp")
assert "promoted->observation->at==at" in fixture and "promoted->sequence==8&&!promoted->observation" in fixture
assert "crossing.clear_for(first.input.permit.key)" in fixture
print("OBSERVER_FEEDBACK_CROSSING_SOURCE_OK one exact pending host feedback; actual ordered permit only, original receipt age, no new authority or old offer replay")
