#!/usr/bin/env python3
"""Exact source fences for optional static native topic quest dispatch."""
import pathlib,re
ROOT=pathlib.Path(__file__).resolve().parents[1]

def text(n):return (ROOT/n).read_text()
def ordered(s,*patterns):
    p=[s.index(pattern) for pattern in patterns];assert p==sorted(p),patterns

def main():
    native=text('adapters/openxray16/typed_stock_native.inc');md=text('adapters/openxray16/typed_stock_metadata.hpp');runtime=text('adapters/openxray16/runtime_impl.hpp')
    assert 'm_callbacks->find(type)' in native and '(*m_callbacks)[type]' not in native
    ordered(native,'metadata::dialogue_xml','actual.Load(dialog)','metadata::loaded_dialogue')
    assert all(x in md for x in ('"init_func"','"script_text"','"next"','"precondition"','"action"','"function_complete"','"function_call_complete"','"function_fail"','"function_call_fail"','"infoportion_set_complete"','"infoportion_set_fail"','"map_location_type"'))
    assert 'scope=gs::verified_scope' in native and 'native::sync_members()' in native and 'CharacterInfo().ActorDialogs()' in native
    assert 'actor->inventory()' not in native or 'GetOwner()' in native
    assert 'npc->tfGetRelationType' not in native # uses loaded CEntityAlive side only
    assert 'geom::visible' in native and 'obj!=npc&&obj!=&a' in native
    # New exact loaded original callback discovery; the one supported read
    # condition uses the participant's complete host-native child ownership.
    ordered(native,'metadata::dialogue_xml','actual.Load(dialog)','metadata::loaded_dialogue','stock_script_shape::review')
    assert 'member_supplies(*actor,*s)' in native and 'entity->owner!=companion->owner' in native
    assert 'server_children!=ids' in native and 'check->actor!=s->actor' in native
    assert 'Status::personal_effect_unavailable' in native and 'Status::missing_member_item' in native
    assert 'if(!shape->action.empty())' in native and 'if(!action)return {};' in native
    assert 'required=' in native
    classifier=text('adapters/openxray16/stock_script_shape_lua.hpp')
    assert 'lua_rawget' in classifier and 'lua_dump' in classifier and 'lua_gethook(vm)' in classifier
    assert 'lua_cpcall(vm,raw_read,&r)' in classifier and 'lua_pcall(scratch' in classifier
    assert 'lua_pcall(vm,' not in classifier and 'luaL_loadbuffer(vm,' not in classifier
    commit=native[native.index('Status execute('):native.index('bool poisoned()')]
    ordered(commit,'story->TransferInfo','const auto immediate=canonical()','metadata::loaded_task(*v->root,*current_xml)','UpdateState()','Level().GameTaskManager().SetTaskState','gate().finish','stock_quest::refresh_canonical_journal()')
    old=native[native.index('Status commit('):native.index('bool conversation_active()')]
    ordered(old,'gate().take','execute(&*v')
    multi=native[native.index('ConversationResult conversation_choose('):native.index('ConversationResult conversation_begin_normal(')]
    ordered(multi,'inspect_graph','conversation().choose','gate().take','execute(&terminal')
    assert native.count('story->TransferInfo')==1
    assert 'metadata::dialogue_graph_xml' in native and 'metadata::loaded_graph' in native
    assert 'native::talk_claim_current(*request)' in native and 'native::talk_finish_checked(*request,DialogueResult::accepted)' in native
    assert 'native::talk_publish_for(offer,f->scope.peer)' in native
    assert 'if(!owner||owner->peer!=link.peer||owner->member.player()!=expected.member||!owner->lease_life.same(expected.lease))return {};' in native
    assert 'oxrmp::native::talk_offer_owner()!=link.peer||oxrmp::native::talk_offer().generation!=link.generation' in native
    cui=text('adapters/openxray16/dialogue_native.inc')
    assert 'if(oxrmp::native::is_host()&&oxrmp::native::talk_offer_owner())return true;' in cui
    assert not any(x in commit for x in ('db.actor','RunTalkDialog(','SayPhrase(','GiveGameTaskToActor(','get_money()+','set_money(','DropItem(','Take('))
    assert 'if(menu_session::wants_campaign()&&typed_stock_quest::native::poisoned())return true;' in runtime
    rollback=text('adapters/openxray16/party_rollback_runtime.inc')
    assert 'return !impl::typed_story_unsafe()&&native::shared_campaign()&&native::is_host();' in rollback
    assert 'if(typed_story_unsafe()){r.incoming.reset();personal_checkpoint_native::finish(false);return;}' in rollback
    assert '(!exclusive&&native::is_host()&&typed_story_unsafe())' in rollback
    assert '(typed_story_unsafe()||native::ordinary_host_pending()' in rollback
    assert '#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)\n#include "typed_stock_native.inc"' in runtime
    for f in (ROOT/'adapters').rglob('*'):
        if f.is_file()and f.name!='typed_stock_native.inc':assert b'typed_stock_quest::native::commit(' not in f.read_bytes(),f
    print('TYPED_STOCK_QUEST_NATIVE_SOURCE_OK verified exact contact/static metadata/once commit/real native predicate and poison; no production caller')
if __name__=='__main__':main()
