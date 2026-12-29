"""Private oracle verifies untouched greeting topology/flags and passive actor topics."""
from pathlib import Path
import ast,itertools,re,sys,zipfile,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
g=read('adapters/openxray16/stock_dialogue_graph.hpp')
a=read('adapters/openxray16/typed_stock_native.inc')
w=read('core/include/oxrmp/script_dialogue_person.hpp')
assert 'registry_read_only_topic(f.scope.script,f.graph)' in g and 'registry_start_roles(g)' in g
# Both metadata entry points call roles(g). The NPC-first dummy root must
# reach its closed shape validator before the actor-hub recognizer rejects it.
roles=g.split('inline std::optional<std::map<std::string,bool>> roles(',1)[1]
assert roles.index('if(registry_start_id(g.id))return registry_start_roles(g);')<roles.index('if(has_silent_nodes(g)&&g.id!=stock_pripyat_start::evacuation)return pure_hub_roles(g);')
assert 'if(!root||root->text.empty()' in g
metadata=read('adapters/openxray16/typed_stock_metadata.hpp')
assert 'xml.GetNodesNum(n,"text")!=1' in metadata and 'xml.Read(n,"text",0,"")' in metadata
assert 'return stock_dialogue::roles(out)?' in metadata
assert 'if(!stock_dialogue::roles(g)||typeid(actual)' in metadata
assert all(x in w for x in ('Person::vano,vano_key,"jupiter","stalker"', 'Person::beard,beard_key,"zaton","stalker"'))
for x in ('const auto person=registered_story_person(*npc,*owner)', 'npc->GetStartDialog()!=rule->start',
          'metadata::loaded_graph(actual,*graph)', 'sd::info_predicate(*known,reads,flag,true)',
          'sd::info_predicate(*known,reads,flag,false)', 'stock_level_condition::review(GEnv.ScriptEngine->lua(),callback,rule->level)',
          'if(next)return {};next=graph->get(id)', 'sd::info_effect(*chosen)||!chosen->action.empty()',
          'if(simple_opening()!=registry_opening)return {}', 'proof.script!=script_dialogue::Person::none&&!sd::registry_read_only_topic(proof.script,*graph)'):
    assert x in a,x
assert 'person&&a->kind==AgentKind::stalker&&a->section==section_id(person->key)' in read('net/src/native_guest_dialogue_impl.inc')
# Parse the actual closed C++ metadata in the production admission branch. No
# original speech, scripts or XML are committed. This verifies the actual pins
# rather than a second independent set of supposedly matching topology rows.
def pins(person):
    body=g.split('if(g.id==r::'+person+'_start){',1)[1].split('return false;',1)[0].split(';',1)[0]
    rows={}
    for call in re.findall(r'\bn\((.*?)\)',body,re.S):
        vals=ast.literal_eval('('+call.replace('{','[').replace('}',']').replace('false','False').replace('true','True')+',)')
        i,spoken,next_,*rest=vals
        have,lacks,pre,give=(rest+[[],[],[],""][len(rest):])
        assert i not in rows
        rows[i]=(spoken,next_,have,lacks,pre,give)
    return rows
beard,vano=pins('beard'),pins('vano')
assert len(beard)==13 and len(vano)==7
assert not beard["0"][0] and not vano["0"][0]
def select(rows,flags,local=True):
    # Independent exhaustive, finite stock predicate oracle. Any side effect,
    # ambiguous greeting, unknown predicate or missing branch means no offer.
    def admitted(i):
        _,_,have,lacks,pre,_=rows[i]
        p={'dialogs.level_jupiter':local,'dialogs.not_level_jupiter':not local}
        return all(f in flags for f in have) and all(f not in flags for f in lacks) and all(p[c] for c in pre)
    i='0'
    while not rows[i][0]:
        n=[j for j in rows[i][1] if admitted(j)]
        if len(n)!=1:return None
        i=n[0]
    return None if rows[i][5] or rows[i][1] or not admitted(i) else i
