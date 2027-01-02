#!/usr/bin/env python3
"""Pair exact manifest/proof once per source check; no weakening of live identity."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16'
rt=(a/'party_rollback_runtime.inc').read_text()
host=(a/'remote_checkpoint_host.hpp').read_text()
assert 'std::optional<HostPackageProof> host_package_proof()' in rt
body=rt.split('std::optional<HostPackageProof> host_package_proof()',1)[1].split('std::optional<save_world_witness::Proof> host_world_proof()',1)[0]
assert body.count('host_local_package()')==1
for key in ('m->base==r.proof->base','m->campaign!=r.proof->campaign','host_writer_scope()','HostPackageProof{'):
    assert key in body
source=host.split('bool source_current()const noexcept',1)[1].split('bool new_admission_current()',1)[0]
assert source.count('host_live_package_proof(&root_)')==1
assert 'host_local_package()' not in source and 'host_world_proof()' not in source and 'host_package_directory()' not in source
for key in ('dropin_local::same(', 'source_->base','source_->campaign','native::connection_epoch()','actions_blocked()','host_live_package_proof(&root_)'):
    assert key in source
# Active mutations still perform a fresh proof. Remove only redundant
# disk calls inside ONE proof, never reuse a prior frame's authorization.
# Repeated questions within one engine frame share the passed proof, while
# the native identity witness is re-read every time.
assert 'proven_frame_==Device.dwFrame&&party_rollback::host_live_package_memory_current(*source_,root_))return true;' in source
assert 'proven_frame_=UINT32_MAX;' in source and 'if(exact)proven_frame_=Device.dwFrame;' in source
assert source.index('actions_blocked()')<source.index('proven_frame_==Device.dwFrame')<source.index('host_live_package_proof(&root_)')
active=rt.split('std::optional<dropin_local::Manifest> package_current(',1)[1].split('save_world_witness::Scope read_writer_scope(',1)[0]
assert active.count('host_package_directory()')==1
for key in ('expected_directory&&directory!=*expected_directory','loaded_lineage.id!=r.package->campaign',
            'seeded_exact(directory,r.package->campaign)','host_epoch_current(directory,ctx.world)',
            'r.package->base.epoch!=ctx.epoch','r.package->base.level!=ctx.level','r.package->world==ctx.world'):
    assert key in active
resolved=(a/'remote_host_campaign.hpp').read_text().split('inline std::optional<Package> resolve(',1)[1].split('// Called only by',1)[0]
for key in ('detail::root(saves,false)','cache_detail::private_directory(folder,true)','cache_detail::private_directory(transfer,true)',
            'io::separate(transfer,saves)','exact_scope(folder,expected)','seeded_exact(transfer,campaign)'):
    assert key in resolved
assert 'dropin_local::marker(transfer)' not in resolved
seed=(a/'dropin_local_package.hpp').read_text().split('inline bool seeded_exact(',1)[1].split('inline bool claim(',1)[0]
assert seed.count('marker(dir)')==1 and seed.count('io::read(')==1
assert 'expected==Guid{}||marker(dir)!=expected' in seed and '*claim==format::id(expected)' in seed
print('HOST_LIVE_SOURCE_COST_OK one fresh protected directory and same-GUID marker/claim proof per active engine frame; no cross-frame cache')

# Actual user regression: their host frame heartbeat collapsed while a
# listener had reserved credentials but zero inbound peer traffic. The
# formerly unconditional per-frame source checks performed shell folder,
# Windows ACL, scope, manifest and lineage disk checks several times.
def part(text,begin,end):
    return text.split(begin,1)[1].split(end,1)[0]
memory=part(rt,'bool host_live_package_memory_current(','// Only an actual host listener failure')
for key in ('loaded_registry_bad','loaded_lineage.id!=exact.campaign','dropin_local::same(*r.package,exact)',
            'native::session_ready()','native::sync_members().empty()','read_writer_scope(true)','owner.valid()',
            'owner.actor==0','exact.base.epoch==owner.epoch','exact.base.level==owner.level','exact.world==owner.world',
            'host_epoch_current(directory,owner.world)','exact.base==r.proof->base','exact.campaign==r.proof->campaign',
            'r.proof->data->party==owner'):
    assert key in memory
for disk in ('host_package_directory(', 'package_current(', 'dropin_local::marker(', 'dropin_local::seeded(', 'remote_host_campaign::resolve('):
    assert disk not in memory
absence=part(host,'bool empty_transport()const noexcept','bool poll_source_current(')
for key in ('state_==HostState::offering','listener_life_->mark().alive()','source_life_->mark().alive()',
            'native::remote_checkpoint_listener_current','native::remote_load_no_guests()'):
    assert key in absence
ep=(r/'net/src/checkpoint_native_load_vote_endpoint.inc').read_text()
no_guests=part(ep,'bool Endpoint::checkpoint_native_no_guests()const noexcept','std::optional<remote_native_load_vote::State>')
for key in ('!p_->members.empty()','!p_->probes.empty()','!p_->checkpoint_peers.empty()','checkpoint_load_vote_controls_clear',
            'ENET_PEER_STATE_DISCONNECTED','disconnected(p_->host)','disconnected(p_->checkpoint_listener)'):
    assert key in no_guests
poll=part(host,'bool poll_source_current(','void close(HostState result)')
for key in ('state_==HostState::checking||empty_transport()','if(!idle){last_idle_disk_check_={};return source_current();}',
            'connection_!=native::connection_epoch()','party_rollback::actions_blocked()','host_live_package_memory_current(*source_,root_)',
            'now>=last_idle_disk_check_','now-last_idle_disk_check_<std::chrono::seconds(1)',
            'if(!source_current())return false;','last_idle_disk_check_=Clock::now()'):
    assert key in poll
assert poll.index('host_live_package_memory_current')<poll.index('idle_hits')
closing=part(host,'void close(HostState result)','bool disk_available()')
assert 'last_idle_disk_check_={}' in closing and 'proven_frame_=UINT32_MAX' in closing
# No unknown or known peer may use the idle witness to admit a body,
# copy a credential or mutate a peer's state. UI only avoids reads when
# the exact endpoint itself has returned an empty observation.
tick=part(host,'void tick()noexcept','// Called only on an explicit local copy action.')
assert 'poll_source_current(tick_time)' in tick
assert tick.index('if(!waiting)startup_.clear()')<tick.index('startup_.begin(')
assert 'else if(mounted_&&party_rollback::menu_host_package_requested()&&new_admission_current()' in tick
assert 'native::pump_remote_checkpoint_listener' in tick and 'mounted_->current(scene_)' in tick
pending=part(host,'unsigned waiting_for_native_owner()const noexcept','#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)')
assert 'return waiting&&source_current()?waiting:0' in pending
owner=part(host,'template<class Visitor>bool visit_native_owner(','unsigned prepared_member_sources()')
assert 'empty_transport()||!source_current()' in owner and 'native::visit_remote_native_owner' in owner
pair=part(host,'std::vector<remote_member_auth::PairingRequest> pending_ip_joins()const','bool approve_ip_join(')
assert 'if(!pending.empty()&&!source_current())return {}' in pair
for begin,end,required in (
    ('bool add_invitation(', 'bool ip_auto_approval()', 'new_admission_current()'),
    ('bool approve_ip_join(', 'bool decline_ip_join(', 'new_admission_current()'),
    ('bool decline_ip_join(', 'unsigned invitation_index()', 'source_current()'),
    ('std::optional<std::string> invitation(', 'void invitation_copied(', 'source_current()'),
):
    assert required in part(host,begin,end)
# A model of the exact timing branch: 120 idle polls per second, including
# duplicate menu/Level calls, spend at most one protected proof per second;
# connected/uncertain peers always re-read, and changed native identity wins
# even inside the interval. This is a source schedule check, not a benchmark.
last=None;checks=0
def sample(t,empty,identity=True,on_disk=True):
    global last,checks
    if not empty:
        last=None;checks+=1;return on_disk
    if not identity:return False
    if last is not None and 0<=t-last<1000:return True
    checks+=1
    if not on_disk:return False
    last=t;return True
for t in range(0,5000):
    assert sample(t,True)
assert checks==5
assert not sample(5001,True,False)
assert not sample(5002,False,on_disk=False) and checks==6
assert sample(5003,True) and checks==7
print('HOST_IDLE_LISTENER_SOURCE_OK exact empty transport bounded protected reads, immediate native invalidation and full connected/mutation proof')
