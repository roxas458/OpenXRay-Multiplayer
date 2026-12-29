"""Remote native journal row runs, source-only audit of typed atomic delivery."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
core=read("core/include/oxrmp/journal.hpp")
mirror=read("core/include/oxrmp/observer_journal.hpp")
wire=read("core/include/oxrmp/remote_native_journal.hpp")
net=read("net/src/checkpoint_native_journal_impl.inc")
ordered(core,"journal_run_max=8","bool valid_journal_run","rows.empty()","rows.size()>journal_run_max",
        "valid_journal_piece(p)","p.index!=first.index+i","p.level!=first.level","p.revision!=first.revision","p.epoch!=first.epoch",
        "bool append_run","valid_journal_run(rows)","pending_.revision!=first.revision","first.index!=work_.size()",
        "rows.size()>std::size_t(pending_.count-pending_.suffix)-work_.size()","for(const auto& row:rows)work_.push_back(row.row);","return finish();")
ordered(mirror,"bool apply_run","scope_","bootstrap::same","bound.token==token","UINT32_MAX-rows.size()",
        "sequence!=sequence_+1","receiver_.append_run","sequence_+=std::uint32_t(rows.size())")
ordered(wire,"rows=3","std::vector<JournalPiece> run","f.op==Op::rows","f.journal","valid_journal_run(f.run)",
        "f.serial<=UINT32_MAX-f.run.size()+1","f.run.front().epoch==f.ack.scope.world","host_to_guest","Op::rows",
        "limit=checkpoint_transfer::packet_limit","f.op==Op::rows","journal_wire::encode_packet",
        "c::Reader rows{r.d,data}","journal_wire::decode_packet","m->kind!=Kind::journal_row","valid(f)","canonical.size()")
ordered(net,"checkpoint_journal_send","bulk_room(peer,payload.size()+32)","rj::Op::rows","probe_scene_room","grant.sign",
        "service_checkpoint_journal","packet->op!=rj::Op::subscribe","grant->verify(ra::Direction::guest_to_host",
        "grant->verify(ra::Direction::host_to_guest","local.journal_mirror.apply_run")
ordered(net,"if(cursor.pos<end)","journal_run_max","for(","rj::Op::rows","packet.run.push_back",
        "rj::wire::payload(packet).empty()","checkpoint_journal_send","if(!sent){blocked=transport.journal_room_blocked=true;continue;}","transport.journal_sequence+=",
        "cursor.pos+=","cursor.sent=std::move(cursor.active)")
print("CHECKPOINT_JOURNAL_RUN_SOURCE_OK contiguous exact signed bounded row runs and atomic revision visibility")