assert select(beard,set()) is None
assert select(beard,{'zat_a2_stalker_barmen_setup'})=='21'
assert select(beard,{'zat_a2_stalker_barmen_setup','zat_b29_task_start'})=='31'
assert select(vano,set()) is None
assert select(vano,{'jup_a10_vano_give_task'})=='12'
assert select(vano,{'jup_a10_vano_give_task_end','jup_a10_vano_give_task'})=='13'
for rows in (beard,vano):
    flags=sorted({x for row in rows.values() for x in row[2]+row[3]})
    for bits in itertools.product((False,True),repeat=len(flags)):
        out=select(rows,{x for x,b in zip(flags,bits) if b})
        if out:assert rows[out][0] and not rows[out][1] and not rows[out][5]
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    with zipfile.ZipFile(data/'configs.zip') as z:
        def xml(path):return ET.fromstring(z.read(path).decode('cp1251').lstrip('\ufeff').strip())
        for map_id,name,start,topic,rows in [
            ('zaton','zat_a2_stalker_barmen','zat_a2_stalker_barmen_start_dialog','zat_a2_stalker_barmen_actor_info',beard),
            ('jupiter','jup_a10_stalker_vano','jup_a10_vano_help_dialog','jup_a10_vano_back_4',vano)]:
            p=z.read('configs/gameplay/character_desc_'+map_id+'.xml').decode('cp1251')
            p=re.search(r'<specific_character\s+id="'+name+r'".*?</specific_character>',p,re.S)[0]
            assert start in re.findall(r'<start_dialog>\s*([^<>\s]+)',p)
            assert topic in re.findall(r'<actor_dialog>\s*([^<>\s]+)',p)
            files=[x for x in z.namelist() if '/gameplay/dialogs_'+map_id in x and x.endswith('.xml')]
            graphs=[d for x in files for d in xml(x).findall('.//dialog')]
            def one(id):
                found=[d for d in graphs if d.get('id')==id];assert len(found)==1;return found[0]
            greeting=one(start);assert [x.tag for x in greeting]==['phrase_list']
            for n in greeting.findall('./phrase_list/phrase'):
                i=n.get('id');spoken=bool(n.findtext('text'))
                assert (n.findtext('text') or '')==(start+'_'+i if spoken else '')
                assert not any(c.tag not in ('text','next','has_info','dont_has_info','precondition','give_info') for c in n)
                fields=[[(v.text or '').strip() for v in n.findall(key)] for key in ('next','has_info','dont_has_info','precondition')]
                assert len(n.findall('give_info'))<=1
                assert (spoken,*fields,n.findtext('give_info') or '')==rows[i],(name,i)
            assert set(rows)=={n.get('id') for n in greeting.findall('.//phrase')}
            graph=one(topic);assert not graph.findall('action') and not graph.findall('precondition')
            assert len(graph.findall('.//phrase'))==(2 if rows is vano else 14)
            if rows is beard:
                assert [v.text for v in graph.findall('dont_has_info')]==['zat_b30_barmen_under_sultan']
                assert not graph.findall('has_info')
            else:
                assert [v.text for v in graph.findall('has_info')]==['jup_a10_vano_give_task']
                assert [v.text for v in graph.findall('dont_has_info')]==['jup_a10_vano_give_task_end','jup_a10_bandit_out','jup_a10_bandit_take_money','jup_a10_bandit_take_all_money','jup_a10_bandit_required_appears']
            expected={'0':['1'],'1':[]} if rows is vano else {'0':['1'],'1':['11'],'11':['111'],'111':['1111','1112','1113','1114','1115']}
            if rows is beard:
                for i in range(1,6):
                    q='111'+str(i);expected[q]=[q+'1'];expected[q+'1']=[] if i==5 else ['11']
            assert {n.get('id'):[x.text for x in n.findall('next')] for n in graph.findall('.//phrase')}==expected
            for n in graph.findall('.//phrase'):
                assert not any(x.tag not in ('text','next') for x in n)
                assert (n.findtext('text') or '') in ('',topic+'_'+n.get('id'))
print('COP_REGISTRY_VANO_BEARD_SOURCE_OK exact passive greeting/choices, no mutation or Windows acceptance')
