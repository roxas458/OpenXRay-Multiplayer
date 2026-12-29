#!/usr/bin/env python3
"""Read-only checked source boundaries for original intermediate dialogue gives."""
from pathlib import Path
import argparse,xml.etree.ElementTree as ET,zipfile
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--private-input',type=Path);args=p.parse_args()
r=lambda n:(ROOT/n).read_text()
g=r('adapters/openxray16/stock_dialogue_graph.hpp');n=r('adapters/openxray16/typed_stock_native.inc');party=r('adapters/openxray16/stock_dialogue_party.hpp')
for want in ['pure_staged_replies(const Graph& g,const Node& n)', 'reply->next.empty()', '!reply->have.empty()', '!reply->lacks.empty()', '!reply->conditions.empty()', 'info_effect(*reply)||!reply->action.empty()',
             'stageable(const tq::Definition& d)', '!d.reward&&!d.item_payment&&!d.info_action&&!d.close_member_first&&!d.replacement', 'if(!valid(f)||f.graph.generic_npc_opening||!f.resumed_gives.empty()||f.universal||f.inquiry||(f.farewell&&!f.farewell->seed))return {}',
             'proof=f.info_reads.find(id)', 'proof==f.info_reads.end()||!proof->second', 'next.origin!=next_', '!(before.graph==fresh.graph)', 'reply->next!=next.successors', 'pure_staged_npc(const Graph& g,const Node& n)', 'npc_after(before,*selected)!=reply',
             'giving!=reply||info_effect(*selected)', 'money_staged_npc_close(const Graph& g,const Node& n)', 'strip_dormant_leaves', 'close->finalizer', 'money_close_effect(before.graph,*giving,effect->second)', '!(*expected==fresh.bags)', 'before.effects.find(next.effect)', 'stageable(closing->second)',
             'reactive_member_reply(const Graph& g,const Node& n)', 'cold->next==warm->next', 'npc_after(fresh,*fresh_selected)!=fresh_reply', 'result.next=choices(f,warm->next)', 'std::move(gives),true}',
             'grants!=next.gives', 'choices(fresh,next.successors)', 'f.resumed_gives!=frame_->resumed_gives', 'current[n].id!=offer_->options[n].id', 'candidate',
             'result.quest=intermediate->second;result.resume=Continuation{token', 'pure_closing_replies(f.graph,*n)', 'strip_dormant_leaves(Graph& g)', 'dormant_leaf(const Graph& g', 'ids.insert(n.id).second)return', 'dormant.count(n.id)!=0']:
 assert want in g,want
for want in ['bool(resume_graph)!=bool(resumed_gives)', '!sd::stageable_topic(*resume_graph)', 'std::any_of(topic_shape.begin(),topic_shape.end()', '!metadata::loaded_graph(actual,*graph)', 'known->count(id)&&!resumed_gives->count(id)',
             'sd::info_predicate(*known,frame.info_reads,id,true)', 'frame.resumed_gives=*resumed_gives', '!(frame.graph==*resume_graph)', 'remote_bag_read||!giving||!sd::stageable_effect(inspected->frame.graph,*giving,*step->quest)',
             'managed_conversations().bound(visit,next->frame.scope)', '!managed_conversations().occupied(next->frame.scope,&visit)', 'visit.resume(inspected->frame,next->frame,*step->resume,Clock::now())',
             'managed_conversations().invalidate_after_write()', 'if(step->resume->reactive)', 'npc_wallet_close=s->managed&&!roles->at(n.id)', 'exact,wallet}', 'reactive_passive=s->managed&&warm']:
 assert want in n,want
