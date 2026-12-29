#!/usr/bin/env python3
"""Original travel scenario save must settle before stock dialogue can advance."""
from pathlib import Path
import argparse, hashlib, re, zipfile, xml.etree.ElementTree as ET
p=argparse.ArgumentParser();p.add_argument('engine',type=Path);p.add_argument('--private-input',type=Path);args=p.parse_args()
root=Path(__file__).resolve().parents[1];a=root/'adapters/openxray16';t=root/'tools'
h=(a/'stock_route_autosave.hpp').read_text();n=(a/'stock_route_autosave_native.inc').read_text();patch=(t/'patch_dialogue.py').read_text();save=(a/'party_rollback_runtime.inc').read_text()
assert 'active->feedback(slot,serial,verified)' in h and 'if(!required_||seen_||!packet_||serial!=packet_||!slot||!matches(slot))' in h
assert 'active->packet(slot,serial)' in h and 'stock_route_autosave::observe_packet(local_stock_save->request.value.slot,local_stock_save->request.serial)' in save
assert 'stock_route_autosave::observe_feedback(exact_slot,recorded?stock_save_result->serial:0,ok)' in save
assert 'stock_route_autosave::owns_slot' in save and 'stock_route_autosave::observe_feedback' in save
for token in ('stock_route_autosave::Guard','stock_route.denied()','stock_route.finish()','m_SaidPhraseID = oxrmp_previous_phrase','m_bFirstIsSpeaking = first_is_speaking'):
    assert token in patch,token
for token in ('mounted_slice','orig::code','orig::environment','stock_registry_xml::source','original_surge_task::cop_resource','stock_save_request::valid_slot','stock_route_autosave::binding','attempt_->settled()','same_helper(topic,data->m_ScriptDialogHelper)','nodes!=data->m_PhraseGraph.vertices().size()','p->GetScriptHelper()!=chosen'):
    assert token in n,token
assert 'M_CHANGE_LEVEL' not in n and 'OnReceiveInfo' not in n and 'TransferInfo(' not in n
# No remote route mutates a flag through a new local shortcut: the chosen
# exact original silent NPC helper is reachable only after the actual
# capture image, retired old role, and verified stock save feedback.
for token in ('RemoteEscrow','remote_capture_required','observe_remote_capture','confirm_remote_retirement','remote_capture_ready'):
    assert token in h and token in (save+n),token
assert n.index('before->save->Action(')<n.index('execution.escrow.consume(attempt.settled(),same_scene)')<n.index('after->reply->Action(')
assert n.index('execution.escrow.consume(attempt.settled(),same_scene)')<n.index('target.emplace(PaidPending{')<n.index('bool try_paid_member(')
for token in ('receipt.offer().base==pending.saved','old.scope.lease_life.alive()','scope.lease_life.same_retirement_origin','amount!=old.money',
              'currency::managed_observed_wallet_available','currency::managed_observed_wallet_reward','member_after.money=*amount-terms.price',
              'npc_after.money+=terms.price','*host_after==*story_before','current.claimed=true','current.fee()||current.fault','paying_action=&payment'):
    assert token in n,token
