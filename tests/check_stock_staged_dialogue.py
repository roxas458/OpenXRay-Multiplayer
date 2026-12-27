#!/usr/bin/env python3
"""Read-only checked source boundaries for original intermediate dialogue gives."""
from pathlib import Path
import argparse,xml.etree.ElementTree as ET,zipfile
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--private-input',type=Path);args=p.parse_args()
r=lambda n:(ROOT/n).read_text()
g=r('adapters/openxray16/stock_dialogue_graph.hpp');n=r('adapters/openxray16/typed_stock_native.inc');party=r('adapters/openxray16/stock_dialogue_party.hpp')
for want in ['pure_staged_replies(const Graph& g,const Node& n)', 'reply->next.empty()', '!reply->have.empty()', '!reply->lacks.empty()', '!reply->conditions.empty()', 'info_effect(*reply)||!reply->action.empty()',
             'stageable(const tq::Definition& d)', '!d.reward&&!d.item_payment&&!d.info_action&&!d.close_member_first&&!d.replacement', 'if(!valid(f)||!f.resumed_gives.empty())return {}',
             'proof=f.info_reads.find(id)', 'proof==f.info_reads.end()||!proof->second', 'next.origin!=next_', '!(before.graph==fresh.graph)', 'reply->next!=next.successors',
             'grants!=next.gives', 'choices(fresh,next.successors)', 'f.resumed_gives!=frame_->resumed_gives', 'current[n].id!=offer_->options[n].id', 'candidate',
             'result.quest=intermediate->second;result.resume=Continuation{token', 'pure_closing_replies(f.graph,*n)']:
 assert want in g,want
for want in ['bool(resume_graph)!=bool(resumed_gives)', '!resume_graph->conditions.empty()', '!metadata::loaded_graph(actual,*graph)', 'known->count(id)&&!resumed_gives->count(id)',
             'sd::info_predicate(*known,frame.info_reads,id,true)', 'frame.resumed_gives=*resumed_gives', '!(frame.graph==*resume_graph)', 'remote_bag_read||!sd::stageable(*step->quest)',
             'managed_conversations().bound(visit,next->frame.scope)', '!managed_conversations().occupied(next->frame.scope,&visit)', 'visit.resume(inspected->frame,next->frame,*step->resume,Clock::now())',
             'managed_conversations().invalidate_after_write()']:
 assert want in n,want
start=n.index('const auto outcome=execute(&terminal,ticket,witness,*receipt,exclusive,read_actor);')
assert start<n.index('if(step->resume){',start)<n.index('visit.resume(inspected->frame',start)<n.index('return {Status::committed',start)
assert 'for(auto& slot:slots_)slot.session.clear();' in party
if args.private_input:
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  # Only verify original source structure against the private owner-provided
  # XML; no text, XML, paths or script contents are copied into the project.
  for file,topic,phrase,flags,reply,successor in [
   ('dialogs_jupiter.xml','jup_a12_stalkers_choose_actor_self_dialog','0',['jup_a12_actor_choose_self'],'1','11'),
   ('dialogs_zaton.xml','zat_b38_stalker_cop_task_dialog','1111',['zat_b38_disappearance_stalkers_find_to_be_missing_hunter_give','zat_b38_first_refuse'],'11111','111111')]:
   root=ET.fromstring(archive.read('configs/gameplay/'+file).decode('cp1251'))
   dialog=root.find('.//dialog[@id="'+topic+'"]');assert dialog is not None
   assert not dialog.findall('precondition') and flags[0] in [x.text.strip() for x in dialog.findall('dont_has_info')]
   selected=dialog.find('.//phrase[@id="'+phrase+'"]');response=dialog.find('.//phrase[@id="'+reply+'"]')
   assert selected is not None and response is not None
   assert [x.text.strip() for x in selected.findall('give_info')]==flags and selected.findtext('next')==reply
   assert not selected.findall('action') and not selected.findall('disable_info')
   assert {x.tag for x in response}=={'text','next'} and response.findtext('next')==successor
   assert dialog.find('.//phrase[@id="'+successor+'"]') is not None
print('PASS: intermediate original canonical story give, fresh exact authored continuation and single-write gate (source only)')
