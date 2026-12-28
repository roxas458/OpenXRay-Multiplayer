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
assert 'req.saved_member?client_.begin_saved(' in s and 'if(!req.saved_member&&!invite.complete())' in s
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
print('REMOTE_JOIN_FLOW_SOURCE_OK explicit masked invite, exact offer/auth/content/staging, no gameplay grant')
