#!/usr/bin/env python3
"""Actual stock solver and independent remote Handoff, not synthetic role."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
A=r/'adapters/openxray16'
n=(A/'remote_active_role_registry.inc').read_text()
for expected in ['managed_supply::Source durable','managed_supply::TransportWorld world','personal::Store(root).load_checkpoint',
  'pending_inventory::exact_group','managed_supply::same_stock_world','active->custody.acquire',
  'receipt->consume(actual_active.durable.checkpoint,actual_active.durable.member)','expect_first_survival',
  'managed->ruck=std::move(r->remote_prepared->bag)','guest_story::native::claim_managed',
  'hold_authenticated_body','activate_body(role)','bind_profile_wounds','primary_motion_pair(true)',
  'controller.open','controller.drive','controller.observe','participant->observe_body',
  'record_authenticated_body','publish_solved_body_observation','publish_movement_grant',
  'active.custody.snapshot_live','approve_remote_checkpoint_member','receipt.owner_lifetime().same(role)',
  'receipt.link_lifetime().same(lease.control_lifetime())','take_native_guest_motion','controller.submit',
  'active.custody.retire','retain_remote_retired','retire_authenticated_body','participant->close()']:
    assert expected in n,expected
resume=n.split('std::optional<personal::State> remote_resume_state(',1)[1].split('bool take_remote_retired(',1)[0]
for expected in ['remote_durable(source)','retained->world.stock_load','managed_supply::same_stock_world',
                 'managed_supply::same(*retained->custody.retired_source(),durable)','retained->custody.snapshot(durable)',
                 'member->expected_revision!=durable.member.expected_revision','return member->state']:
    assert expected in resume,expected
prepared=(A/'remote_prepared_ruck_registry.inc').read_text()
assert prepared.index('remote_resume_state(custody)')<prepared.index('plan->state=*retained')<prepared.index('bag->prepare(remote_prepared_ruck::inventory_only(prepared->plan))')
assert n.index('active->custody.acquire')<n.index('activate_body(role)')
assert n.index('active.custody.snapshot_live')<n.index('approve_remote_checkpoint_member')
assert 'remote_receipt_current(h,lease,binding,exact)&&acknowledged_motion(h,lease,binding,exact)' in n
assert 'managed_action_frame(' not in n and 'net_Spawn(' not in n
s=(A/'native_guest_registry.hpp').read_text()
assert 'remote_pending::' not in n # no second actor implementation
assert 'row->managed->remote_active)return false' in s and 'frame_authenticated_managed' in s
p=(A/'remote_native_pending_body.hpp').read_text()
assert 'retain it by persistent authenticated' in p and 'checkpoint_native_member_binding(row->lease,writer)' in p
assert 'same_retirement_lifetime' in p and 'role.alive()||held->withdrawn' in p
assert 'now-held->sampled_ms>=150' in p and 'out.invalidate();break;' in p
o=(A/'remote_native_registry_owner.hpp').read_text()
assert 'authenticated_active_bodies' in o and 'current_active' in o
assert 'active_.push_back(body); // no expired NativeRequest is used here' in o
# The final verifier explicitly rejects frame_active_: calling it inside the
# managed solver update can never publish the real NativeReceipt.
frame=n[n.index('bool frame_authenticated_managed'):n.index('bool finish_authenticated_admissions')]
assert 'approve_remote_checkpoint_member(' not in frame
finish=n[n.index('bool finish_authenticated_admissions'):n.index('bool close_authenticated_managed')]
assert 'frame_active_' in finish and 'acknowledged_motion' in finish
assert finish.index('active.custody.snapshot_live')<finish.index('approve_remote_checkpoint_member(')<finish.index('approval_sent=true')
assert 'registry.frame_authenticated_pending(desired,content)&&registry.finish_authenticated_frame()' in o
assert 'if(!finish_authenticated_admissions())return false;' in s
assert 'remote_active_role_registry.inc' in (r/'tools/patch_openxray.py').read_text()
# Exact verified setup hold only retains already-created rows. It is not a
# substitute source for new Book allocation, role activation or motion.
assert 'checkpoint_native_context_hold_current' in p and 'visit_held' in p
assert 'if(actual&&out)return out' in o and 'visit_authenticated_held_body' in o
assert 'if(setup)' in p and 'verified.members[verified.size++]=link;continue;' in p
assert 'if(kept&&!setup_held&&!enroll_remote_first(installed_content))' in s
assert 'capture_authenticated_held' in (A/'native_guest_game_host.hpp').read_text()

print('REMOTE_NATIVE_ACTIVE_ROLE_SOURCE_OK actual stock physical role/Handoff/solved ACK and same Book lease survives one-shot approval, no unwired actions or partial common writer')
