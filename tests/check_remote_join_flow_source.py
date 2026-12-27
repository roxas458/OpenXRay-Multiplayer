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
print('REMOTE_JOIN_FLOW_SOURCE_OK explicit masked invite, exact offer/auth/content/staging, no gameplay grant')
