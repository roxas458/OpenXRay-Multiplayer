"""Static host/wire invariants; optionally check the exact private CoP 1.6.02 inputs. Never a playtest."""
from pathlib import Path
import re,sys,zipfile,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
a=read('adapters/openxray16/typed_stock_native.inc');g=read('adapters/openxray16/stock_dialogue_graph.hpp')
q=read('adapters/openxray16/typed_stock_quest.hpp');w=read('core/include/oxrmp/native_guest_dialogue.hpp')
r=read('adapters/openxray16/stock_story_life_native.hpp')
for x in ('remote_dialogue_receipt->live()', 'observer_action::same(remote_dialogue_receipt->member(),s.member)',
          'registry::observe_registered_pair(GEnv.ScriptEngine->lua(),key,npc.ID(),true)',
          'ray.O!=npc','(rule&&start_name!=rule->start)','metadata::loaded_graph(actual,*graph)',
          'simple_opening()!=registry_opening','fresh_contact->script!=contact_match->script',
          'sd::registry_topic(proof.script,*graph)',
          'step->quest&&(!tq::registry_effect_allowed(bound.script,*step->quest)'):
    assert x in a,x
assert 'script_dialogue::valid(s.story,s.script)' in q and 's.scope.script==script_dialogue::Person::none||(registry_effect_allowed(s.scope.script,s.definition)' in q
assert 'a.script==b.script' in q and 'colonel_plain_greeting' in g and 'if(registry_start_id(f.graph.id)||f.graph.generic_npc_opening)return false;' in g
assert all(x in r for x in ('pass!=2','if(named!=same)return 0','if(matches!=1)return 0','if(++seen>65534','lua_next(vm,table)'))
assert '!script_dialogue::permits_commit(o.contact.script)||o.npc_reply.empty()' in w
assert 'if(out.story==UINT32_MAX)' in w and 'if(script_only(o.contact))++size;' in w
assert 'if(!nd::follows_request(request,before,result)||nd::script_only(result.contact)||' in read('net/src/native_guest_dialogue_impl.inc')
assert 'nd::script_only(result.contact)&&result.status!=nd::Status::committed&&!p_->dialogue_contact(result.contact,at)' in read('net/src/checkpoint_native_dialogue_endpoint.inc')
assert 'capability=0x4f435045u' in read('core/include/oxrmp/checkpoint_transfer.hpp')
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    with zipfile.ZipFile(data/'configs.zip') as z:
        def xml(path):
            return ET.fromstring(z.read(path).decode('cp1251').lstrip('\ufeff').strip())
        files=[x for x in z.namelist() if '/gameplay/dialogs_pripyat' in x and x.endswith('.xml')]
        graphs=[d for x in files for d in xml(x).findall('.//dialog')]
        def one(id):
            rows=[d for d in graphs if d.get('id')==id];assert len(rows)==1;return rows[0]
        profile='pri_a17_military_colonel_kovalski';opening='pri_a17_military_base_commander_start';topic='pri_a16_colonel_a21_about_sentry_dialog'
        # Source profile ties both to this same NPC. No concrete retail text is copied.
        raw=z.read('configs/gameplay/character_desc_pripyat.xml').decode('cp1251')
        p=re.search(r'<specific_character\s+id="'+profile+r'".*?</specific_character>',raw,re.S)[0]
        assert opening in re.findall(r'<start_dialog>\s*([^<>\s]+)',p)
        assert topic in re.findall(r'<actor_dialog>\s*([^<>\s]+)',p)
        hello,ask=one(opening),one(topic)
        assert [x.tag for x in hello]==['phrase_list']
        assert sorted((x.tag,(x.text or '').strip()) for x in ask if x.tag!='phrase_list')==[('dont_has_info','pri_a21_sentry_task_done'),('has_info','pri_a21_colonel_give_sentry_task')]
        for graph,expected in [(hello,{'0':[]}),(ask,{'0':['1'],'1':['11'],'11':[]})]:
            rows=graph.findall('./phrase_list/phrase')
            assert len(rows)==len(expected) and {x.get('id') for x in rows}==set(expected)
            for x in rows:
                assert all(n.tag in ('text','next') for n in x)
                assert [n.text for n in x.findall('next')]==expected[x.get('id')]
                assert x.findtext('text')==graph.get('id')+'_'+x.get('id')
print('COP_REGISTRY_SENTRY_SOURCE_OK: exact authenticated Colonel inquiry/read-only; not campaign or Windows acceptance')