assert 'if(stock_quest_inquiry::find(g.id))return false' in g
assert 'if(f.inquiry)return stock_inquiry_frame(f)' in g
start=n.index('const auto outcome=execute(&terminal,ticket,witness,*receipt,exclusive,read_actor);')
assert start<n.index('if(step->resume){',start)<n.index('visit.finish_terminal(inspected->frame',start)<n.index('return {Status::committed',start)<n.index('visit.resume(inspected->frame',start)<n.index('visit.clear();return {Status::committed',n.index('visit.resume(inspected->frame',start))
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
  for file,topic,phrase,flag,successors in [
   ('dialogs_zaton.xml','zat_b7_bandit_boss_sultan_b7_give_task_dialog','1','zat_b7_bandit_boss_sultan_b7_give_task_dialog_told',['11','12']),
   ('dialogs_zaton.xml','zat_a2_stalker_barmen_b30_about_compass','1','zat_b30_about_compass_told',['11','12']),
   ('dialogs_jupiter.xml','jup_b220_trapper_burers_hunt','1','jup_b208_burers_hunt_about',['11','12']),
   ('dialogs_jupiter.xml','jup_b43_stalker_assistant_bunker_contract','111','jup_b43_contract_told',['1111','1112']),
   ('dialogs_jupiter.xml','jup_b4_monolith_squad_leader_need_help','111','jup_b4_monolith_squad_leader_need_help_told',['1111','1112'])]:
   root=ET.fromstring(archive.read('configs/gameplay/'+file).decode('cp1251'))
   dialog=root.find('.//dialog[@id="'+topic+'"]');assert dialog is not None and not dialog.findall('precondition')
   nodes={n.attrib['id']:n for n in dialog.findall('phrase_list/phrase')};roles={};pending=[('0',True)]
   while pending:
    id,member=pending.pop()
    if id in roles:
     assert roles[id]==member;continue
    roles[id]=member;pending.extend((x.text.strip(),not member) for x in nodes[id].findall('next'))
   response=nodes[phrase]
   assert not roles[phrase] and [x.text.strip() for x in response.findall('give_info')]==[flag]
   assert [x.text.strip() for x in response.findall('next')]==successors and not response.findall('action') and not response.findall('precondition')
   assert all(roles[id] for id in successors)
  # Exact original Vano recruitment path. The earlier XML give makes
  # its original NPC reply 2 eligible before the separate 5000 payment.
  root=ET.fromstring(archive.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251'))
  vano=root.find('.//dialog[@id="jup_a10_stalker_vano_outfit_money_yes"]')
  nodes={n.attrib['id']:n for n in vano.findall('phrase_list/phrase')};told='jup_a10_stalker_vano_outfit_money_yes_told'
  assert nodes['0'].findtext('give_info')==told and [x.text.strip() for x in nodes['0'].findall('next')]==['1','2']
  assert nodes['1'].findtext('dont_has_info')==told and nodes['1'].findtext('give_info')==told and nodes['2'].findtext('has_info')==told
  assert [x.text.strip() for x in nodes['1'].findall('next')]==[x.text.strip() for x in nodes['2'].findall('next')]==['11','12','13']
  assert nodes['11'].findtext('action')=='dialogs_jupiter.jup_a10_actor_give_outfit_money' and nodes['11'].findtext('give_info')=='jup_a10_stalker_vano_get_money'
  debt=root.find('.//dialog[@id="jup_a10_vano_give_duty"]');nodes={n.attrib['id']:n for n in debt.findall('phrase_list/phrase')}
  payment=nodes['1111111'];assert payment.findtext('give_info')=='jup_a10_vano_give_task' and payment.findtext('action')=='dialogs_jupiter.jup_a10_vano_give_money'
  assert payment.findtext('next')=='11111111' and nodes['11111111'].findtext('action')=='dialogs.break_dialog' and nodes['11111111'].findtext('is_final')=='1'
  assert not nodes['11111111'].findall('give_info') and not nodes['11111111'].findall('next')
  assert (nodes['12'].findtext('text') or '')=='' and all(n.tag=='text' for n in nodes['12']) and all(x.text!='12' for n in nodes.values() for x in n.findall('next'))
assert 'stock_dialogue::strip_dormant_leaves(out)' in r('adapters/openxray16/typed_stock_metadata.hpp')
print('PASS: intermediate original canonical story give, fresh exact authored continuation and single-write gate (source only)')
