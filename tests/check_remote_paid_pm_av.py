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

# Actual currently playing protected native torso, never the existing
# public NPC phase route or a local reload key.
ordered(anim,'observe_paid_reload','!paid_current(cue)','cue.kind!=native_pm_presentation::Kind::reload',
        'expected!=*paid_motion_','current_[1]!=expected','GetUpdateTracksCalback','GetBlendDestroyCallback',
        '(*parts_)[1]','LL_GetRootMotion(expected)','definition->flags&esmStopAtEnd',
        'LL_PartBlendsCount','LL_PartBlend','blend->Callback||blend->CallbackParam','blend->channel',
        'best->motionID!=expected','!best->playing','!best->stop_at_end','best->fall_at_end',
        'best->blendAmount-next<=.05f','best->timeTotal!=root->GetLength()','capture_reload_phase')
ordered(body,'Sample out{cue,resources_->animation.paid_current(cue)','visual_overlay::active_clip',
        'out.clip&&kind==visual_overlay::Kind::reload','resolve_local_clip(*anim,out.clip,kind)',
        'resources_->animation.observe_paid_reload(*anim,cue,motion)','valid_reload_phase')
ordered(cap,'gear->held==native_pm_presentation::held_section(paid->cue)','cue=paid->cue','if(paid->clip)',
        'const bool reload=cue.kind==native_pm_presentation::Kind::reload',
        'paid->reload_phase&&native_pm_presentation::valid_reload_phase','gear->stock.clip=paid->clip',
        'if(reload)reload_phase=paid->reload_phase','rp::Source source','source.reload_phase=std::move(reload_phase)','rp::valid(source)')
ordered(cue,'valid_reload_phase(const Cue&','cue.serial','cue.kind==Kind::reload','clip','visual_overlay::valid(*phase)',
        'phase->total_ms<=3000','phase->speed_milli>0','struct Sample')
ordered(core,'struct Source','std::optional<visual_overlay::ReloadPhase> reload_phase',
        's.reload_phase&&','s.gear->stock.kind!=nc::Kind::reload','valid_reload_phase(s.action,s.gear->stock.clip,s.reload_phase)',
        'f.stamps[n].reload_phase','gear->stock.kind!=nc::Kind::reload','valid_reload_phase(stamp.action,gear->stock.clip,stamp.reload_phase)',
        'reload_phase_width=7','mount_width+reload_phase_width','d[2]==7','reload_phase_put','reload_phase_get',
        'packed&0x8000u','phase_wire','phase_wire?7:gadget_wire?6','reload_phase_put(b,s.reload_phase)',
        'phase_wire=d[2]==7','reload_phase_get(r,stamp.reload_phase)','canonical.size()!=n-32',
        'same_action=id==slot.visual','stamp.reload_phase','phase_clip!=gear->stock.clip','phase->total_ms!=stamp.reload_phase->total_ms',
        'phase->part!=stamp.reload_phase->part','phase->at_ms>stamp.reload_phase->at_ms','slot={id',
        'nc::presentation','stamp.reload_phase','elapsed+frame_->gear->source_age_ms[index]',
        'age>=nc::view_ttl_ms','p.reload_phase_age_ms.emplace','companion_overlay','&row==current',
        'stamp->second.birth==current->birth','stamp->second.role==current->role','stamp->second.step==current->step',
        'valid_reload_phase','party.serial==party.gear->sequence','age->second>=party.gear->source_age_ms[index]',
        'out->actual->reload_phase=stamp->second.reload_phase','out->reload_phase_sequence')
ordered(ep,'source.action,source.gait,source.torso,source.detector,source.reload_phase',
        'if(!visual.gear)visual.stamp.reload_phase.reset()','frame.stamps.push_back')
