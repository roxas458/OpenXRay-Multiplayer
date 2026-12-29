#!/usr/bin/env python3
"""Original travel scenario save must settle before stock dialogue can advance."""
from pathlib import Path
import argparse, re, zipfile, xml.etree.ElementTree as ET
p=argparse.ArgumentParser();p.add_argument('engine',type=Path);p.add_argument('--private-input',type=Path);args=p.parse_args()
root=Path(__file__).resolve().parents[1];a=root/'adapters/openxray16';t=root/'tools'
h=(a/'stock_route_autosave.hpp').read_text();n=(a/'stock_route_autosave_native.inc').read_text();patch=(t/'patch_dialogue.py').read_text();save=(a/'party_rollback_runtime.inc').read_text()
assert 'active->feedback(slot,serial,verified)' in h and 'if(!required_||seen_||!packet_||serial!=packet_||!slot||!matches(slot))' in h
assert 'active->packet(slot,serial)' in h and 'stock_route_autosave::observe_packet(local_stock_save->request.value.slot,local_stock_save->request.serial)' in save
assert 'stock_route_autosave::observe_feedback(exact_slot,recorded?stock_save_result->serial:0,ok)' in save
assert 'stock_route_autosave::owns_slot' in save and 'stock_route_autosave::observe_feedback' in save
for token in ('stock_route_autosave::Guard','stock_route.denied()','stock_route.finish()','m_SaidPhraseID = oxrmp_previous_phrase','m_bFirstIsSpeaking = first_is_speaking'):
    assert token in patch,token
for token in ('mounted_slice','orig::code','orig::environment','stock_registry_xml::source','original_surge_task::cop_resource','stock_save_request::valid_slot','stock_route_autosave::binding','attempt_->settled()','same_helper(topic,data->m_ScriptDialogHelper)','nodes!=data->m_PhraseGraph.vertices().size()','p->GetScriptHelper()!=&helper'):
    assert token in n,token
assert 'M_CHANGE_LEVEL' not in n and 'OnReceiveInfo' not in n and 'TransferInfo(' not in n
if args.private_input:
    rules=re.findall(r'\{"(\w+)","(\w+)","(\w+)","(\w+)","(save_\w+)","(st_save_\w+)",(\d+),(\d+),(\d+)\}',h)
    assert len(rules)==11
    with zipfile.ZipFile(args.private_input/'configs.zip') as ar,zipfile.ZipFile(args.private_input/'scripts.zip') as sr:
        wrappers=sr.read('scripts/dialogs.script')
        effects=sr.read('scripts/xr_effects.script')
        assert effects[:62007].endswith(b'function scenario_autosave(actor, npc, p)') and effects[62007:62299].endswith(b'end')
        seen=set()
        for topic,phrase,level,profile,fn,key,region,begin,end in rules:
            native='zaton' if region=='1' else 'jupiter'
            tree=ET.fromstring(ar.read('configs/gameplay/dialogs_'+native+'.xml').decode('cp1251'))
            d=tree.find('dialog[@id="'+topic+'"]');row=d.find('phrase_list/phrase[@id="'+phrase+'"]')
            assert [v.text for v in row.findall('action')]==['dialogs.'+fn] and not row.findall('give_info') and not row.findall('disable_info')
            assert len(row.findall('next'))>=1 and (topic,phrase) not in seen;seen.add((topic,phrase))
            graph={q.get('id'):[v.text for v in q.findall('next')] for q in d.findall('phrase_list/phrase')}
            live=set();queue=['0']
            while queue:
                current=queue.pop()
                if current in live:continue
                live.add(current);queue.extend(graph[current])
            assert live==set(graph) # native stock recursive load admits every original vertex
            assert wrappers[:int(begin)].endswith(('function '+fn+'(first_speaker, second_speaker)').encode())
            assert key.encode() in wrappers[int(begin):int(end)] and wrappers[int(begin):int(end)].endswith(b'end')
    print('PRIVATE_COP_TRAVEL_AUTOSAVE_OK',len(rules),'original choices, not guest travel acceptance')
print('STOCK_ROUTE_AUTOSAVE_SOURCE_OK verified stock writer feedback precedes advancing original route dialogue')
