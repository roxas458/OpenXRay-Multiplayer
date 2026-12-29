#!/usr/bin/env python3
"""Source-only regression: owner UI receipt flow cannot turn into native Ready."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'adapters/openxray16/remote_join_flow.hpp').read_text()
assert 'class InviteEntry' in s and 'volatile char*' in s and 'invite_chars=96' in s
assert 'class Flow' in s and 'owner_' in s and 'client_.authenticated(' in s and 'client_.content_matches(' in s
assert 'client_.start_import(' in s and 'client_.verified_import(' in s and 'client_.offer()' in s
assert 'Result::verified_only' in s and 'client_.stop()' in s
assert 'client_.join(' not in s and 'client_.load(' not in s and 'menu_session::select' not in s
assert 'req.saved_member?client_.begin_saved(' in s and '(!req.saved_member&&!req.ip_approval&&!invite.complete())' in s
assert 'progress.bytes>progress_' in s and 'absolute_ms' in s and 'idle_ms' in s
f=(r/'tests/remote_join_flow.cpp').read_text()
for token in ('wrong offer','changed content','cancel wipes','failed authentication'):
    assert token in f,token
assert 'oxrmp_remote_join_flow' in (r/'CMakeLists.txt').read_text()
# Cancel followed immediately by Join must wait non-blockingly for old
# disk workers. A second menu may not steal a completed, unconsumed receipt.
def order(text,*parts):
    at=0
    for part in parts:at=text.index(part,at)+len(part)
probe=(r/'adapters/openxray16/remote_join_probe.hpp').read_text()
mounted=(r/'adapters/openxray16/mounted_content_native.hpp').read_text()
order(probe,'class ImportJob','bool available()','live_&&live_->load','drained(work_)','void cancel(std::uint64_t id)','id==id_')
order(probe,'bool poll(std::uint64_t owner)','if(!world_id_)','!import_job().available()','!mc::world_job().available()',
      'world_id_=mc::world_job().start()','world_job().poll(world_id_)','connect_checkpoint_transfer')
order(probe,'if(!content_id_)','!mc::guest_job().available()','content_id_=mc::guest_job().start(level)')
order(probe,'std::optional<bool> start_import(','!import_job().available())return {};','import_job().start(')
for name in ['class WorldAsync final','class Async final']:
    block=mounted.split(name,1)[1].split('inline ',1)[0]
    order(block,'bool available()','!active_','drained(work_)','void cancel(std::uint64_t id)','!id||id!=id_','active_=false',
          'id_==UINT64_MAX||!available()','std::async(')
order(s,'const auto imported=client_.start_import(','if(!imported)return;','if(!*imported)','advance(Result::staging')
assert 'mc::world_job().cancel(world_id_)' in probe and 'mc::guest_job().cancel(content_id_)' in probe
# The menu and both transport sides must agree on one bounded selection
# deadline. A slow local content scan followed by profile selection cannot
# restart the host's pre-authentication clock.
transport=(r/'net/src/checkpoint_transfer_impl.inc').read_text()
timing=r/'core/include/oxrmp/checkpoint_preflight_timing.hpp'
assert timing.is_file() and 'selected_timeout=std::chrono::seconds(120)' in timing.read_text()
assert transport.count('ct::selected_timeout')==2
order(s,'const bool selecting=','Result::checking_content','Result::authenticating','now-selected_at_>=selected_ms','now-advanced_>=idle_ms','selected_at_=now')
assert 'slow local content scan' in f and 'same selection deadline' in f
# 96 MiB at 96 KiB/s takes 1024 s: still advancing, inside the transport
# deadline, but the old independent 900 s title cap killed this valid join.
from re import search
wire_header=(r/'core/include/oxrmp/checkpoint_transfer.hpp').read_text()
timing_header=timing.read_text()
hard_minutes=search(r'hard_timeout\s*=\s*std::chrono::minutes\((\d+)\)',timing_header+'\n'+wire_header)
assert hard_minutes
hard_ms=int(hard_minutes.group(1))*60000
legacy_cap=search(r'absolute_ms\s*=\s*(\d+)',s)
if legacy_cap:
    menu_ms=int(legacy_cap.group(1))
else:
    assert 'absolute_ms=std::chrono::duration_cast<std::chrono::milliseconds>(checkpoint_transfer::hard_timeout).count()' in s
    assert 'hard_timeout=std::chrono::minutes(20)' in timing_header
    assert '#include "oxrmp/checkpoint_preflight_timing.hpp"' in wire_header
    menu_ms=hard_ms
transfer_ms=(96*1024*1024)//(96*1024)*1000
assert transfer_ms<hard_ms and transfer_ms<menu_ms, (transfer_ms, hard_ms, menu_ms)
assert menu_ms==hard_ms and 'now-started_>=absolute_ms' in s
assert 'slow sustained checkpoint transfer' in f
print('REMOTE_JOIN_FLOW_SOURCE_OK explicit masked invite, exact offer/auth/content/staging, no gameplay grant')
# MSVC's future shared state assigns the result: the verified receipt is
# deliberately move-construct-only. Move one unique owner over the worker
# boundary without making the immutable receipt assignable/copyable.
assert 'std::future<std::unique_ptr<cp::VerifiedImport>> work_' in probe
assert 'std::make_unique<cp::VerifiedImport>(std::move(*checked))' in probe
assert 'std::in_place,std::in_place,std::move(*checked)' in probe

# Interrupted authorized preflight must not discard the only freshly
# paired member key and initiate a second approval or admit stale bytes.
recovery=(r/'adapters/openxray16/checkpoint_preflight_recovery.hpp')
assert recovery.is_file(), "missing exact bounded preflight retry scope"
recovery=recovery.read_text()
order(s,'if(!client_.poll(owner_))','client_.retry_preflight(owner_)','offer_.reset()','progress_=total_=0','advance(Result::connecting,now)')
assert 'now-started_>=absolute_ms' in s
assert 'owner!=owner_||resume_required_||g_pGameLevel' in probe
for proof in ('checkpoint_transfer::valid','binding_same','bootstrap::same','std::array<bootstrap::Token','max_retries=3','std::chrono::seconds(2)','same_edition'):
    assert proof in recovery,proof
order(probe,'bool retry_preflight(','socket_->active()','recovery_.interrupt','socket_.reset()','invited_=false')
order(probe,'if(!socket_)','recovery_.may_connect','mounted_current(true)','connect_checkpoint_transfer')
for proof in ('recovery_.accept(*selected,credential_->binding())','recovery_.current(selected,credential_->binding())',
              'recovery_.arm(selected,credential_->binding())','socket_->authorize_checkpoint_transfer',
              'recovery_.clear()'):
    assert proof in probe,proof
for fixture in ('recovery.ip_starts==1','recovery.retries==1','unauth.retries==0','!scoped.accept(a,*member)','!scoped.interrupt(third)',
                'original.result()==R::timeout'):
    assert fixture in f,fixture
fixture=(r/'tests/checkpoint_transfer_enet.cpp').read_text()
order(fixture,'pair_reader.authorize_checkpoint_transfer(*pair_offer,content,paired,true)','pair_reader.close()','pair_reader.connect_checkpoint_transfer','recovered_pair_offer','!pair_reader.authorize_checkpoint_transfer(*pair_offer,content,paired,true)','pair_reader.authorize_checkpoint_transfer(*recovered_pair_offer,content,paired,true)')
print("REMOTE_PREFLIGHT_RECOVERY_SOURCE_OK same authorized member, fresh socket edition, exact immutable source, original deadline and bounded retries; no stale transfer bytes")