ordered(view,'paid_party&&combat==paid_party->gear','remote_live_scene::party::companion_overlay(*paid_party,observed)',
        'current_remote_party(','rs::party::companion_overlay(p,gear)','phases!=p.reload_phase_age_ms.size()',
        'same_remote_party','a.reload_phase_age_ms.size()!=b.reload_phase_age_ms.size()')
ordered(view,'seeded_paid_reload_','bool correct_reload_phase','corrected_reload_=overlay->reload_phase_sequence;return true;',
        'observed_started_=false;corrected_death_=0;seeded_paid_reload_=0',
        'corrected_reload=correct_reload_phase(*anim,key,overlay)','if(corrected_reload)seeded_paid_reload_=actual_shot',
        'if(seeded_paid_reload_!=actual_shot){hide();return;}','anim->UpdateTracks()')
assert 'r.domain!=Domain::npc' in read('core/include/oxrmp/native_combat.hpp') # unchanged separate OV9 NPC phase
fixture=read('tests/native_guest_motion_input.cpp')
ordered(fixture,'auto phased=detector_frame','phased.stamps[0].reload_phase=vo::ReloadPhase',
        'phase_bytes[2]==7','!phase_read->gear->rows[0].stock.reload_phase','!nc::valid(legacy)',
        'phase_mirror.apply(phased','reload_phase_age_ms.at(21)==105','!rp::companion_overlay(*phase_view,&detached)',
        'retired->reload_phase_age_ms.empty()','phase_mirror.apply(advance','!phase_mirror.apply(backwards',
        'withdrawn.stamps[0].reload_phase.reset()','phase_mirror.apply(withdrawn','!phase_mirror.apply(backwards',
        '++backwards.stamps[0].action.serial','phase_mirror.apply(backwards')
print('REMOTE_PAID_RELOAD_PHASE_SOURCE_OK exact active native finite torso blend, same signed OG7 gear/role/step/clip, monotone phase, bounded local age and no legacy NPC change')

# Optional read-only original CoP oracle. Exact stock animation group and
# ordinary reload construction, never copy retail data or guess a cycle.
import sys,zipfile
if len(sys.argv)>2:
    engine=Path(sys.argv[1])
    stock=(engine/'src/xrGame/ActorAnimation.cpp').read_text(encoding='utf-8-sig')
    ordered(stock,'reload = K->ID_Cycle_Safe','"_reload_0"','reload_1 = K->ID_Cycle_Safe','"_reload_1"','reload_2 = K->ID_Cycle_Safe','"_reload_2"')
    sections={}
    with zipfile.ZipFile(sys.argv[2]) as z:
        for path in z.namelist():
            if not path.startswith('configs/weapons/') or not path.endswith('.ltx'):continue
            current=None
            for raw in z.read(path).decode('cp1251').splitlines():
                line=raw.split(';',1)[0].strip()
                if line.startswith('[') and ']' in line:
                    current=line[1:line.index(']')].strip()
                    parent=line[line.index(']')+1:].strip().lstrip(':').strip().split(',')
                    sections[current]=([p.strip() for p in parent if p.strip()],{})
                elif current and '=' in line:
                    key,value=line.split('=',1);sections[current][1][key.strip()]=value.strip()
    def resolve(name,seen=frozenset()):
        if name in seen or name not in sections:return {}
        parents,own=sections[name];v={}
        for parent in parents:v.update(resolve(parent,seen|{name}))
        v.update(own);return v
    groups={1:('pm','fort','colt1911','desert_eagle','hpsa','beretta','walther','sig220','usp'),
            2:('abakan','g36','l85','ak74','lr300','sig550','svd','svu'),8:('mp5','ak74u')}
    for slot,names in groups.items():
        for name in names:
            config=resolve('wpn_'+name)
            assert config['animation_slot']==str(slot) and 'tri_state_reload' not in config,name
    assert sum(map(len,groups.values()))==19
    print('PRIVATE_COP_TORSO_RELOAD_ORACLE_OK all 19 existing original closed held families use 1/2/8 stock ordinary reload groups')