assert 'stock_route_autosave::paid_action(action.c_str()' in patch and 'if (oxrmp_fee>0) continue' in patch
assert 'stock_route_autosave::observe_remote_wallet(image.durable.member.key,member->state.money)' in save
assert 'remote_binding_current(selected,true)' in n and 'remote_binding_current(selected,false)' in n and 'exact_info_append' in n
assert 'cop_resource("$game_config$",guide_logic_path,guide_logic_pin)' in n
assert 'exact_remote_close(*g_actor,*guide)' in n and n.count('binding::exact_stop_talk')==2
assert 'stock_close?26:object_lookup?16:4' in (a/'stock_actor_wallet_binding_native.hpp').read_text()
assert save.index('stock_route_autosave::observe_remote_capture(image.durable.member.key)')<save.index('stock_route_autosave::confirm_remote_retirement()')
route=(a/'runtime_impl.hpp').read_text();assert route.index('stock_route_autosave::tick_remote()')>route.index('remote_join_menu::host_transfer().visit_native_owner(')
typed=(a/'typed_stock_native.inc').read_text();assert 'step->stock_route_choice' in typed and 'stock_route_autosave::stage_remote(*original_request,*owner' in typed
# Zulus save is the NPC's question, not the following player response.
assert 'if(npc_save(r))std::swap(first,second)' in n
assert 'actor_=npc_save(*rule_)?second:first;npc_=npc_save(*rule_)?first:second' in n
assert 'before->save->Action(before->guide,g_actor,rule->topic.data(),rule->phrase.data())' in n
for evidence in ('zulus_suit(*g_actor)','stock_zulus_counter::review','zulus_current(pending_zulus->request,*stock)',
                 'old.zulus_task==actual.task','new_zulus_role(*pending_zulus,scope,receipt)','pending_zulus.reset(); // one exact resumed member choice',
                 'stock->native.reply->Action(g_actor,stock->native.guide,zulus_topic.data(),"11")'):
    assert evidence in n,evidence
assert 'stock_route_autosave::zulus_resume_ready' in typed and 'stock_route_autosave::finish_zulus' in typed
assert 'f.zulus_after_save' in (a/'stock_dialogue_graph.hpp').read_text()
# The full crew branch must invoke stock row 2 (save), then exact member
# row 21 only after common capture/retirement/verified named writer. Never
# treat it as the partial 11/12 branch or add a second confirmation.
assert 'zulus_full_crew' in typed and 'zulus_branch' in typed
for evidence in ('const bool all_three=full->passed','full->passed==not3->passed',
                 'const auto save_id=all_three?"2":"1"','const auto finish_id=all_three?"21":"11"',
                 'zulus_full_ui(*g_actor)','old.zulus_full_crew==actual.full_crew',
                 'if(selected.zulus_full_crew)','after->native.reply->Action(g_actor,after->native.guide,zulus_topic.data(),"21")',
                 'zulus_ui_settled(*g_actor)','!old.scope.lease_life.alive()'):
    assert evidence in n,evidence
assert n.index('execution.escrow.consume(attempt.settled(),same_scene)')<n.index('if(selected.zulus_full_crew)')<n.index('after->native.reply->Action(g_actor,after->native.guide,zulus_topic.data(),"21")')
assert 'stock_route_autosave::cutscene_binding::capture_level(luaState)' in (t/'patch_openxray.py').read_text()
assert 'stock_route_autosave::cutscene_binding::capture_game(luaState)' in (t/'patch_typed_stock_metadata.py').read_text()
assert 'stock_route_autosave::cutscene_binding::capture_hud(luaState)' in (t/'patch_typed_stock_metadata.py').read_text()


# Every paid continuation is bound to the exact host-derived offer at
# selection, before save, and again after the new role on that same base.
for token in ('route->fare!=offered','before->fare!=selected.fare','route->fare!=old.fare',
              'current.fare.topic!=topic','std::string_view(current.fare.finish)!=phrase',
              'paying_contact->fare.section','route_payment(vm,*terms','pilot_logic()',
              'const tq::MintReward fee{terms.callback,terms.price,false,true,false}'):
    assert token in n,token
assert 'pilot_start&&sd::surge_condition_name(callback)' in typed
for evidence in ('zaton_return_wallet(vm,*terms','stock_alife_condition::loaded(vm,mounted)','stock_alife_condition::loaded(vm,positive)',
                 'inspect_return_wallet','lua_rawequal(vm,pos,-1)','fee_turn(current.fare','close_turn(current.fare',
                 'actions[close_first?1:0]!=terms->callback','topic==to_pripyat&&(!known->count("zat_b107_evacuation_info_full")',
                 '!funded(*old.fare,*amount)','!funded(*terms,*money)'):
    assert evidence in n,evidence
