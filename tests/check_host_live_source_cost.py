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
assert source.count('host_live_package_proof()')==1
assert 'host_local_package()' not in source and 'host_world_proof()' not in source
for key in ('dropin_local::same(', 'source_->base','source_->campaign','native::connection_epoch()','actions_blocked()','host_package_directory()'):
    assert key in source
print('HOST_LIVE_SOURCE_COST_OK one exact package/proof check instead of duplicate filesystem marker reads; identity checks retained')
