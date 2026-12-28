"""Source-only check of the dedicated authenticated native image transport."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/checkpoint_transfer.hpp")
digest=read("core/include/oxrmp/checkpoint_digest.hpp")
endpoint=read("net/src/checkpoint_transfer_endpoint.inc")
wire=read("net/src/checkpoint_transfer_impl.inc")
host=read("net/src/endpoint.cpp")
ordered(core,"constexpr std::size_t chunk_bytes=4096","fingerprint(","valid_header(","offer_ok(","Basis::checkpoint_bound","verify_image(","image.size()==o.base.byte_count","valid_header(image)","fingerprint(image.data()","sha256(image.data()","auth_content(","s.digest.data()","s.content.data()","class Completed","friend class ::oxrmp::Endpoint","bool live()")
ordered(digest,"class Sha256","void block(","bool update(","Digest finish()","Digest sha256(")
ordered(endpoint,"bool Endpoint::listen_checkpoint_transfer(","credential->role()!=ra::Role::host","!credential->durable()","listen_impl(","checkpoint_only=true","self=0","session.reset()",
        "bool Endpoint::connect_checkpoint_transfer(","connect_with_data(port,internal,ip,ct::capability,ct::channel_count)","checkpoint_only=true",
        "checkpoint_transfer_selection(","checkpoint_client_current","authorize_checkpoint_transfer(","ct::same(selected,*p_->checkpoint_selected)",
        "observed!=selected.content","checkpoint_binding(credential->binding()","make_unique<ra::Guest>","auth->hello(")
ordered(endpoint,"bool Endpoint::publish_checkpoint_transfer(","checkpoint_revoke()","native_source.alive()","valid_base(target,base)","ct::valid_header(*image)","ct::fingerprint(","checkpoint_digest::sha256(","checkpoint_source.emplace")
ordered(wire,"checkpoint_select(","checkpoint_source_current()","ct::world_matches","Basis::checkpoint_bound","ct::wire::selection",
        "checkpoint_host_frame(","frame->op==ra::Op::hello","checkpoint_approved","checkpoint_binding","make_unique<ra::Host>","row.auth->challenge",
        "row.auth->confirm","checkpoint_host_grant","reserve_checkpoint_member","Phase::authenticated")
ordered(wire,"checkpoint_guest_frame(","ct::world_matches","checkpoint_phase=ct::Phase::selected","checkpoint_guest_auth->finish","checkpoint_guest_grant()","checkpoint_signed_receive",
        "frame->op==ct::Op::begin","checkpoint_size::valid_image(total)","reserve(static_cast<std::size_t>(total))","frame->op==ct::Op::chunk",
        "frame->offset!=checkpoint_received_bytes","frame->bytes.size()!=expected","checkpoint_receive_hash.update","frame->op==ct::Op::end","ct::valid_header",
        "checkpoint_receive_receipt!=checkpoint_selected->offer.base.receipt","checkpoint_receive_hash.finish()!=checkpoint_selected->digest","checkpoint_image=std::move",
        "grant->sign(ra::Direction::guest_to_host","Phase::verified","frame->op==ct::Op::confirmed","Phase::complete","frame->op==ct::Op::pulse","checkpoint_live->live()")
ordered(wire,"bool checkpoint_host_row_current(","ct::hard_timeout","bool service_checkpoint_transfer(","checkpoint_host_row_current(e.peer,found->second,Clock::now())")
ordered(wire,"void flush_checkpoint_transfer(","checkpoint_source_current()","checkpoint_revoke()","checkpoint_host_row_current(peer,row,now)","checkpoint_host_grant","ct::Op::begin",
        "budget<6","ct::chunk_bytes","checkpoint_signed_chunk(","if(!sent)break;row.offset+=size;","ct::Op::end","ct::Op::confirmed")
# Backpressure on a slow connection must not allocate/copy even one chunk
# until its full reliable span is admissible. Commit offset/serial after ENet.
chunk=wire[wire.index("bool checkpoint_signed_chunk("):wire.index("bool checkpoint_signed_receive(")]
ordered(chunk,"row.serial==UINT64_MAX","!bulk_room(peer,ct::wire::signed_header+size+32)","return true;",
        "ct::wire::chunk_payload(","checkpoint_send_ready(")
ready=wire[wire.index("bool checkpoint_send_ready("):wire.index("bool checkpoint_signed_send(")]
ordered(ready,"grant.sign(ra::Direction::host_to_guest","ct::wire::append_tag(","send_bytes(peer,body)","++row.serial","sent=true")
assert "ct::wire::encode" not in ready and "Bytes part(" not in wire
ordered(core,"inline Bytes chunk_payload(","valid_chunk_size(","signed_prefix(","out.insert(")
ordered(core,"inline bool append_tag(","checkpoint_digest::valid(tag)","out.insert(")
assert "checkpoint_signed_chunk(" in wire[wire.index("void flush_checkpoint_transfer("):]
assert "bulk_room(peer,body.size()+32)" in wire and "grant.sign(ra::Direction::host_to_guest" in wire and "grant.verify(direction" in wire
ordered(host,"if(p_->checkpoint_only){","checkpoint_client_current(poll_at)","service_checkpoint_transfer","flush_checkpoint_transfer","never ordinary/OB/OV dispatch", "if(p_->dropin&&!p_->server")
assert "request_native_guest_role" not in wire and "std::filesystem" not in wire and "std::filesystem" not in endpoint
assert "current_prepared_guest_transport" not in endpoint
assert 'std::strcmp(ip,"127.0.0.1")' in read("net/src/dropin_endpoint.inc")
assert "source.retire()" in read("tests/checkpoint_transfer_enet.cpp") and "checkpoint_receive_hash.finish()!=checkpoint_selected->digest" in wire
print("CHECKPOINT_TRANSFER_SOURCE_OK dedicated authenticated preflight, exact bounded immutable image, no path or Ready, live revocation")
