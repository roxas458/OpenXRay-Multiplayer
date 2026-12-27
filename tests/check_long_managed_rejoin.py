"""Read-only regression guard for long native same-party rejoin and exact V5 custody."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
a=root/'adapters/openxray16'
def text(n):return (a/n).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
retry=text('managed_rejoin.hpp')
assert 'class Retry final' in retry
assert 'std::optional<dropin_local::Manifest> newest_' in retry,'global retry cap burns a future destination'
for token in ('bootstrap::newer(fresh.base,newest_->base)','candidate_attempts_','total_attempts_','reject_candidate','same(*newest_,candidate)','pending_inventory::exact_group','Status::unavailable','GroupRead::retry'):
    assert token in retry,token
runner=text('static_surface_native.inc').split('class RejoinRunner final',1)[1].split('RejoinRunner& auto_rejoin()',1)[0]
ordered(runner,'managed_rejoin::candidate(', 'retry_.nominate(', 'returning_status(', 'GroupRead::retry','reject_candidate(', 'retry_.attempt(*actual,now)', 'probe_.require_candidate(', 'flow_.start(')
assert 'reset_attempt();return;' in runner and 'retry_.global_exhausted()' in runner
assert 'explicit_matches' not in runner
host=text('party_rollback_runtime.inc').split('void rejoin_export(',1)[1].split('bool host_recovery_key(',1)[0]
ordered(host,'host_export_ms','native::companion_authority().open()','observer_context(false,r.rejoin&&r.rejoin->authenticated_remote())','host_loaded_checkpoint()','!ctx||!loaded','private_owner_retired()','return;','prepare_arrival_rejoin(', 'host_save_started()', 'oxrmp_checkpoint(')
route=text('personal_route_carry.hpp').split('inline bool canonical_capture(',1)[1].split('inline bool image_valid(',1)[0]
for token in ('retains_wound_knowledge(y.state,x.state)','retains_condition_knowledge(y.state,x.state)','retains_metabolism_knowledge(y.state,x.state)','y.state.money&&!x.state.money'):
    assert token in route,token
print('LONG_MANAGED_REJOIN_SOURCE_OK bounded fresh candidate retries, exact host owner/reader and independent V5 route custody; no old token or starter')
