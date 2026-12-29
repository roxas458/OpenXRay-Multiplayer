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
        "bool Endpoint::connect_checkpoint_transfer(","connect_with_data(port,internal,ip,ct::capability,ct::channel_count,true)","checkpoint_only=true",
        "checkpoint_transfer_selection(","checkpoint_client_current","authorize_checkpoint_transfer(","ct::same(selected,*p_->checkpoint_selected)",
        "observed!=selected.content","checkpoint_binding(credential->binding()","make_unique<ra::Guest>","auth->hello(")
ordered(endpoint,"bool Endpoint::publish_checkpoint_transfer(","checkpoint_revoke()","native_source.alive()","valid_base(target,base)","ct::valid_header(*image)","ct::fingerprint(","checkpoint_digest::sha256(","checkpoint_source.emplace")
ordered(wire,"checkpoint_select(","checkpoint_source_current()","ct::world_matches","Basis::checkpoint_bound","ct::wire::selection",
        "checkpoint_host_frame(","frame->op==ra::Op::hello","checkpoint_approved","checkpoint_binding","make_unique<ra::Host>","row.auth->challenge",
        "row.auth->confirm","checkpoint_host_grant","reserve_checkpoint_member","Phase::authenticated")
ordered(wire,"checkpoint_guest_frame(","ct::world_matches","checkpoint_phase=ct::Phase::selected","checkpoint_guest_auth->finish","checkpoint_guest_grant()","checkpoint_signed_receive",
        "frame->op==ct::Op::begin","checkpoint_size::valid_image(total)","reserve(static_cast<std::size_t>(total))","frame->op==ct::Op::end","ct::valid_header",
        "checkpoint_receive_receipt!=checkpoint_selected->offer.base.receipt","checkpoint_receive_hash.finish()!=checkpoint_selected->digest","checkpoint_image=std::move",
        "grant->sign(ra::Direction::guest_to_host","Phase::verified","frame->op==ct::Op::confirmed","Phase::complete","frame->op==ct::Op::pulse","checkpoint_live->live()")
ordered(wire,"bool checkpoint_host_row_current(","ct::hard_timeout","bool service_checkpoint_transfer(","checkpoint_host_row_current(e.peer,found->second,Clock::now())")
ordered(wire,"void flush_checkpoint_transfer(","checkpoint_source_current()","checkpoint_revoke()","checkpoint_host_row_current(peer,row,now)","checkpoint_host_grant","ct::Op::begin",
        "budget<6","ct::chunk_bytes","checkpoint_signed_chunk(","if(!sent)break;row.offset+=size;","ct::Op::end","ct::Op::confirmed")
# Borrowed ENet chunks share one exact, fixed-width OT1 decoder. Nothing
# in the guest chunk path materializes Data, rewrites signed bytes or keeps
# a pointer into ENet storage after dispatch. Only the image owns a copy.
borrow=core[core.index("inline std::optional<ChunkView> chunk_view("):core.index("inline std::optional<Data> decode(")]
ordered(borrow,"prefix(d,n)","n<signed_header+","n>packet_limit","Op::chunk","r.token()","r.get(8)","r.get(8)","r.get(2)","r.n!=size+","c::token_ok","valid_chunk_size","std::copy","checkpoint_digest::valid")
assert "Bytes " not in borrow and ".assign(" not in borrow
fast=wire[wire.index("bool checkpoint_guest_chunk("):wire.index("bool checkpoint_guest_frame(")]
ordered(fast,"ct::wire::chunk_view(d,n)","checkpoint_guest_grant()","ct::Phase::receiving","frame->token==checkpoint_selected->offer.token",
        "checkpoint_received_serial==UINT64_MAX","frame->serial!=checkpoint_received_serial+1","frame->offset!=checkpoint_received_bytes",
        "checkpoint_received_bytes>=total","frame->size!=expected","grant->verify(ra::Direction::host_to_guest,frame->serial,d,n-frame->tag.size(),frame->tag)",
        "checkpoint_receive_hash.update","checkpoint_receive_receipt","checkpoint_receiving->insert","checkpoint_received_bytes+=expected","checkpoint_received_serial=frame->serial")
assert all(s not in fast for s in ("wire::payload(","wire::decode(","ct::Data ",".assign("))
ordered(wire,"bool checkpoint_guest_frame(","!checkpoint_selected","ra::pairing::wire::prefix(d,n)","!checkpoint_guest_auth","Op::chunk","return checkpoint_guest_chunk(d,n)","ct::wire::decode(d,n)")
# Backpressure on a slow connection must not allocate/copy even one chunk
# until its full reliable span is admissible. Commit offset/serial after ENet.
chunk=wire[wire.index("bool checkpoint_signed_chunk("):wire.index("bool checkpoint_signed_receive(")]
ordered(chunk,"row.phase!=ct::Phase::receiving","row.serial==UINT64_MAX","!bulk_room(peer,ct::wire::signed_header+size+32,ReliableUse::isolated_checkpoint_image)","return true;",
        "ct::wire::chunk_payload(","checkpoint_send_ready(")
