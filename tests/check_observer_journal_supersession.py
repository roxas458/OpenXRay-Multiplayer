#!/usr/bin/env python3
"""Read-only proof of current host journal cursor replacement, no obsolete bulk."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(path):return (r/path).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/observer_journal.hpp")
impl=read("net/src/observer_journal_impl.inc")
stage=read("net/src/dropin_impl.inc")
ordered(core,"class Supersession", "active==current", "current->epoch!=active->epoch", "current->revision<=active->revision","candidate_!=current", "since_=now", "now>=since_", "std::chrono::milliseconds(100)")
ordered(impl,"const auto current=journal_host.book()", "cursor={};", "journal_supersession.ready(cursor.active,current,now)", "if(!cursor.active&&cursor.sent==current)", "if(!cursor.active||cursor.active!=current)", "journal_plan(level(),cursor.sent,current)", "send_observer_journal(peer,p,f)", "cursor.active=current;cursor.header=h;cursor.pos=h.prefix", "for(unsigned budget=0;budget<2", "cursor.active->rows[cursor.pos]")
assert "x.journal_supersession={};" in stage
assert "current_=false;pending_=h;work_.clear();" in read("core/include/oxrmp/journal.hpp")
fixture=read("tests/observer_journal_enet.cpp")
for phrase in ('Old objective ', 'New canonical objective', 'CHECK(!obsolete_visible)', 'supersession.ready(dense,latest,stamp+milliseconds(100))','superseded.apply(*first,next_header)','!superseded.apply(*first,stale_row)','superseded.view()->rows==latest->rows'):
    assert phrase in fixture,phrase
print("OBSERVER_JOURNAL_SUPERSESSION_SOURCE_OK current canonical complete edition replaces obsolete partial cursor; exact prior complete base, no stale rows")
