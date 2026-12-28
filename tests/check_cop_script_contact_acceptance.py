"""Static checks only. Optional oracle reads the user's private vanilla .zip files."""
from pathlib import Path
import re,sys,zipfile
repo=Path(__file__).resolve().parents[1]
src=repo/'adapters/openxray16'
native=(src/'typed_stock_native.inc').read_text()
assert 'OXRMP_TRACE_STORY_CONTACT' in native
remote=native.split('endpoint.handle_checkpoint_native_dialogue(receipt,lease,',1)[1]
call=remote.split('if(req.verb==nd::Verb::begin){',1)[1].split('auto* visit=managed_conversations().find',1)[0]
assert call.index('outcome(begin_checked(')<call.index('result.status==nd::Status::denied')<call.index('trace_story_contact(')<call.index('return result;')
assert 'verified_managed_dialogue_contact(ticket,live)' in call
trace=native.split('void trace_story_contact(',1)[1].split('nd::Outcome outcome(',1)[0]
for condition in ('cam_FirstEye()!=a.cam_Active()','BoxID()>=3','collide::rqtBoth','distance_to_sqr(npc->Position())','m_story_id!=npc->story_id()','observe_registered_pair('):
    assert condition in trace,condition
assert trace.count('Msg(')==1 and 'result.' not in trace and 'known_info' not in trace
# The trace must not grant an unverified contact, create an offer or change any custody.
assert 'npc->story_id()==INVALID_STORY_ID' in native.split('std::optional<Contact> contact(',1)[1].split('std::optional<Bag>',1)[0]
assert 'a->story==contact.story' in (repo/'net/src/native_guest_dialogue_impl.inc').read_text()
assert 'stalker->m_story_id!=contact.story' in (src/'personal_currency_native.inc').read_text()
proof=(src/'stock_story_life_native.hpp').read_text().split('namespace contact_trace {',1)[1].split('struct Result{',1)[0]
for condition in ('original::original(vm,getter,*p->source,3)','exact_instance','story_id_by_id','id_by_story_id','lua_rawget','lua_cpcall','lua_settop(vm,top)'):
    assert condition in proof,condition
assert 'lua_pcall' not in proof and 'lua_rawset' not in proof and 'register(' not in proof
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    with zipfile.ZipFile(data/'configs.zip') as z:
        ids=z.read('configs/game_story_ids.ltx').decode('cp1251')
        pairs=dict(re.findall(r'^\s*(\d+)\s*=\s*"([^"]+)"',ids,re.M))
        assert set(pairs)=={'65000','65001','65002','65003','65004','65535'}
        assert pairs['65535']=='Invalid'
        for map_id,name in [('zaton','zat_a2_stalker_barmen'),('jupiter','jup_a10_stalker_vano'),('pripyat','pri_a17_military_colonel_kovalski')]:
            sections=z.read('configs/creatures/spawn_sections_'+map_id+'.ltx').decode('cp1251')
            section=re.search(r'(?ms)^\['+name+r'\][^\n]*\n(.*?)(?=^\[|\Z)',sections).group(1)
            assert all(re.search(r'^\s*'+key+r'\s*=\s*'+name+r'\s*(?:;[^\n]*)?$',section,re.M) for key in ('story_id','character_profile'))
            assert name not in pairs.values() and '"'+name+'"' in trace
    with zipfile.ZipFile(data/'scripts.zip') as z:
        stalker=z.read('scripts/se_stalker.script').decode('cp1251')
        registry=z.read('scripts/story_objects.script').decode('cp1251')
        assert 'story_objects.check_spawn_ini_for_story_id(self)' in stalker
        assert 'self.id_by_story_id[story_obj_id]' in registry and 'self.story_id_by_id[obj_id]' in registry
print('COP_SCRIPT_CONTACT_ACCEPTANCE_OK: opt-in denial-only trace; native and Lua identities distinguished, no identity grant')
