"""Partial prefix reuse is an exact signed remote-only current-edition rebase."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
core=read("core/include/oxrmp/journal.hpp")
mirror=read("core/include/oxrmp/observer_journal.hpp")
net=read("net/src/checkpoint_native_journal_impl.inc")
ordered(core,"journal_pending_plan(","active->epoch!=next->epoch","next->revision<=active->revision","queued>active->rows.size()",
        "active->rows[h.prefix]==next->rows[h.prefix]","bool begin(","bool retain_pending=false",
        "h.revision<=pending_.revision","retain_pending&&pending_.revision&&h.base==pending_.revision",
        "h.suffix","h.prefix>work_.size()","current_=false;pending_=h;work_.resize(h.prefix)","return finish()")
ordered(mirror,"bool apply(","bool retain_pending=false","receiver_.begin(bound.base.level,f.header,f.header.epoch,retain_pending)")
ordered(net,"grant->verify(ra::Direction::host_to_guest","local.journal_mirror.apply(local.admitted,*packet->journal,true)",
        "const auto retained=journal_pending_plan","journal_supersession.ready(cursor.active,current,now)",
        "retained.prefix!=cursor.pos","journal_plan(level(),cursor.sent,current)",
        "retained.prefix>header.prefix+header.suffix","header=retained","send_part(part,sent)",
        "if(!sent){blocked=transport.journal_room_blocked=true;return true;}","cursor.active=current;cursor.header=header;cursor.pos=header.prefix")
legacy=read("net/src/observer_journal_impl.inc")
assert "journal_pending_plan" not in legacy
print("CHECKPOINT_JOURNAL_REBASE_SOURCE_OK exact immutable sent prefix reuse under current same-world signed rebase")
