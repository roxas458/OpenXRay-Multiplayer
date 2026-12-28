"""Automatic common death rollback must not unload stock ALife after a rejected pinned read."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding="utf-8-sig")
def order(s,*xs):
    for x in xs:
        at=s.index(x)
        s=s[at+len(x):]
a="adapters/openxray16/"
recovery=read(a+"host_only_recovery.hpp")
order(recovery, "bool requires_pinned()","bool input_consumed()","engine_event_&&phase_==Phase::input")
order(recovery, "bool input(", "std::memcmp(", "return fail()", "phase_=Phase::input")
runtime=read(a+"party_rollback_runtime.inc")
order(runtime, "bool host_pinned_load_input_ok()", "!impl::observer_recovery.requires_pinned()||impl::observer_recovery.input_consumed()", "remote_manual->input_ok()")
order(runtime, "bool recovery_image(", "observer_recovery.requires_pinned()&&!observer_recovery.input(slot,bytes,n,tagged))return false",
      "remote_manual->pinned()&&!remote_manual->input(", "remote_save_retry.reset()", "managed_guest_attribution::begin_native_load()", "private_loaded.clear()")
patch=read("tools/patch_checkpoints.py")
order(patch, "recovery_image(save_name,stream->begin()", "host_pinned_load_input_ok()", "refusing stock unload", "return false;", "unload();", "reload(m_section)")
print("DEATH_INPUT_CONSUMED_OK failed pinned manual or automatic restore refuses destructive stock unload")
