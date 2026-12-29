"""Host-authoritative Zaton raid choices. Private modes read originals in place."""
from pathlib import Path
import argparse,hashlib,itertools,re,zipfile,xml.etree.ElementTree as ET
p=argparse.ArgumentParser();p.add_argument('--private-input',type=Path);args=p.parse_args()
root=Path(__file__).resolve().parents[1];a=root/'adapters/openxray16'
def source(name):return (a/name).read_text(encoding='utf-8')
r=source('stock_raid_rules.hpp');g=source('stock_dialogue_graph.hpp');v=source('stock_raid_native.hpp')
runtime=source('typed_stock_native.inc');world=source('stock_registry_world_reads.hpp')
assert 'p->rule->callback.substr(' in v
assert all(x in v for x in ('a::loaded(vm,leaf)','orig::resolve(vm,fn,"xr_conditions")','lua_rawequal(vm,resolved,-1)','p::read_observed({"squad_exist"','*found!=(id!=0)'))
assert 'GiveInfoPortion' not in v and 'lua_call(' not in v
assert all(x in g for x in ('!raid_shape(g)','phrase.empty()&&raid->topic==g.id','stock_raid::topic(f.graph.id)&&stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[1]'))
assert 'stock_raid::contact(*raid' in runtime and 'sd::info_predicate(known,reads,std::string(flag),true)' in runtime and 'stock_raid::squad_identity(' in runtime
assert '(exists&&!object_id(id))' in world and '*snap.raid_squad!=id' in world
impl=source('stock_task_completion_predicates_native.hpp')
assert 'out.squad_id=*id;' in impl and 'objects().object(*id,true)' in impl and 'id_by_story_id' in impl and 'story_id_by_id' in impl
topics=('zat_a2_stalker_barmen_b7_actor_start','zat_b7_killed_self_actor_dialog')
if args.private_input:
    with zipfile.ZipFile(args.private_input/'configs.zip') as ar:
        xml=ET.fromstring(ar.read('configs/gameplay/dialogs_zaton.xml').decode('cp1251'))
        people=ar.read('configs/gameplay/character_desc_zaton.xml').decode('cp1251')
        actual=[]
        for i,name in enumerate(topics):
            d=xml.find(f"dialog[@id='{name}']");assert d is not None
            expected_owners=({'zat_a2_stalker_barmen','zat_b38_stalker_cop'},{'zat_b7_stalker_raider_leader'})[i]
            owners={m[1] for m in re.finditer(r'<specific_character id="([^"]+)"[^>]*>.*?</specific_character>',people,re.S)
                    if '<actor_dialog>'+name+'</actor_dialog>' in m[0] and '<community>stalker</community>' in m[0]}
            assert owners==expected_owners and all(x in r for x in owners)
            assert all(t.tag in ('precondition','has_info','dont_has_info','phrase_list') for t in d)
            cb=d.findtext('precondition');assert cb in r and name in r
            nodes={x.get('id'):x for x in d.findall('phrase_list/phrase')};assert len(nodes)==(7,2)[i]
            rows={key:([q.text for q in x.findall('next')],[q.text for q in x.findall('give_info')]) for key,x in nodes.items()}
            for key,x in nodes.items():
                assert x.findtext('text')==name+'_'+key and all(q.tag in ('text','next','give_info') for q in x)
                assert all(v in g or v in r for v in rows[key][1])
            actual.append(rows)
        # Traverse original choices rather than mistaking a warning for joining
        # the stalkers, and retain every distinct ordered bandit outcome.
        def endings(rows,n='0',flags=()):
            children,writes=rows[n];flags+=tuple(writes)
            if not children:return [flags]
            return [out for child in children for out in endings(rows,child,flags)]
        assert endings(actual[0])==[('zat_b7_stalkers_victims_know_about_raid','zat_b7_actor_with_stalkers'),('zat_b7_stalkers_victims_know_about_raid',)]
        assert endings(actual[1])==[('zat_b7_actor_killed_victims_self','zat_b7_stalkers_raiders_reward_given','zat_b7_actor_help_bandits')]
        other=xml.find("dialog[@id='zat_b7_stalkers_raiders_actor_teleport_dialog']");assert other.findtext('precondition') in r and other.get('id') not in r and len(other.findall('.//action'))==2
    with zipfile.ZipFile(args.private_input/'scripts.zip') as ar:
        script=ar.read('scripts/dialogs_zaton.script');assert hashlib.sha1(script).hexdigest()=='04ff0e31d42ea2cd2086bd2b2304c07ed67baef6'
        for i,(name,lo,hi) in enumerate((('zat_b7_squad_alive',11091,11210),('zat_b7_killed_self_precond',10781,11029))):
            fn=re.search(rb'^function '+name.encode()+rb'\(first_speaker, second_speaker\)(.*?)^end\b',script,re.S|re.M);assert fn and fn.start(1)==lo and fn.end()==hi
            body=fn[1].decode('ascii');flags=re.findall(r'has_alife_info\("([^"]+)"\)',body)
            assert flags==([] if i==0 else ['zat_b7_stalkers_raiders_meet','zat_b7_victims_disappeared'])
            assert re.findall(r'xr_conditions\.squad_exist\(nil,nil, \{"([^"]+)"\}\)',body)==['zat_b7_stalkers_victims_1']
            for met,gone,live in itertools.product((False,True),repeat=3):
                # Tiny interpreter for these exact stock if/return blocks only.
                predicates=dict(zip(flags,(met,gone)));pos=0;out=None
                for m in re.finditer(r'\bif\s+([^\n]+?)\s+then\s+return (true|false)\s+end',body):
                    assert not body[pos:m.start()].strip();pos=m.end()
                    expression=m[1];terms=re.findall(r'has_alife_info\("([^"]+)"\)',expression)
                    test=any(predicates[k] for k in terms) if terms else live
                    if out is None and test:out=m[2]=='true'
                final=re.fullmatch(r'\s*return (true|false)\s*',body[pos:]);assert final
                if out is None:out=final[1]=='true'
                assert out==(live if i==0 else not(met or gone or live))
    print('PRIVATE_COP_RAID_OK: 3 original outcome paths, 2 callbacks x 8 world states, 3 actual contacts')
print('COP_RAID_SOURCE_OK')