assert 'sd::shown_route_fare(inspected->frame.graph)' in typed
assert '(!pilot||topic==to_pripyat)&&!original_surge_task::cop_resource' in n
assert 'price<=t.threshold&&money>=t.threshold' in h
assert 'closed==t.close_first' in h and '!closed&&(t.close_first?' in h
# Physical X8 use must not enter the real stock ph_idle callback until the
# same authored named stock save has actually published its common base.
# The untouched callback may only acknowledge that one duplicate packet.
openxray=(t/'patch_openxray.py').read_text()
assert 'PhysicalGuard oxrmp_physical_route(*this,obj)' in openxray
assert openxray.index('if (oxrmp_physical_route.denied()) return false;')<openxray.index('return oxrmp_physical_route.finish();')
for evidence in ('typeid(button)!=typeid(CPhysicObject)','OXRMP_StockQuestPickupUseCallback()',
                 'lift_lua::string_field(vm,storage,"ini_filename",r.path)','orig::member(vm,action,"use_callback")',
                 'stock_task_shared_effect::exact_shape(vm,row,effects)','same("on_info",r.info)','same("on_use",r.use)',
                 'inventory().Get("zat_a23_labx8_key",true)','HasInfo("pri_b306_lift_generator_started")',
                 'Console->Execute(("save "+slot).c_str())','save.verified_serial()',
                 'bootstrap::newer(after->package.base,before->package.base)','lift_current(button,*rule)!=1',
                 'lift_pass->slot==slot&&lift_pass->serial&&lift_pass_current(*lift_pass)','lift_pass->fault=true'):
    assert evidence in n,evidence
