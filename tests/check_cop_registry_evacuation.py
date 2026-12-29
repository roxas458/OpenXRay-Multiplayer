"""Static acceptance, plus optional exact private original dialogue/task oracle.
No gameplay, native compilation or task-manager simulation is performed.
"""
from pathlib import Path
import hashlib,re,sys,zipfile,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
a=read('adapters/openxray16/typed_stock_native.inc');q=read('adapters/openxray16/typed_stock_quest.hpp')
g=read('adapters/openxray16/stock_dialogue_graph.hpp');w=read('core/include/oxrmp/native_guest_dialogue.hpp')
h=read('core/include/oxrmp/script_dialogue_person.hpp')
assert 'permits_commit(Person p)noexcept{return p==Person::beard||p==Person::vano||p==Person::kovalsky||is_generic(p);}' in h
for x in ('d.kind==Kind::story','r::commit_rule(p,d.dialogue)','d.phrase==rule->phrase','d.give_info==rule->flag','!d.root','!d.reward&&!d.item_payment&&!d.info_action',
          '!d.close_member_first&&d.passive_roots','root.id==rule->task','registry_effect_allowed(s.scope.script,s.definition)&&registry_counterparty(s.scope,s.bags)'):
    assert x in q,x
assert 'f.effects.size()!=1||effect==f.effects.end()||!tq::registry_flag_effect' in g
assert 'registry_start_node(g,"0",true,{"1"},{},{},{},member_gives?rule->flag:"")' in g
assert 'registry_start_node(g,"1",true,{},{},{},{},member_gives?"":rule->flag)' in g
assert '{Person::beard,evacuation_topic,"0",evacuation_asked,evacuation_task' in h
assert 'if(sd::registry_topic(proof.script,*graph))' in a
assert 'stock_task_party::dependencies' in a and 'stock_task_party::objects_pin' in a
assert 'current->book.rows==v->proof.journal.book.rows&&story_roots_unchanged(d,*current,*story)' in a
assert 'flags->count(registry_rule->required)&&!flags->count(registry_rule->flag)' in a
assert '(registry_effect&&!tq::registry_pure_effect(d))||d.kind!=Kind::story' in a
# Only exact positively selected original paid roots are admitted; the
# evacuation task has no reward field in the original LTX oracle below.
assert 'if(dynamic_selected.rule)' in a and 'stock_dynamic_reward::select(d.give_info,v->proof.journal)' in a
assert 'zat_b107_evacuation_zaton' not in read('adapters/openxray16/stock_dynamic_reward_native.hpp')
assert 'zat_a2_stalker_barmen_evacuation_asked' not in read('adapters/openxray16/stock_task_reward_source.hpp')
assert 'if(!registry_effect_current()||!safe_callbacks()||!stock_story_queue_idle(*story)' in a
assert 'metadata::exact_info_append(*before_passive_info,*now_info,d.give_info,primary_time,primary_end)' in a
assert 'registry_expected_info=*now_info' in a and 'canonical_info_rows(*story)!=registry_expected_info' in a
assert 'contact(*guest,after->context,*scope,registry_effect)' in a and 'contact_match->script!=v->proof.scope.script' in a
assert 'visit_identity(*scope),contact_match->script' in a
assert 'gate().finish(receipt,fresh,*after' in a and 'stock_quest::refresh_canonical_journal()' in a
assert 'step->quest&&(!tq::registry_effect_allowed(bound.script,*step->quest)||step->next||(step->npc_reply.empty()&&!member_terminal&&!source_reactive&&!source_terminal)' in a
assert '!script_dialogue::permits_commit(o.contact.script)' in w
assert 'if(script_only(o.contact)&&(o.wallet||' in w
assert 'script_dialogue::permits_commit(e.contact.script)' in w
assert 'result.status!=nd::Status::committed&&!p_->dialogue_contact(result.contact,at)' in read('net/src/checkpoint_native_dialogue_endpoint.inc')
assert 'capability=0x4f435057u' in read('core/include/oxrmp/checkpoint_transfer.hpp')
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    with zipfile.ZipFile(data/'configs.zip') as z:
        def txt(n):return z.read(n).decode('cp1251')
        source=txt('configs/gameplay/dialogs_zaton.xml');topic='zat_a2_stalker_barmen_army';flag='zat_a2_stalker_barmen_evacuation_asked'
        graph=ET.fromstring(re.search(r'<dialog\s+id="'+topic+r'".*?</dialog>',source,re.S)[0])
        assert [(x.tag,x.text.strip()) for x in graph if x.tag!='phrase_list']==[('has_info','zat_b28_heli_3_searched'),('dont_has_info',flag),('dont_has_info','jup_b9_blackbox_decrypted')]
        rows={p.get('id'):p for p in graph.findall('.//phrase')}
        assert set(rows)=={'0','1'}
        assert [(x.tag,x.text) for x in rows['0'] if x.tag!='text']==[('give_info',flag),('next','1')]
        assert [x.tag for x in rows['1']]==['text']
        profile=txt('configs/gameplay/character_desc_zaton.xml')
        b=re.search(r'<specific_character\s+id="zat_a2_stalker_barmen".*?</specific_character>',profile,re.S)[0]
        assert topic in re.findall(r'<actor_dialog>\s*([^<>\s]+)',b)
        name='configs/misc/tm_zaton.ltx';raw=z.read(name);task=txt(name)
        m=re.search(r'(?ms)^\[zat_b107_evacuation_zaton\]\s*\n(.*?)(?=^\[|\Z)',task)
        fields=dict(re.findall(r'(?m)^\s*(\w+)\s*=\s*(.*?)\s*$',m.group(1)))
        assert fields['target']=='zat_a2_stalker_barmen' and fields['condlist_0']=='{+'+flag+'} complete'
        assert fields['condlist_1']=='{+jup_b9_blackbox_decrypted} reversed'
        assert set(fields)=={'icon','prior','storyline','title','descr','target','condlist_0','condlist_1'}
        assert fields['storyline']=='true' # no item, money or scripted completion reward
        pin=read('adapters/openxray16/stock_task_party_script.hpp').split('misc\\\\tm_zaton.ltx",{',1)[1].split('}},UINT64_C(',1)[0]
        assert int(pin.split(',')[0])==len(raw)
        assert bytes(int(x,16) for x in re.findall(r'0x[0-9a-f]{2}',pin))==hashlib.sha1(raw).digest()
print('COP_REGISTRY_EVACUATION_SOURCE_OK: one accepted original pure flag for active stock task; no gameplay acceptance')