# Only the authenticated image sender may use the wider reservation. The
# pinned ENet default MTU is 1392. These are queue bounds, not LAN timings.
assert wire.count("ReliableUse::isolated_checkpoint_image")==1
ordered(host,"ReliableUse use=ReliableUse::mixed_gameplay","if(!peer","!encoded)return false",
        "tail-c->reliableSequenceNumber","include(peer->sentReliableCommands)",
        "include(peer->outgoingSendReliableCommands)","use==ReliableUse::isolated_checkpoint_image?48u:",
        "use==ReliableUse::native_proof&&encoded<=512u?40u:32u",
        "limit=span_bytes/peer->mtu","payload=peer->mtu-64u","commands=1+(encoded-1)/payload",
        "span<=limit&&commands<=limit-span")
ordered(wire,"void flush_checkpoint_transfer(","checkpoint_host_row_current(peer,row,now)",
        "checkpoint_host_grant(row)","row.phase==ct::Phase::authenticated","row.phase=ct::Phase::receiving",
        "row.phase==ct::Phase::receiving","budget<6","checkpoint_signed_chunk(")
def capacity(mtu,window,packet=4096+54+32):
    return (window//mtu)//(1+(packet-1)//(mtu-64))
assert capacity(1392,32*1024)==5 and capacity(1392,48*1024)==8
for mtu in range(576,4097):
    n=capacity(mtu,48*1024)
    assert n>=capacity(mtu,32*1024)>0
    assert n*(4096+54+32)<=48*1024 # leaves 16 KiB for control/fragments
ready=wire[wire.index("bool checkpoint_send_ready("):wire.index("bool checkpoint_signed_send(")]
ordered(ready,"grant.sign(ra::Direction::host_to_guest","ct::wire::append_tag(","send_bytes(peer,body)","++row.serial","sent=true")
assert "ct::wire::encode" not in ready and "Bytes part(" not in wire
# At ordinary load, exact small OT acknowledgments and OR feedback need
# room for the next signed control packet, even with bulk pending ahead.
# No out-of-order bypass, no window increase for general traffic or images.
receipt=wire[wire.index('bool checkpoint_signed_send('):wire.index('bool checkpoint_signed_chunk(')]
ordered(receipt,'ct::wire::payload(frame)','const bool receipt=','op==ct::Op::pulse',
        'op==ct::Op::native_confirmed','op==ct::Op::load_rechecked',
        'bulk_room(peer,body.size()+32,receipt?ReliableUse::native_proof:ReliableUse::mixed_gameplay)',
        'checkpoint_send_ready(')
assert 'ct::Op::chunk' not in receipt and 'ct::Op::native_link_piece' not in receipt
guest=wire[wire.index('bool checkpoint_guest_signed_send('):wire.index('bool checkpoint_guest_chunk(')]
ordered(guest,'checkpoint_selected','checkpoint_image','checkpoint_sent_serial==UINT64_MAX','ct::wire::payload(frame)',
        'body.empty()||!bulk_room(remote,body.size()+32,ReliableUse::native_proof)',
        'grant.sign(ra::Direction::guest_to_host','send_bytes(remote,ct::wire::encode(frame))','++checkpoint_sent_serial')
ordered(wire,'bool flush_checkpoint_native_guest(','native.current(now)','native.heartbeat+std::chrono::milliseconds(500)',
        'bulk_room(remote,ct::wire::signed_header+32,ReliableUse::native_proof)',
        'checkpoint_guest_signed_send(ct::Op::native_keepalive,*grant)','native.heartbeat=Clock::now()')
def room(mtu,span,size,use):
    limit=(48 if use=='image' else 40 if use=='proof' and size<=512 else 32)*1024//mtu
    return span<=limit and 1+(size-1)//(mtu-64)<=limit-span
for mtu in range(576,4097):
    full=32*1024//mtu
    assert not room(mtu,full,86,'mixed')
    # One small receipt fits even at the full ordinary span.
    assert room(mtu,full,86,'proof')
    assert not room(mtu,full,513,'proof') # cap prevents an oversized use
    assert not room(mtu,40*1024//mtu,86,'proof')
    assert room(mtu,0,4182,'image')

ordered(core,"inline Bytes chunk_payload(","valid_chunk_size(","signed_prefix(","out.insert(")
ordered(core,"inline bool append_tag(","checkpoint_digest::valid(tag)","out.insert(")
assert "checkpoint_signed_chunk(" in wire[wire.index("void flush_checkpoint_transfer("):]
assert "bulk_room(peer,body.size()+32,receipt?ReliableUse::native_proof:ReliableUse::mixed_gameplay)" in wire and "grant.sign(ra::Direction::host_to_guest" in wire and "grant.verify(direction" in wire
ordered(host,"if(p_->checkpoint_only){","checkpoint_client_current(poll_at)","service_checkpoint_transfer","flush_checkpoint_transfer","never ordinary/OB/OV dispatch", "if(p_->dropin&&!p_->server")
assert "request_native_guest_role" not in wire and "std::filesystem" not in wire and "std::filesystem" not in endpoint
assert "current_prepared_guest_transport" not in endpoint
assert 'std::strcmp(ip,"127.0.0.1")' in read("net/src/dropin_endpoint.inc")
assert "source.retire()" in read("tests/checkpoint_transfer_enet.cpp") and "checkpoint_receive_hash.finish()!=checkpoint_selected->digest" in wire
print("CHECKPOINT_TRANSFER_SOURCE_OK dedicated authenticated preflight, exact bounded immutable image, no path or Ready, live revocation")