assert 'value->update?stock_route_autosave::consume_physical_replay' in save
assert 'StockSaveFeedback{value->slot,history,true,*prior}' in save
assert save.index('if(stock_route_autosave::physical_replay_active())')<save.index('DeferredStockSave request{*value')
assert 'physical_replay_feedback(exact_slot,recorded?stock_save_result->serial:0,ok)' in save
assert 'if(!shared_native_host()||user!=g_actor||!psActorFlags.test(AF_IMPORTANT_SAVE))return;' in n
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
        # Actual Pilot edges, dormant insufficient-funds row, no synthetic
        # transport: a stock area restrictor owns every transition.
        zd=ET.fromstring(ar.read('configs/gameplay/dialogs_zaton.xml').decode('cp1251'))
        starter=zd.find('dialog[@id="zat_b215_stalker_guide_start"]')
        srrows={q.get('id'):q for q in starter.findall('phrase_list/phrase')}
        assert {k for k,q in srrows.items() if q.findall('give_info')}=={'11','61'}
        assert all(srrows[k].findtext('give_info')=='zat_b215_first_meet' for k in ('11','61'))
        zs=sr.read('scripts/dialogs_zaton.script')
        profile=ar.read('configs/creatures/spawn_sections_zaton.ltx')
        for arrival,source_level,script,sha in (('jupiter','zaton','zat_b215_logic_zaton','946ab828c8f73917dc8deeb9dfeb955a927c3d1c'),
                                                 ('zaton','jupiter','zat_b215_logic_jupiter','723619efe02398c426e1cb25e3385d6cb24fdc7e')):
            topic='zat_b215_stalker_guide_to_'+arrival; d=zd.find('dialog[@id="'+topic+'"]')
            seq=lambda q,k:[e.text for e in q.findall(k)]
            assert seq(d,'has_info')==['zat_b215_asked_about_locations'] and seq(d,'precondition')==['dialogs.level_'+source_level]
            assert ('[zat_b215_stalker_guide_'+source_level+']:stalker').encode() in profile
            logic=ar.read(f'configs/scripts/{source_level}/{script}.ltx')
            assert hashlib.sha1(logic).hexdigest()==sha and ('+zat_b215_guide_to_'+arrival).encode() in logic
            q={p.get('id'):p for p in d.findall('phrase_list/phrase')}
            for id,variant,cost,begin,end in [('1','rich',3000,46572,46700),('2','poor',1000,46164,46292)]:
                assert seq(q[id],'precondition')==['dialogs.is_surge_not_running']
                assert seq(q[id],'has_info' if id=='2' else 'dont_has_info')==['zat_b215_gave_maps']
                assert set(seq(q[id],'next'))=={id+'1',id+'2',id+'3'}
                assert seq(q[id+'1'],'precondition')==['dialogs_zaton.zat_b215_actor_has_money_'+variant]
                assert seq(q[id+'2'],'precondition')==['dialogs_zaton.zat_b215_actor_has_no_money_'+variant]
                assert seq(q[id+'3'],'next')==seq(q[id+'3'],'action')==seq(q[id+'3'],'precondition')==[]
                assert seq(q[id+'1'],'next')==[id+'11']
                assert seq(q[id+'11'],'action')==['dialogs_zaton.zat_b215_relocate_money_'+variant,'dialogs.break_dialog']
                assert seq(q[id+'11'],'give_info')==['zat_b215_guide_to_'+arrival] and not q[id+'11'].findtext('text')
                assert zs[:begin].endswith(('function zat_b215_relocate_money_'+variant+'(first_speaker, second_speaker)').encode())
                assert re.fullmatch(rb'\s*local (\w+) = '+str(cost).encode()+rb'\s+dialogs\.relocate_money_from_actor\(first_speaker, second_speaker, \1\)\s+end',zs[begin:end])
        # Distinguish original conditional action order from attractive but
        # incorrect dialogue identifiers: no guessed 10,000-ruble charge.
        pri=zd.find('dialog[@id="zat_b215_stalker_guide_to_pripyat"]')
        assert seq(pri,'has_info')==['zat_b215_asked_about_locations','zat_b107_evacuation_info_full','pri_a16_stalker_guide_met']
        q={row.get('id'):row for row in pri.findall('phrase_list/phrase')}
        for id,variant,cost,begin,end in [('4','rich',6000,46780,46908),('5','poor',4000,46372,46500)]:
            assert seq(q[id],'precondition')==['dialogs.level_zaton','dialogs.is_surge_not_running']
            assert seq(q[id],'has_info' if id=='5' else 'dont_has_info')==['zat_b215_gave_maps']
            assert seq(q[id],'next')==[id+'1',id+'2',id+'3']
            assert seq(q[id+'1'],'precondition')==['dialogs_zaton.zat_b215_actor_has_money_'+variant+'_pripyat']
            assert seq(q[id+'2'],'precondition')==['dialogs_zaton.zat_b215_actor_has_no_money_poor_pripyat']
            assert not seq(q[id+'3'],'next') and not seq(q[id+'3'],'action') and not seq(q[id+'3'],'give_info')
            assert seq(q[id+'11'],'action')==['dialogs.break_dialog','dialogs_zaton.zat_b215_relocate_money_'+variant+'_pripyat']
            assert seq(q[id+'11'],'give_info')==['zat_b215_guide_to_pripyat'] and not q[id+'11'].findtext('text')
            assert zs[:begin].endswith(('function zat_b215_relocate_money_'+variant+'_pripyat(first_speaker, second_speaker)').encode())
            assert re.fullmatch(rb'\s*local (\w+) = '+str(cost).encode()+rb'\s+dialogs\.relocate_money_from_actor\(first_speaker, second_speaker, \1\)\s+end',zs[begin:end])
        ju=ET.fromstring(ar.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251'))
        dst=ju.find('dialog[@id="jup_b43_stalker_assistant_guide_to_zaton"]');assert seq(dst,'has_info')==['pri_a16_stalker_guide_met']
        q={row.get('id'):row for row in dst.findall('phrase_list/phrase')}
        for id in ('2','3'):
            assert seq(q[id],'precondition')==['dialogs.level_pripyat','dialogs.is_surge_not_running']
            assert seq(q[id],'has_info' if id=='3' else 'dont_has_info')==['zat_b215_gave_maps']
            assert seq(q[id],'next')==['21','23','22']
        assert seq(q['21'],'precondition')==seq(q['22'],'precondition')==['dialogs_pripyat.jup_b43_actor_has_10000_money']
        assert seq(q['23'],'precondition')==['dialogs_pripyat.jup_b43_actor_do_not_has_10000_money']
        assert seq(q['22'],'next')==['221'] and not seq(q['221'],'action') and not seq(q['221'],'give_info')
        assert seq(q['211'],'action')==['dialogs_pripyat.pay_cost_to_guide_to_zaton','dialogs.break_dialog']
        assert seq(q['211'],'give_info')==['jup_b43_teleport_actor_from_pripyat_to_zaton']
        ps=sr.read('scripts/dialogs_pripyat.script')
        assert ps[:1284].endswith(b'function pay_cost_to_guide_to_zaton(first_speaker, second_speaker)')
        assert re.fullmatch(rb'\s*if has_alife_info\("zat_b215_gave_maps"\) then\s*dialogs\.relocate_money_from_actor\(first_speaker, second_speaker, 1000\)\s*else\s*dialogs\.relocate_money_from_actor\(first_speaker, second_speaker, 3000\)\s*end\s*end',ps[1284:1497])
        assert ps[:1646].endswith(b'function jup_b43_actor_has_10000_money(first_speaker, second_speaker)')
        assert re.fullmatch(rb'\s*if has_alife_info\("zat_b215_gave_maps"\) then\s*return db\.actor:money\(\) >= 3000\s*end\s*return db\.actor:money\(\) >= 5000\s*end',ps[1646:1773])
        assert ps[:1853].endswith(b'function jup_b43_actor_do_not_has_10000_money(first_speaker, second_speaker)')
        assert re.fullmatch(rb'\s*return not jup_b43_actor_has_10000_money\(first_speaker, second_speaker\)\s*end',ps[1853:1932])
        # Exact originally supplied native elevator sources. No stock files
        # are shipped: only these bounded proof fields are maintained here.
        for path,sha,active,slot,flag,teleport in (
            ('configs/scripts/pripyat/pri_b306_ph_button.ltx','7d24337c130c0dafa56d9d58772f0641b79a2de0','ph_idle@open','st_save_uni_pri_to_labx8','+pri_b306_actor_to_lab','pri_b306_actor_lc_walk'),
            ('configs/scripts/labx8/lx8_lift_button.ltx','c790af06d1968c83826451152a430c5459d2775a','ph_idle@closed','st_save_uni_labx8_to_pri','','lx8_actor_walk:lx8_actor_look')):
            raw=ar.read(path);assert hashlib.sha1(raw).hexdigest()==sha
            source_text=raw.decode('cp1251');a=source_text.index('['+active+']');end=source_text.find('\r\n[',a+1)
            row=''.join(source_text[a:end].split());expected='ph_idle@teleport%=scenario_autosave('+slot+')'+flag+'=disable_ui=run_postprocess(fade_in)%'
            assert 'on_use='+expected in row and 'actor_has_item(zat_a23_labx8_key)' in row
            assert '20|ph_idle@in%=run_postprocess(black:3009:true)=teleport_actor('+teleport+')%' in ''.join(source_text.split())
            assert '10|ph_idle@out%=stop_postprocess(3009)%' in ''.join(source_text.split()) and '=enable_ui%' in source_text
        ph=sr.read('scripts/ph_idle.script');assert hashlib.sha1(ph).hexdigest()=='610f283e6d667d61ae4922ccaff96bb8065d2e85'
        assert ph[:1543].endswith(b'function action_idle:use_callback(obj, actor)') and b'xr_logic.pick_section_from_condlist(db.actor, self.object, self.st.on_use.condlist)' in ph[1543:1759]
        logic_source=sr.read('scripts/xr_logic.script');assert hashlib.sha1(logic_source).hexdigest()=='f527796a762a0b8ad857609e2a143c5aa139881b'
        assert b'db.storage[npc_id].overrides = cfg_get_overrides(ini, section, npc)' in logic_source
        assert b'"CPhysicObject"' in sr.read('scripts/class_registrator.script') and b'"O_PHYS_S"' in sr.read('scripts/class_registrator.script')
        free=ET.fromstring(ar.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251')).find('dialog[@id="jup_b43_stalker_assistant_guide_to_jupiter"]')
        assert [x.text for x in free.findall('precondition')]==['dialogs.level_pripyat']
        assert [x.text for x in free.findall('has_info')]==['pri_a16_stalker_guide_met']
        rows={q.get('id'):q for q in free.findall('phrase_list/phrase')}
        assert [v.text for v in rows['0'].findall('next')]==['1','2'] and [v.text for v in rows['1'].findall('next')]==['11','12']
        assert [v.text for v in rows['1'].findall('precondition')]==['dialogs.is_surge_not_running']
        assert [v.text for v in rows['2'].findall('precondition')]==['dialogs.is_surge_running']
        assert [v.text for v in rows['11'].findall('next')]==['111'] and not rows['12'].findall('next')
        assert [v.text for v in rows['111'].findall('action')]==['dialogs.break_dialog'] and not rows['111'].findall('next')
        assert [v.text for v in rows['111'].findall('give_info')]==['jup_b43_teleport_actor_from_pripyat_to_jupiter'] and not rows['111'].find('text').text
        assert b'[jup_b43_stalker_assistant_pri]:jup_b43_stalker_assistant' in ar.read('configs/creatures/spawn_sections_jupiter.ltx')
        logic=ar.read('configs/scripts/jupiter/jup_b43_actor_teleport_restrictor.ltx')
        assert len(logic)==2173 and hashlib.sha1(logic).hexdigest()=='f154124a7faee1a5bc4cd6912a361dc8a77edec6'
        assert b'=teleport_actor(pri_teleport_actor_from_pripyat_to_zaton_walk:pri_teleport_actor_from_pripyat_to_zaton_look) +jup_b43_zaton_out_base_teleport' in logic
        assert b'{=actor_on_level(zaton) +jup_b43_zaton_out_base_teleport}' in logic
        assert b'{=actor_on_level(pripyat) +jup_b43_pripyat_out_base_teleport}' in logic
        departure=ar.read('configs/scripts/zaton/zat_b215_logic_zaton.ltx')
        assert b'{+zat_b215_guide_to_pripyat} sr_idle@to_pri' in departure and b'=teleport_actor(zat_b215_pripyat_temp_walk:zat_b215_pripyat_temp_look)' in departure and b'+jup_b43_pripyat_out_base_teleport%' in departure
        assert b'{+jup_b43_teleport_actor_from_pripyat_to_jupiter} sr_idle@from_pripyat_to_jupiter' in logic
        assert b'=teleport_actor(pri_teleport_actor_from_pripyat_to_jupiter_walk:pri_teleport_actor_from_pripyat_to_jupiter_look)' in logic
        paid=ET.fromstring(ar.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251')).find('dialog[@id="jup_b43_stalker_assistant_guide_to_pripyat"]')
        rows={q.get('id'):q for q in paid.findall('phrase_list/phrase')}
        assert rows['11'].findtext('precondition')=='dialogs_jupiter.jup_b43_actor_has_5000_money' and rows['12'].findtext('precondition')==rows['11'].findtext('precondition')
        assert rows['13'].findtext('precondition')=='dialogs_jupiter.jup_b43_actor_do_not_has_5000_money'
        assert [x.text for x in rows['11'].findall('next')]==['111'] and [x.text for x in rows['12'].findall('next')]==['121']
        assert [x.text for x in rows['111'].findall('action')]==['dialogs_jupiter.pay_cost_to_guide_to_pripyat','dialogs.break_dialog']
        assert rows['111'].findtext('give_info')=='jup_b43_teleport_actor_from_jupiter_to_pripyat'
        assert b'=teleport_actor(jup_teleport_actor_from_jupiter_to_pripyat_walk:jup_teleport_actor_from_jupiter_to_pripyat_look)' in logic
        jupiter=sr.read('scripts/dialogs_jupiter.script')
        assert b'dialogs.relocate_money_from_actor(first_speaker, second_speaker, 5000)' in jupiter[35589:35667]
        assert b'actor:transfer_money(num, victim)' in wrappers[14794:15063]
        zulus=ET.fromstring(ar.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251')).find('dialog[@id="jup_b15_zulus_go_to_pripyat"]')
        rows={q.get('id'):q for q in zulus.findall('phrase_list/phrase')}
        assert [x.text for x in rows['0'].findall('next')]==['1','2','3','4'] and not rows['0'].findall('action')
        assert rows['1'].findtext('action')==rows['2'].findtext('action')=='dialogs.save_jup_b218_travel_jup_to_pas'
        assert [x.text for x in rows['1'].findall('next')]==['11','12'] and rows['2'].findtext('next')=='21'
        assert [x.text for x in rows['11'].findall('action')]==['dialogs.break_dialog'] and rows['11'].findtext('give_info')=='jup_b218_gather_squad_complete'
        assert not rows['12'].findall('give_info') and not rows['12'].findall('action')
        assert [x.text for x in rows['21'].findall('action')]==['dialogs.disable_ui','dialogs.break_dialog']
        assert rows['21'].findtext('is_final')=='1' and rows['21'].findtext('give_info')=='jup_b218_gather_squad_complete' and not rows['21'].findall('next')
        assert [x.text for x in rows['2'].findall('precondition')]==['dialogs_jupiter.jup_b218_counter_equal_3','dialogs.is_surge_not_running','dialogs_jupiter.jup_b15_actor_sci_outfit']
        # Loaded prototype slices and exact native binding roots, including
        # the original local captured restoration values, not copied Lua.
        assert wrappers[:20538].endswith(b'function disable_ui(first_speaker, second_speaker)') and wrappers[20538:20598].endswith(b'end')
        assert effects[:1481].endswith(b'function disable_ui(actor, npc, p)') and effects[1481:1938].endswith(b'end')
        assert effects[:84103].endswith(b'function disable_actor_nightvision(actor, npc)') and effects[84103:84283].endswith(b'end')
        assert effects[:84582].endswith(b'function disable_actor_torch(actor, npc)') and effects[84582:84724].endswith(b'end')
        assert b'local ui_active_slot = 0' in effects[:1481] and b'local actor_nightvision = false' in effects[:84103] and b'local actor_torch\t\t= false' in effects[:84582]
        assert b'db.actor:object("device_torch")' in effects[84103:84283] and b'db.actor:object("device_torch")' in effects[84582:84724]
        assert b'level.disable_input()' in effects[1481:1938] and b'level.hide_indicators_safe()' in effects[1481:1938]

        assert b'object("scientific_outfit") ~= nil' in jupiter[48762:48822] and b'object("scientific_outfit") == nil' in jupiter[48893:48953]
        cutscene=ar.read('configs/scripts/jupiter/jup_b219_sr_control.ltx')
        assert hashlib.sha1(cutscene).hexdigest()=='92fc24bcb2a3d79b530d152e689e0ef9c1d3efd3' and b'{+jup_b218_gather_squad_complete} sr_idle@destroy' in cutscene
        assert b'=teleport_actor(jup_b219_actor_levelchanger_walk:jup_b219_actor_levelchanger_look)' in cutscene
    print('PRIVATE_COP_TRAVEL_AUTOSAVE_OK',len(rules),'original choices, free and exact paid remote continuation, runtime untested')
print('STOCK_ROUTE_AUTOSAVE_SOURCE_OK verified stock writer feedback precedes advancing original route dialogue')
