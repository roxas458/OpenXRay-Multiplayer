#!/usr/bin/env python3
"""One genuine new member after established campaign, new immutable native writer."""
from pathlib import Path
r=Path(__file__).resolve().parents[1];a=r/'adapters/openxray16'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)
core=(r/'core/src/personal_profile_store.cpp').read_text()
enroll=core.split('CheckpointResult Store::seal_closed_checkpoint_enroll(',1)[1].split('CheckpointResult Store::copy_closed_checkpoint(',1)[0]
order(enroll,'source.receipt==destination.receipt','first.expected_revision!=1','managed_recipe(StarterKit::managed_armed)','a.key.player()==first.key.player()', 'Guard lock', 'read_group(old', 'same_set(*actual,base)', 'complete.push_back(first)', 'fs::exists(fs::symlink_status(new_file))', 'prior->revision==1', 'same_set(*group,complete)', 'closed_members(root,campaign,approved,complete)', 'closed_members(root,campaign,approved,*actual)','publish_group(final,profile,campaign,destination,complete)', 'read_group(final', 'fs::exists(fs::symlink_status(new_file))','publish(new_file,first.key,{1,first.state},false)','read(new_file,first.key)')
assert 'publish(old' not in enroll and 'publish_group(old' not in enroll
startup=(a/'remote_native_owner_startup.hpp').read_text();group=(a/'remote_native_owner_group.hpp').read_text()
order(startup,'store.load_checkpoint','!pending_inventory::select_member(group.members,request.member())','store.load_closed_checkpoint','closed.status==personal::Status::restored&&pending_inventory::same_members','group_custody(package.target,package.campaign,request.member(),*approved,group,pristine,closed_absence)')
order(group,'exact_closed_absence=false','exact_group(group,anchored,true)','if(member)return Custody{Origin::returning_checkpoint,*member}','if(exact_closed_absence&&group.members.size()<bootstrap::max_managed_guests)return Custody{Origin::supplemental_trial,{}}')
active=(a/'remote_active_role_registry.inc').read_text()
order(active,'remote_late_checkpoint_images','first_bank.discard_older(source.world.stock_load)','first_bank.can_add(source.key,source.world.stock_load)',
      'requests.empty()||requests.size()>bootstrap::max_managed_guests-source.original.size()','for(const auto& request:requests)',
      'Origin::supplemental_trial','first_bank.contains(row->member)','remote_stock_ready(h,lease,member)','native_guest_role_request(lease)',
      'personal::managed_armed_starter()', 'native_observation(*row)','actor_witness()', 'supplemental_order(source.original,trials)',
      'std::sort(waiting.begin(),waiting.end()', 'entry.lease.same_lifetime(row->lease)', 'detail::capture_scope(endpoint_',
      'for(auto& ticket:late_tickets_)','std::none_of(waiting.begin(),waiting.end()', 'bool all_ready=true;',
      'for(auto& entry:waiting)','source_current(entry)','found->emplace(LateTicket','matches(**found,entry)',
      'request_checkpoint_native_late_first(entry.request,entry.lease','checkpoint_native_late_first_ready(entry.request,entry.lease',
      'if(!all_ready)return {};','for(const auto& entry:waiting)if(!still_ready(entry))return {};','remote_detached_checkpoint_images',
      'remote_live_checkpoint_images(source,*images,&*order)','live.size()!=waiting.size()','same_request(request,entry.request)',
      'const auto& selected=waiting.front()', 'pending_inventory::same(selected.member,order->front())','LateTrial trial')
assert 'requests.size()!=1' not in active
registry=(a/'native_guest_registry.hpp').read_text()
assert 'std::array<std::optional<LateTicket>,bootstrap::max_managed_guests> late_tickets_{};' in registry
order(group,'supplemental_order(', 'bootstrap::max_managed_guests-enrolled.size()', 'same_roster(trials,trials)',
      'same_roster(existing,existing)', 'select_member(enrolled,member)', 'std::sort(trials.begin(),trials.end()')
