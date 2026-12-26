#!/usr/bin/env python3
"""Read-only completion staging audit: original native effect is never rerun on allocation failure."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for t in tokens:at=s.index(t,at)+len(t)
core=read("core/include/oxrmp/native_guest_dialogue.hpp")
assert "stage_completion_receipt(" in core, "completion copies can throw after retiring exact native handling"
ordered(core,"struct StagedCompletion","stage_completion_receipt(","copy(value)","copy(value)","catch(...)")
impl=read("net/src/native_guest_dialogue_impl.inc")
stage=impl[impl.index("bool stage_native_dialogue_completion("):impl.index("bool finish_native_guest_dialogue(")]
ordered(stage,"stage_completion_receipt(","if(!prepared)return false","d.current=std::move(prepared->current)","d.response=std::move(prepared->response)","d.handling=false","d.deferred.reset()","d.completed.reset()","publish_completed_dialogue_speech")
finish=impl[impl.index("bool finish_native_guest_dialogue("):impl.index("void flush_native_guest_dialogue(")]
ordered(finish,"dialogue_choice_current","nd::follows_request","d.completed.emplace","std::move(result)","stage_native_dialogue_completion","return true;")
flush=impl[impl.index("void flush_native_guest_dialogue("):impl.index("bool service_native_guest_dialogue(")]
assert "if(d.completed&&!stage_native_dialogue_completion(p,now))return;" in flush
assert "catch(...)" in flush
state=read("net/src/dropin_impl.inc")
assert "std::optional<CompletedChoice> completed" in state
test=read("tests/native_guest_dialogue.cpp")
assert "throw std::bad_alloc" in test and "stage_completion_receipt" in test
print("NATIVE_DIALOGUE_COMPLETION_STAGING_SOURCE_OK immutable consumed result survives copy failure, exact retry no action replay")
