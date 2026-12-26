#!/usr/bin/env python3
"""Read-only exact issued motion/ACK crossing and bounded actual observation subscription checks."""
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def read(path):return (R/path).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/native_guest_motion_input.hpp")
role=read("net/src/native_guest_role_impl.inc")
host=read("net/src/native_guest_role_endpoint.inc")
game=read("net/src/native_guest_actor_endpoint.inc")
body=read("net/src/native_solved_body_endpoint.inc")
ticket=read("adapters/openxray16/static_surface_ticket.hpp")
state=read("net/src/native_guest_actor_state.inc")
ordered(core,"stage_before_ack(","issued.op!=native_guest_role::Op::grant","!exact_ack(f,issued)","f.ack_sequence<=ack_floor","f.ordinal<=seen_","before_ack_=Sample{f,received,{}}","confirm_ack(","ack.op!=native_guest_role::Op::acknowledge","ack.sequence<before_ack_->frame.ack_sequence","before_ack_.reset()","!exact_ack(candidate.frame,ack)","now-candidate.received_at>=companion_input::hold_ms","push(candidate.frame,candidate.received_at)")
pending=core.split("bool stage_before_ack(",1)[1].split("bool confirm_ack(",1)[0]
assert "seen_=" not in pending and "held_=" not in pending and "jump_at_=" not in pending
assert "retired_=true;sample_.reset();before_ack_.reset();jump_at_.reset();" in core
ordered(role,"if(!current||!host_role_live(e.peer,p,now)||!nr::follows(f->scope,*current))","native_guest_motion::exact_ack(*f,r.acknowledged->frame)","r.motion.push(*f,received)","f->ack_sequence<=r.ack_sequence","now-issued->at<native_guest_view_ttl","native_guest_motion::exact_ack(*f,issued->frame)","r.motion.stage_before_ack","f->sequence==issued->frame.sequence","r.acknowledged=*issued;r.ack_sequence=f->sequence;r.ack_at=now;","r.motion.confirm_ack")
ordered(host,"auto grant_scope=*current","body.sent->solved==*sample","nr::follows(body.sent->scope,*current)","grant_scope=body.sent->scope","const nr::Frame frame{nr::Op::grant,grant_scope")
ordered(game,"bool Endpoint::request_native_guest_game","native_guest_game_mirror.sequence()||p_->native_guest_game_attempts>=4","std::chrono::milliseconds(500)","++p_->native_guest_game_attempts")
ordered(host,"bool Endpoint::request_native_guest_role","native_guest_role_local->same(source)","native_guest_role_mirror.sequence()||p_->native_guest_role_attempts>=4","std::chrono::milliseconds(500)","Op::request","if(!p_->native_guest_role_requested)","++p_->native_guest_role_attempts")
ordered(body,"native_solved_body_attempts<4","ns::Op::subscribe","++p_->native_solved_body_attempts","native_solved_path_attempts<4","ns::Op::subscribe_path","++p_->native_solved_path_attempts")
assert "game_sent_=socket_->request_native_guest_game" in ticket and "if(sent)solved_body_sent_=socket_->request_native_solved_body" in ticket
for field in ("native_guest_game_attempts","native_guest_role_attempts","native_solved_body_attempts","native_solved_path_attempts"):
    assert field+"=0;" in state
print("NATIVE_MOTION_ACK_CROSSING_SOURCE_OK exact recent issued intent only, actual ACK promotion, unchanged original TTL/ordinal/edge, bounded same-owner subscribe retry and actual sent solved scope")