order(active,'first_bank.take(actual_active.durable,actual_active.world.stock_load)','receipt->consume','expect_first_survival')
cap=(a/'remote_live_group_save.hpp').read_text()
order(cap,'class LateTrial final','friend class oxrmp::native_guest::Registry','class Capture final','begin_late','actual.trial.live()','personal::managed_armed_starter()','select_member(source.original,first.key)','first_generation_=actual.trial.generation()','take_first_receipt','sealed_key_','FirstEnrollment receipt','bool seal','proof.base.generation!=first_generation_','seal_closed_checkpoint_enroll','complete.push_back(*first_)','store.load_checkpoint','load_closed_checkpoint','same_members(old.members,source_.original)','same_members(read.members,complete)','sealed_key_=destination')
rollback=(a/'party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
order(rollback,'try_remote_late_enrollment','supplemental_remote_pending','load_closed_checkpoint','baseline_sequence+1','capture_remote_late','Capture::begin_late','native::fence_dropin_base','detached_remote_checkpoint','private_owner_retired','r.late_writer.emplace','host_save_started','oxrmp_checkpoint','marked','host_save_completed','late_writer_marker','entered','late_writer->marked=true')
order(rollback,'bool publish_local','exact_native_witness','r.remote_save->seal','dropin_local::publish','finish_remote_checkpoint','carry_first_receipt(key)','take_first_receipt','first_bank().remember','r.package=*m')
patch=(r/'tools/patch_checkpoints.py').read_text();assert 'writeOXRMPChunk(oxrmp::party_rollback::late_writer_chunk' in patch
runtime=(a/'runtime_impl.hpp').read_text();order(runtime,'remote_join_menu::host_transfer().visit_native_owner','native_owner().update','return owned','});','if(prepared)party_rollback::try_remote_late_enrollment()')
scene=(a/'remote_checkpoint_scene_owner.inc').read_text();order(scene,'if(!approval)','checkpoint_native_late_first_view(*own)','late->digest()!=source_.imported.digest()','persist_checkpoint_transfer_member(true)','source_.resume->durable()','acknowledge_checkpoint_native_late_first(*own,*late)','minimum_generation=late->minimum_generation()','continuation_armed_=true','return true; // no role/motion/camera')
origin=(a/'remote_guest_resume.hpp').read_text();order(origin,'minimum_generation','minimum_generation?', 'offer.base.epoch>previous.base.epoch','offer.base.epoch==previous.base.epoch','offer.base.level==previous.base.level','offer.base.generation>=minimum_generation','bootstrap::newer(offer.base,previous.base)')
print('REMOTE_SUPPLEMENTAL_FIRST_SOURCE_OK complete original private roster, actual signed native prepared kit/notice ACK, genuine new writer, no-clobber new independent record, exact fresh member reconnect')

# A bounded independent unused first-trial bank permits continued late-first
# enrollment with an absent preceding member. The exact stable binding and
# immutable common key select one receipt, never reset siblings. Every old
# proof is audited before all keys move, and the newly sealed actual receipt
# enters its own free slot only after that group carry.
bank=cap[cap.index('struct FirstBank{'):cap.index('inline FirstBank& first_bank()')]
order(bank,'std::array<std::optional<pending_inventory::FirstEnrollment>,bootstrap::max_managed_guests> slots_', 'bool matches_scope(', 'resident_inventory::same_checkpoint(key,exact)', 'bool can_add(', 'size()<slots_.size()', 'empty()||matches_scope(exact,history)', 'bool contains(', 'same(row->binding(),exact)', 'bool remember(', '!can_add(exact,history)||contains(value.binding())', 'matches_unspent(exact,value.member_)', 'find_if(slots_.begin(),slots_.end()', 'free->emplace(std::move(value))', 'key=exact;load=history', 'void discard_older(', 'history>load', 'std::optional<pending_inventory::FirstEnrollment> take(', 'matches_scope(source.checkpoint,history)', 'same(row->binding(),source.member.key)', 'matches_unspent(source.checkpoint,source.member)', 'auto out=std::move(*it);it->reset();if(empty())clear()')
remember=bank[bank.index('bool remember('):bank.index('bool remember_cohort(')]
assert '.reset()' not in remember and 'clear()' not in remember
order(cap,'static bool forward_first(', 'bank.matches_scope(source,before)', 'for(const auto& receipt:bank.slots_)','receipt->matches_unspent(source,*row)', 'for(auto& receipt:bank.slots_)if(receipt)receipt->key_=destination', 'bank.key=destination;bank.load=after','bool first_receipt_current()', 'for(const auto& receipt:bank.slots_)','receipt->matches_unspent(source_.key,*old)','static std::optional<Capture> begin(', 'out.first_receipt_current()', 'begin_late(', 'first_bank().can_add(source.key,source.world.stock_load)', 'first_bank().contains(first.key)', 'auto out=begin(')
assert 'if(first_bank.receipt)return {}' not in active

# Only these covered provisional members may be omitted from the OLD
# exact enrolled inventory capture. All enrolled active/retired rows
# still undergo real role and complete StockRuck/Handoff verification.
snapshot=active.split('bool remote_live_checkpoint_images(',1)[1].split('remote_late_checkpoint_images(',1)[0]
order(snapshot,'const pending_inventory::Roster* trial_members', '!row->owned_client', 'Origin::supplemental_trial',
      '!row->remote_prepared->plan.expected_revision','std::count_if(trial_members->begin(),trial_members->end()',
      'pending_inventory::same(row->member,member)', '!row->managed||!row->managed->remote_active',
      'remote_receipt_current','acknowledged_motion','active.custody.snapshot_live','remote_live_group_save::merge')
fixture=(r/'tests/remote_native_owner_startup.cpp').read_text()
for token in ('supplemental_order(original,{*c,*b})','supplemental_order(original,{*b,*c})',
              '!rs::supplemental_order(original,{*b,*b})','enrolled_next.front().state==sa','supplemental_order(enrolled_next,{*c})'):
    assert token in fixture,token
rejoin=(r/'tests/saved_guest_profiles.cpp').read_text()
for token in ('rb.minimum_generation=rc.minimum_generation=2','rc_trial.inherit_retry(rc,start+Ms(3000))',
              'rc_trial.minimum_generation=3','rc_trial.retry_deadline==rc.retry_deadline'):
    assert token in rejoin,token
print('REMOTE_SUPPLEMENTAL_COHORT_SOURCE_OK up to two concurrent authenticated late trials, every own signed newer-writer ACK, deterministic one durable member per writer, old group intact')
