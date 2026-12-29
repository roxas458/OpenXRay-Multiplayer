"""Source audit only: original mounted PM AV after exact native source settlement."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:
        i=s.find(token,at);assert i>=0,token;at=i+len(token)
reg=read('adapters/openxray16/remote_inventory_registry.inc')
ordered(reg,'remote_inventory_gear','stock.reload_carried_pm','same_independent_equipment_peers','gear::journal().finish(role)','na::weapon_follows','na::matches_verb','note_paid_pm(step,true,denied.weapon.rounds==0)','remote_pm_discharge','consume_managed_discharge','Status::recovery','remote_inventory_capture','same_independent_equipment_peers','value.native_discharge=result.native_discharge','na::weapon_follows','na::matches_verb','note_paid_pm(step,false,false)')
body=read('adapters/openxray16/native_host_body_owner.inc')
ordered(body,'const auto paid=paid_pm_presentation()','r.animation.apply(*anim,*k,*motion,actual.step,weapon,landing,paid?&paid->cue:nullptr)','refresh_resources()','managed_avatar::capture','HostParticipant::note_paid_pm','active_role_.alive()','body_native_exact','managed_weapon_visual::sample','section_from_held(held->held->held)','r.paid_pm_sequence','r.paid_pm=','paid_pm_sound.play','HostParticipant::paid_pm_presentation','actor_->Visual()!=resources_->paid_pm->rig','held->held->native_item!=paid.item','held->held->model!=paid.cue.held_model','animation.paid_current(cue)','visual_overlay::active_clip','paid_pm.reset();resources_->paid_pm_sound.clear()')
anim=read('adapters/openxray16/managed_avatar_native.hpp')
ordered(anim,'paid_current(','paid_seen_','bool apply(','blend->Callback||blend->CallbackParam','native_pm_presentation::valid(*paid)','paid->serial>paid_seen_','paid_seen_=paid->serial','stock_weapon_animation::action_names','ID_Cycle_Safe(names[0]','def->StopAtEnd()','def->bone_or_part==next->parts[1]','start_paid=true','keep_paid=true','a.PlayCycle(next->parts[i],next->ids[i],TRUE,nullptr,nullptr)')
assert 'FireStart(' not in anim and 'g_SetAnimation(' not in anim and '->Reload(' not in anim
sound=read('adapters/openxray16/native_pm_sound.hpp')
ordered(sound,'recipe(const Cue& c)','pSettings->section_exist(section)','model_id(normalize_model(model))!=c.held_model','"snd_shoot"','"snd_reload_empty"','"snd_reload"','pSettings->section_exist(out.path.c_str())','FS.exist(file,"$game_sounds$"','void play(','c.serial<=heard_','heard_=c.serial','c.age_ms>=sound_ms','recipe(c)','sound_.create(stock->path.c_str(),st_Effect,SOUND_TYPE_NO_SOUND)','sound_.play_at_pos(nullptr','sound_.set_volume')
core=read('core/include/oxrmp/remote_native_party.hpp')
ordered(core,'native_pm_presentation::Cue action','s.gear->held!=native_pm_presentation::held_section(s.action)','native_pm_presentation::Cue own_action','native_pm_presentation::valid(f.own_action)','f.stamps[n].action.serial','gear->stock.held_model!=cue.held_model','cue_width=20','d[2]==2','cue_put','cue_get','cue_put(b,s.action,typed)','cue_put(b,f.own_action,typed)','stamp.action=*cue','f.own_action=*own','follows_action','newer.held_model==old.held_model','newer.age_ms>=old.age_ms','!follows_action(own_action_seen_','!follows_action(slot.action','p.own_action=frame_->own_action')
cap=read('adapters/openxray16/native_combat_capture.hpp')
ordered(cap,'gear->held==native_pm_presentation::held_section(paid->cue)','gear->stock.held_model==paid->cue.held_model','cue=paid->cue','if(paid->clip)','gear->stock.clip=paid->clip','rp::Source source','rp::valid(source)')
ep=read('net/src/checkpoint_native_party_endpoint.inc')
ordered(ep,'row->native.owner.same(source.role)','source.action','if(!visual.gear)visual.stamp.action={}','visual.lease.same_lifetime(lane.lease)','frame.own_action=visual.stamp.action','frame.stamps.push_back')
view=read('adapters/openxray16/remote_npc_display.hpp')
ordered(view,'paid_party->stamps.find(row.visual)','exact->actual->held_model==stamp->second.action.held_model','shown->moving,shown->direction,exact?&*exact:nullptr,paid','present_pm_audio','slot.role!=role||slot.birth!=birth','cue.age_ms+elapsed','slot.sound.play','p.own_action','native_combat::match(p.gear','gear->stock.held_model==id.action.held_model','remote_party_=current_remote_party','present_pm_audio(*remote_party_')
print('REMOTE_PAID_PM_AV_SOURCE_OK actual stock paid source/refill, installed finite torso blend and local original sound; exact signed role/gear/serial and no input or AI event')

cue=read('core/include/oxrmp/native_pm_presentation.hpp')
ordered(cue,'native_weapon::Section section','stock_section(const Cue& c)','Section::none)return "wpn_pm"','!native_weapon::private_spec(c.section))return nullptr','native_weapon::find(c.section)','held_section','section_from_held','native_weapon::private_specs','section_id(stock->name)','valid(const Cue& c)','stock_section(c)&&c.held_model')
ordered(core,'typed_cue_width=cue_width+2','d[2]==2||d[2]==3','cue_put','std::uint16_t(cue.section)','cue_get','native_weapon::Section(r.get(2))','typed=gait_wire||f.own_action.section','gait_wire?4:typed?3:2','const bool typed=d[2]>=3','newer.section==old.section')
assert 'gear->held==av::held_section(id.action)' in view
print('REMOTE_PAID_NATIVE_SIDEARM_AV_SOURCE_OK explicit Fort cue carries exact actual stock section; canonical OG2/OG3 unchanged, exact typed cue retained in bounded OG4 gait')

ordered(cue,'matches_visual_addons(const Cue& c','!c.serial||!valid(c)','Section::none)return actual==0',
        'private_spec(c.section)','native_weapon::private_fixed_scope(c.section)','actual==(fixed_scope?1u:0u)')
assert 'matches_visual_addons(s.action,s.gear->addons)' in core and 'matches_visual_addons(cue,gear->addons)' in core
assert 'matches_visual_addons(cue,held->held->addons)' in body and 'matches_visual_addons(paid.cue,held->held->addons)' in body
assert 'matches_visual_addons(paid->cue,gear->addons)' in cap and 'av::matches_visual_addons(id.action,gear->addons)' in view
assert 'matches_visual_addons(stamp->second.action,exact->addons)' in view
assert 'forged_scope.gear->rows[0].addons=3' in read('tests/native_guest_motion_input.cpp')
assert 'Section::svu,native_weapon::Section::g36,native_weapon::Section::l85' in read('tests/native_guest_motion_input.cpp')
assert 'abakan.gear->rows[0].addons=1;CHECK(!rp::valid(abakan))' in read('tests/native_guest_motion_input.cpp')
print('REMOTE_PAID_FIXED_SCOPE_AV_SOURCE_OK genuine original fixed-scope visual presence retains signed paid audio/animation of actual party row; all mutable addon mismatches still refused')
