#!/usr/bin/env python3
"""Actual remote admitted per-owner stock dialogue, no personal write or generic packet lane."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
A=root/'adapters/openxray16'
provider=(A/'typed_stock_native.inc').read_text()
owner=(A/'remote_active_role_registry.inc').read_text()
registry=(A/'native_guest_registry.hpp').read_text()
scene=(A/'remote_checkpoint_scene_owner.inc').read_text()
wallet=(A/'personal_currency_native.inc').read_text()
def ordered(text,*phrases):
    n=0
    for phrase in phrases:n=text.index(phrase,n)+len(phrase)
read=owner[owner.index('void drive_authenticated_dialogues'):owner.index('bool close_authenticated_managed')]
ordered(read,'frame_active_','remote_receipt_current(h,lease,member,exact)','acknowledged_motion','current.owner_lifetime().same(role)','observer_action::same(current.member(),member)','RemoteBagReader','owned(expected)','complete_supply_scene(*r)','ruck->capture','exact_supply','managed_checkpoint_state(*audited)','active.custody.snapshot_live','select_member(image->members,member)','const auto first=capture()','const auto second=capture()','visit_managed_quest','conversation_update_remote')
assert 'read_managed_wallet' in provider and 'managed_wallet_observed' in wallet
actual=provider[provider.index('bool conversation_update_remote('):]
ordered(actual,'receipt.live()','receipt.link_lifetime().same(lease.control_lifetime())','RemoteBagWindow custody','verified_managed_motion_scope','enable_checkpoint_native_dialogue_host','checkpoint_native_dialogue_current','handle_checkpoint_native_dialogue','intent.live','verified_managed_dialogue_contact','managed_conversations().acquire','begin_checked','choose_checked','take_checkpoint_native_dialogue_host_events')
for forbidden in ['enable_native_guest_dialogue_host','managed_npc_handoff_begin','managed_mint_reward','lua_pcall']:
    assert forbidden not in actual,forbidden
assert 'if(remote_bag_read&&(!remote_wallet_read||!gb->wallet_settlement||!shape||' in provider
assert 'shape->debit?(!remote_handoff||!gb->handoff_settlement):!shape->money' in provider
ordered(provider[provider.index('static ConversationResult choose_checked'):], 'if(remote_bag_read&&((terminal.proof.definition.item_payment&&(!remote_handoff||!terminal.proof.bags.guest.handoff_settlement))||','gate().publish(terminal.proof')
assert 'if(active||remote_bag_read)return false;' in provider
assert 'typed_stock_quest::native::conversation_cancel_managed(r.lease)' in owner
assert 'if(!finish_authenticated_admissions())return false;' in registry and 'drive_authenticated_dialogues();' in registry
ordered(scene,'persistent_.remote_acknowledged(exact->grant,exact->body)','subscribe_checkpoint_native_dialogue(*approval,*own)','dialogue_.update','checkpoint_native_dialogue_view','take_checkpoint_native_dialogue_events','dialogue_.take()','submit_checkpoint_native_dialogue')
assert 'managed_dialogue_display::draw(dialogue_)' in scene and 'SDL_SCANCODE_E' in scene and 'SDL_SCANCODE_1&&key<=SDL_SCANCODE_8' in scene
assert 'dialogue_.clear(); // no cached offer/keypress/speech' in scene
assert 'inventory_focus' in scene and '&&!dialogue_.active()' in scene
print('REMOTE_NATIVE_DIALOGUE_OWNER_SOURCE_OK actual admitted native StockRuck/Handoff and original canonical stock dialogue/quest Gate, exact painted signed choices, no arbitrary physical handoff or legacy ingress')

# Exact observed-only V9 and passive bags support pure stock conditions,
# never projected personal debit or credit. Cross-frame conditions may
# evolve but their complete worn body/rig/material identity cannot.
model=(A/'typed_stock_quest.hpp').read_text()
assert 'b.read_only_custody?pending_inventory::managed_checkpoint_state(*b.custody):pending_inventory::managed_state(*b.custody)' in model
assert 'b.read_only_custody=true' in provider and 'b.wallet_settlement=remote_wallet_read&&(*remote_wallet_read)(*s)==b.custody' in provider
for verb in ('projected_item_delivery','projected_reward'):
    block=model[model.index('inline std::optional<BagStamp> '+verb):]
    assert 'before.guest.read_only_custody' in block[:block.index('auto after=before')]
    if verb=='projected_reward':assert '!before.guest.wallet_settlement' in block[:block.index('auto after=before')]
    if verb=='projected_item_delivery':assert '!before.guest.handoff_settlement' in block[:block.index('auto after=before')]
assert 'a.guest.read_only_custody==b.guest.read_only_custody' in model and 'a.native_worn==b.native_worn' in model
fixture=(root/'tests/typed_stock_quest.cpp').read_text()
assert '!tq::projected_item_delivery(compound.definition,compound.scope,read_only)' in fixture
assert '!tq::projected_reward(*compound.definition.reward,compound.scope,read_only)' in fixture
assert 'tq::same_visit_assets(*worn.custody,*worn_ticked.custody,true)' in fixture
print('REMOTE_NATIVE_DIALOGUE_WORN_SOURCE_OK exact V9 read-only predicates, no downgrade or physical payment; separate exact wallet-only proof')

# Original wallet-only payment is explicitly separate from the remote bag
# reader. A money-only stock recipe must be authorized before canonical
# mutation, then its already-claimed unique reward reaches the actual two
# or four native money fields exactly once, with exact Handoff re-read.
ordered(read,'RemoteWalletReader wallet','prepared_clients_exact()','managed_world_drop_blocked()','checkpoint_resources_clear()','inventory_medkit||a.inventory_pickup||a.inventory_drop||a.inventory_receipt','host_writer_scope()','active.custody.owns(role)','body_native_exact(step)','const auto actual=read(expected)','actual->money&&stable()','conversation_update_remote(endpoint,*receipt,selected,story,live,read,wallet,quest)')
execute=provider[provider.index('Status execute('):provider.index('bool poisoned()')]
ordered(execute,'managed_observed_wallet_available','EffectWindow effect','story->TransferInfo','gate().claim_reward','managed_observed_wallet_reward','gate().finish','stock_quest::refresh_canonical_journal')
for phrase in ('(!d.item_payment||(item_ready&&remote_handoff&&bags->guest.handoff_settlement))&&remote_wallet_read&&bags->guest.wallet_settlement','(!d.item_payment||(item_ready&&remote_handoff&&gb->handoff_settlement))&&remote_wallet_read&&gb->wallet_settlement'):
    assert phrase in execute,phrase
money=wallet[wallet.index('static bool managed_observed_wallet_change'):wallet.index('bool managed_mint_available(')]
ordered(money,'checkpoint_blocked()','reward.amount>20000u','apply&&!tq::native::transaction_active()','reward.from_contact||reward.to_contact','npc&&NativeFields::managed_transfer','NativeFields::managed_mint')
transfer=wallet[wallet.index('static bool managed_transfer('):wallet.index('static bool managed_mint(')]
ordered(transfer,'managed_source(ticket,proof,exact,expected,read)','managed_npc_source','BalanceFields::prepare_pair','fields->commit()','managed_source(ticket,proof,exact,member_after,read)','managed_npc_source','fields->after()')
mint=wallet[wallet.index('static bool managed_mint('):wallet.index('static bool current(')]
ordered(mint,'managed_source(ticket,proof,exact,expected,read)','BalanceFields::prepare','fields->commit()','managed_source(ticket,proof,exact,after,read)','fields->after()')
assert 'wallet_settlement=true' in fixture and '!tq::projected_item_delivery(compound.definition,compound.scope,wallet_only)' in fixture
print('REMOTE_NATIVE_WALLET_SOURCE_OK exact current native owner and Handoff, canonical once-only stock wallet-only settlement with finite actual NPC mirrors; physical handoff requires independent native delivered receipt')
