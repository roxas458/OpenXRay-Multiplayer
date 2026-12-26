"""Exact managed Viewer typed-input ownership; no pending movement after solved handoff."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
viewer=(root/'adapters/openxray16/static_surface_native.inc').read_text()
owner=(root/'adapters/openxray16/persistent_guest_owner.inc').read_text()
ticket=(root/'adapters/openxray16/static_surface_ticket.hpp').read_text()
frame=viewer[viewer.index('void OnFrame()override'):viewer.index('void OnRender()override')]
assert frame.index('persistent_.frame(')<frame.index('persistent_.managed_frame(')<frame.index('persistent_.motion_receipt()')<frame.index('persistent_.send_motion(')
assert frame.index('wish=persistent_.neutral_observer_wish()')<frame.index('persistent_.send_motion(')<frame.index('send_observer_control(wish,grant_)')
assert 'if(managed_receipt)' in frame and 'persistent_.solved()' in frame
motion=owner[owner.index('std::optional<ManagedViewInput::Receipt> motion_receipt()'):owner.index('bool managed_frame(')]
assert 'managed()&&solved_current_&&last_solved_&&last_host_&&context(&level_)' in motion and 'own&&motion_receipt()' in motion
send=ticket[ticket.index('bool send_managed_motion('):ticket.index('NativeAckProgress acknowledge_native_role(')]
assert send.index('binding_still_current()')<send.index('native_guest_role_view(')<send.index('native_solved_body_view(')<send.index('submit_native_guest_motion(')
assert 'body->sequence!=solved.sequence' in send and 'role->sequence!=installed.sequence' in send
assert '||!current()' not in send and 'socket_->poll()' not in send
print("managed typed Viewer movement only after exact retained native ACK and solved body, old OC neutral")
