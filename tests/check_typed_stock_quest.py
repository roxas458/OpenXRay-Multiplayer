#!/usr/bin/env python3
"""Exact source fences for optional static native topic quest dispatch."""
import pathlib,re
ROOT=pathlib.Path(__file__).resolve().parents[1]

def text(n):return (ROOT/n).read_text()
def ordered(s,*patterns):
    p=[s.index(pattern) for pattern in patterns];assert p==sorted(p),patterns

def main():
    native=text('adapters/openxray16/typed_stock_native.inc');md=text('adapters/openxray16/typed_stock_metadata.hpp');runtime=text('adapters/openxray16/runtime_impl.hpp')
    # Win32 headers define legacy near/far as empty macros, even with
    # NOMINMAX. Reject these preprocessing tokens in the native quest code
    # (comments and literal text are deliberately excluded).
    code=re.sub(r'''//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*' '''.strip(), ' ', native)
    assert not re.search(r'\b(?:near|far)\b',code), "Win32 near/far macro collision in native quest code"
    assert 'm_callbacks->find(type)' in native and '(*m_callbacks)[type]' not in native
    ordered(native,'metadata::dialogue_xml','actual.Load(dialog)','metadata::loaded_dialogue')
    assert all(x in md for x in ('"init_func"','"script_text"','"next"','"precondition"','"action"','"function_complete"','"function_call_complete"','"function_fail"','"function_call_fail"','"infoportion_set_complete"','"infoportion_set_fail"','"map_location_type"'))
    assert 'gs::verified_host_actor(ticket,witness)' in native and 'native::sync_members()' in native and 'CharacterInfo().ActorDialogs()' in native
    assert 'actor->inventory()' not in native or 'GetOwner()' in native
    assert 'npc->tfGetRelationType' not in native # uses loaded CEntityAlive side only
    assert 'geom::visible' in native and 'obj!=npc&&obj!=&a' in native
    # New exact loaded original callback discovery; the one supported read
    # condition uses the participant's complete host-native child ownership.
    ordered(native,'metadata::dialogue_xml','actual.Load(dialog)','metadata::loaded_dialogue','stock_script_shape::review')
    assert 'member_supplies(*actor,*s,*gb)' in native and 'entity->owner!=companion->owner' in native
    assert 'server_children!=ids' in native and 'check->actor!=actor' in native
    assert 'Status::personal_effect_unavailable' in native and 'Status::missing_member_item' in native
    assert 'if(!shape->action.empty())' in native and 'if(!action)return {};' in native
    assert 'required=' in native
    classifier=text('adapters/openxray16/stock_script_shape_lua.hpp')
    assert 'lua_rawget' in classifier and 'lua_dump' in classifier and 'lua_gethook(vm)' in classifier
    assert 'lua_cpcall(vm,raw_read,&r)' in classifier and 'lua_pcall(scratch' in classifier
    assert 'lua_pcall(vm,' not in classifier and 'luaL_loadbuffer(vm,' not in classifier
    assert '"return a:money() >= "+v' in classifier and '"return "+v+" <= a:money()"' in classifier
    predicate=native[native.index('std::optional<bool> graph_predicate('):native.index('std::optional<GraphInspection> inspect_graph(')]
    ordered(predicate,'sd::info_predicate(known,reads,flag,true)','stock_actor_wallet_condition::review','stock_script_shape::review')
    generic=predicate[predicate.index('stock_script_shape::review'):]
    ordered(generic,'stock_script_shape::review','verified_money_at_least(stamped,wallet','return *enough')
    assert 'source.expects_present()' in predicate and 'identity=source.identity()' in predicate
    assert 'story.HasInfo' not in predicate
    info=native[native.index('std::optional<stock_dialogue::InfoFlags> canonical_info('):native.index('std::optional<std::vector<shared_str>> available_topics(')]
    ordered(info,'&story!=g_actor','m_known_info_registry','owner_rows(registry)','objects_ptr()','metadata::campaign_info_flags')
    assert 'const auto known=canonical_info(*g_actor)' in native and 'known!=canonical_info(*g_actor)' in native
    assert 'graph_predicate(*known,frame.info_reads' in native and 'a.info_reads!=b.info_reads' in text('adapters/openxray16/stock_dialogue_graph.hpp')
    assert 'result.string_constants=pure_strings' in classifier and 'detail::matches(scratch.vm,*actual,body)' in classifier
    assert 'bounded_info_id(value)' in classifier and 'predicate.info_test=InfoTest{id,method}' in classifier
    assert 'campaign_info_flags' in md and 'canonical!=installed' in md
    assert 'identity="money_at_least="+std::to_string' in predicate and 'wallet!=fresh_wallet' in native
    assert native.count('personal_currency::native::managed_wallet(')==1
    assert native.count('read_managed_wallet(')==4 and 'personal_currency::native::managed_wallet_observed(' in native

    commit=native[native.index('Status execute('):native.index('bool poisoned()')]
    ordered(commit,'story->TransferInfo','const auto immediate=canonical()','metadata::loaded_task(*v->root,*current_xml,d.map)','UpdateState()','Level().GameTaskManager().SetTaskState','gate().finish','stock_quest::refresh_canonical_journal()')
    # Preserve the stock objective's fail-before-complete semantics and prove
    # both native flags, even on unrelated active tasks. No cancellation may
    # carry a personal effect, invent another task or be reported as success.
    patch=text('tools/patch_typed_stock_metadata.py')
    assert 'OXRMP_TypedFailInfos() const noexcept { return m_failInfos; }' in patch
    effects=patch[patch.index('bool OXRMP_TypedOpaqueSideEffects()'):]
    assert '!m_failInfos.empty()' not in effects
    assert all(field in effects for field in ('m_infos_on_complete','m_infos_on_fail','m_fail_lua_functions','m_complete_lua_functions','m_lua_functions_on_fail','m_lua_functions_on_complete'))
    assert 'fail->size()>completion_limit' in md and 'failure_overlaps(first_fail,failure,complete->front(),conditions)' in md
    assert 'complete->size()>completion_limit' in md
    assert 'known(flags.complete_info)' in md and 'known(flags.fail_info)' in md
    assert 'for(const auto& flag:flags.completion.additional)if(known(flag))flags.completion.held.push_back(flag)' in md
    assert 'flags->complete_info==x.complete_info&&flags->fail_info==x.fail_info&&flags->completion.additional==x.complete_additional&&flags->failure.additional==x.fail_additional' in md
    derive=native[native.index('std::optional<Definition> derive_info('):native.index('std::optional<Definition> derive(')]
    ordered(derive,'metadata::dormant_info','failure_has(info->fail_info,info->failure,info_id)','kind=failing?Kind::fail:Kind::finish','completion_last_missing(info->complete_info,info->completion,info_id)','failure_last_missing(info->fail_info,info->failure,info_id)','siblings.push_back({key,info->complete_info,info->fail_info,info->completion,info->failure,info->signals})','metadata::loaded_task(*root,*tx)','d.fail_info=tx->fail_info')
    assert 'kind==Kind::fail?eTaskStateFail:eTaskStateCompleted' in commit
    assert 'current_xml->fail_info!=d.fail_info' in commit and 'current_xml->complete_additional!=d.completion.additional' in commit and 'UpdateState()!=terminal' in commit
    ordered(commit,'story->TransferInfo','terminal_info_readback','UpdateState()!=terminal','SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)')
    assert commit.count('terminal_info_readback(d,')==2
    assert 'SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)' in commit
    portable=text('adapters/openxray16/typed_stock_quest.hpp')
    assert 'd.kind==Kind::fail&&(d.reward||d.item_payment)' in portable
    assert 'd.kind==Kind::fail?QuestPhase::failed:QuestPhase::completed' in portable
    assert 'failure_has(sibling.fail_info,sibling.failure,d.give_info)' in portable
    assert 'completion_last_missing(d.complete_info,d.completion,d.give_info)' in portable
    assert 'a.fail_info,a.completion,a.icon,a.map,a.map_grant,a.failure,a.story_info,a.replacement,a.symbolic_effect,a.signals,a.outcome_source,a.story_additions,a.conjunction_source,a.outcome_additions,a.grant_prefix)==std::tie(' in portable and 'b.fail_info,b.completion,b.icon,b.map,b.map_grant,b.failure,b.story_info,b.replacement,b.symbolic_effect,b.signals,b.outcome_source,b.story_additions,b.conjunction_source,b.outcome_additions,b.grant_prefix)' in portable
    assert 'c.held.size()==c.additional.size()' in portable
    assert 'completion_overlaps(sibling.complete_info,sibling.completion,d.complete_info,d.completion)' in portable
    old=native[native.index('Status commit('):native.index('bool conversation_active()')]
    ordered(old,'gate().take','execute(&*v')
    multi=native[native.index('ConversationResult choose_checked('):native.index('ConversationResult conversation_begin_normal(')]
    ordered(multi,'inspect_graph','visit.choose','gate().take','execute(&terminal')
    managed=native[native.index('bool managed_exact('):]
    assert 's.role!=guest_story::Role::managed_host_participant' in managed and 'endpoint.native_guest_role_current(lease)' in managed
    assert 's.lease_life.same(lease.body_lifetime())' in managed and 'grant->scope.identity.birth==s.managed->birth' in managed
    assert 'choose_checked(ticket,exact,req.token,req.row,gs::verified_managed_dialogue_contact,&intent,visit)' in managed and 'begin_checked(ticket,exact,gs::verified_managed_dialogue_contact,true,visit,&intent)' in managed
    assert 'member_supplies(CActor& a,const Scope& s,const Bag& stamped)' in native and 'verified_supply_kinds(stamped);if(!kinds)return {};' in native and 'pending_inventory::sample_managed(*s)' in native
    # Passive verified PM and ammunition remain in exact native Bag custody
    # but never become scripted supply selectors or quest handoff recipes.
    portable=text('adapters/openxray16/typed_stock_quest.hpp')
    assert 'pending_inventory::managed_state(*b.custody)' in portable
    assert 'pending_inventory::managed_carry_units(*b.custody)==b.items.size()' in portable
    assert 'if(managed_supply::debit::supply(item.kind))out.insert(item.kind)' in portable
    member=native[native.index('std::optional<Supplies> member_supplies('):native.index('    auto* owner=smart_cast<CInventoryOwner*>(&a);auto& inv=a.inventory();')]
    assert 'for(const auto kind:*kinds)' in member and 'K::pm' not in member and 'K::ammo9x18' not in member
    assert 'return managed_supply::world_drop::reviewed_handoff(kind);' in portable
    assert 'if(state.hand||!handoff_supply(kind))return false;' in portable
    assert '!unique_handoff_supply(p.plan.before,p.plan.kind)' in portable
    ordered(native,'if(shape->debit)','if(gb->custody->hand||!supply','pending_inventory::managed_debit_plan(*s,*gb->custody,supply->kind,1)')
    registry=text('adapters/openxray16/native_guest_registry.hpp')
    owner=text('adapters/openxray16/native_guest_host_runtime.hpp')
    visitor=registry[registry.index('bool visit_managed_quest'):registry.index('bool detach_lifecycle')]
    ordered(visitor,'endpoint_.native_guest_role_current(lease)','guest_story::native::verified_managed_motion_scope','visit(endpoint_,lease,story,witness)')
    assert 'typed_stock_quest::native::conversation_update_managed(endpoint,lease,story,witness)' in owner
    assert 'typed_stock_quest::native::conversation_cancel_managed(p.participant.lease)' in owner
    reader=text('adapters/openxray16/guest_story_native.inc')
    contact=reader[reader.index('std::optional<HostActorView> verified_managed_dialogue_contact('):reader.index('bool enter(')]
    ordered(contact,'verified_managed_motion_scope(ticket,current)','registered_managed','managed_relation::source','managed_relation::matches')
    assert 'gs::verified_managed_dialogue_contact' not in native[:native.index('void poll_handoff(')]
    assert 'if(!contact_match||' in native and 'tfGetRelationType(&a)' in native and 'NO_REPUTATION' in native
    assert 'gate().finish' in commit and 'read_actor(ticket,witness)' in commit
    ordered(commit,'managed_mint_available','EffectWindow','story->TransferInfo','gate().claim_reward','managed_mint_reward','gate().finish','stock_quest::refresh_canonical_journal')
    assert 'handoff_supply(*shape)' in native and '!roles->at(n.id)||!n.next.empty()||!gb->custody' in native
    currency=text('adapters/openxray16/personal_currency_native.inc')
    wallet=currency[currency.index('std::optional<std::uint32_t> managed_wallet('):currency.index('bool managed_mint_available(')]
    ordered(wallet,'NativeFields::managed_source(ticket,proof,exact,expected)','actual?expected.money:std::nullopt')

    exact=currency[currency.index('static std::optional<guest_story::native::HostActorView> managed_source'):currency.index('    struct ManagedNpc')]
    ordered(exact,'const auto first=guest_story::native::verified_managed_dialogue_contact','pending_inventory::sample_managed','const auto fresh=guest_story::native::verified_managed_dialogue_contact')
    mint=currency[currency.index('static bool managed_mint('):currency.index('    static bool current(const Scope& s,const Intent& in)')]
    ordered(mint,'managed_source(ticket,proof,exact,expected,read)','BalanceFields::prepare','fields->commit','managed_source(ticket,proof,exact,after,read)')
    ordered(commit,'managed_transfer_available','EffectWindow','story->TransferInfo','gate().claim_reward','managed_transfer_reward','gate().finish','stock_quest::refresh_canonical_journal')
    transfer=currency[currency.index('static bool managed_transfer('):currency.index('static bool managed_mint(')]
    ordered(transfer,'managed_source(ticket,proof,exact,expected,read)','managed_npc_source(exact,contact,*member->actor)','BalanceFields::prepare_pair','fields->commit','managed_source(ticket,proof,exact,member_after,read)')
    assert 'audited_npc->stamp==npc_after' in transfer and 'npc->stamp==counterparty' in transfer
    assert 'to_contact?Kind::npc_debit:Kind::npc_credit' in transfer and 'to_contact?Kind::npc_credit:Kind::npc_debit' in transfer
    assert 'shape->money_transfer&&!shape->to_contact,shape->to_contact' in native and 'd->kind!=Kind::finish&&!shape->to_contact' in native
    assert 'mint->amount,mint->to_contact' in commit and 'd.reward->amount,d.reward->to_contact' in commit
    assert 'typed_stock_quest::native::transaction_active()' in currency and 'typed_stock_quest::native::transaction_active()' in registry

    # The only item path requires the actual owner-selected exact original
    # medkit, real stock NPC receipt, then canonical task mutation and
    # provider final readback before the wire's committed outcome.
    handoff_begin=multi[multi.index('if(terminal.proof.definition.item_payment)'):]
    ordered(handoff_begin,'original_request->live','gate().begin_handoff','HandoffWindow','managed_npc_handoff_begin','Status::pending')
    assert 'GetItemFromInventory(supply->section)' in native and 'plan->units.front().object!=&original->object()' in native
    assert 'HandoffSupply{personal::Kind::medkit,"medkit"}' in native and 'HandoffSupply{personal::Kind::bandage,"bandage"}' in native
    assert 'ground_native::npc_receiver(*contact_match->object,*actor,supply->kind,true)' in native
    assert 'delivered.serial,delivered.item.kind' in native
    handoff_poll=native[native.index('void poll_handoff('):native.index('bool conversation_update_managed(')]
    ordered(handoff_poll,'handoff_deferred(endpoint,lease)','waiting_handoff_ack(endpoint,lease)','HandoffWindow call','verified_managed_dialogue_contact(ticket,current)')
    # Shared-host original PDA settlement is a separate preceding native
    # delivery lane. Keep the existing personal NPC provider's full order
    # checked on its own actual branch (not a new earlier shared outcome).
    personal_poll=handoff_poll[handoff_poll.index('const auto checked=handoff()->remote?'):]
    ordered(personal_poll,'managed_npc_handoff_poll','WorldStatus::applied','recheck_handoff_source','gate().claim_handoff','execute(&handoff()->terminal','managed_npc_handoff_finish','stock_quest::refresh_canonical_journal','nd::Status::committed','handoff_complete(endpoint,lease')
    gap=native[native.index('bool waiting_handoff_ack('):native.index('void poll_handoff(')]
    ordered(gap,'!handoff()->final','Clock::now()<handoff()->deadline','!handoff_deferred(endpoint,lease)','handoff_retained(endpoint,lease,handoff()->request)')
    before_claim=handoff_poll[:handoff_poll.index('gate().claim_handoff')]
    assert before_claim.count('if(waiting_handoff_ack(endpoint,lease))return;')>=4
    ordered(before_claim,'const auto ready=handoff_deferred(endpoint,lease)','!nd::same_request(*ready,handoff()->request)','fail_handoff();return;','const Delivery proof')
    terminal=handoff_poll[handoff_poll.index('if(handoff()&&handoff()->final)'):]
    assert 'Clock::now()' not in terminal and 'handoff_retained(endpoint,lease,handoff()->request)' in terminal
    assert '(handoff()->final||Clock::now()<handoff()->deadline)' in native
    assert 'npc_handoff_active()&&gate().handoff_ready(receipt)' in commit
    assert 'if(!handoff()||handoff()->final)return;' in native and 'managed_npc_handoff_abort()' in native
    assert 'managed_debit_commit(' not in native and 'begin_managed_world_drop(' not in native
    portable=text('adapters/openxray16/typed_stock_quest.hpp')
    assert 'matches_delivery(*b.definition.item_payment,scope,delivered)' in portable and 'x.kind!=p.plan.kind' in portable
    assert 'unchanged.book.rows!=b.journal.book.rows' in portable and 'handoff_ready(r)&&inflight_->delivered' in portable

    # Direct give_info_portion is the exact stock bound first-speaker
    # script shape, not an injected graph info field or another callback.
    assert 'info.info_give=InfoGive{id,returned}' in classifier and 'a:give_info_portion(' in classifier
    assert 'returned?"return "+body:body' in classifier
    assert 'if(role==Role::direct_info_action||actual->params<2)return {};' in classifier
    assert 'stock_script_shape::Role::direct_info_action:stock_script_shape::Role::root_action' in native
    graph=native[native.index('std::optional<GraphInspection> inspect_graph('):native.index('void quarantine(')]
    ordered(graph,'metadata::loaded_graph','stock_script_shape::review','const bool direct_info=','shape->info_give->id:(disable&&!pair?n.disable:n.info)','derive_info(','d->info_action=InfoAction{n.action,shape->info_give->id,shape->info_give->returned,shape->info_give->disable}')
    assert 'n.info.empty()' in graph and 'n.info=' not in graph
    graph_contract=text('adapters/openxray16/stock_dialogue_graph.hpp')
    assert 'info_effect(*n)||n->action!=d.info_action->action||!parity->at(id)||!pure_closing_replies' in graph_contract
    assert 'd.info_action->info!=d.give_info' in portable

    assert native.count('story->TransferInfo')==1
    assert 'metadata::dialogue_graph_xml' in native and 'metadata::loaded_graph' in native
    assert 'native::talk_claim_current(*request)' in native and 'native::talk_finish_checked(*request,DialogueResult::accepted)' in native
    assert 'native::talk_publish_for(offer,f->scope.peer)' in native
    assert 'if(!owner||owner->role!=guest_story::Role::host_participant||owner->peer!=link.peer||owner->member.player()!=expected.member||!owner->lease_life.same(expected.lease))return {};' in native
    assert 'oxrmp::native::talk_offer_owner()!=link.peer||oxrmp::native::talk_offer().generation!=link.generation' in native
    cui=text('adapters/openxray16/dialogue_native.inc')
    assert 'if(oxrmp::native::is_host()&&oxrmp::native::talk_offer_owner())return true;' in cui
    assert not any(x in commit for x in ('db.actor','RunTalkDialog(','SayPhrase(','GiveGameTaskToActor(','get_money()+','set_money(','DropItem(','Take('))
    assert 'if(menu_session::wants_campaign()&&typed_stock_quest::native::poisoned())return true;' in runtime
    rollback=text('adapters/openxray16/party_rollback_runtime.inc')
    assert 'return !impl::r.managed_frozen&&!impl::typed_story_unsafe()&&native::shared_campaign()&&native::is_host();' in rollback
    assert 'if(r.managed_frozen||typed_story_unsafe()){report_save_gate("complete/story recovery required");r.incoming.reset();personal_checkpoint_native::finish(false);return;}' in rollback
    assert '(!exclusive&&native::is_host()&&(r.managed_frozen||typed_story_unsafe()))' in rollback
    assert '(typed_story_unsafe()||native::ordinary_host_pending()' in rollback
    assert '#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)\n#include "typed_stock_native.inc"' in runtime
    for f in (ROOT/'adapters').rglob('*'):
        if f.is_file()and f.name!='typed_stock_native.inc':assert b'typed_stock_quest::native::commit(' not in f.read_bytes(),f
    print('TYPED_STOCK_QUEST_NATIVE_SOURCE_OK verified exact contact/static metadata/once commit/real native predicate and poison; optional managed owner caller, no stock Ready or enabled retail path')
if __name__=='__main__':main()
