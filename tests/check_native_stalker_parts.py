#!/usr/bin/env python3
"""Read-only proof of independent actual stock humanoid torso/head/leg cycles."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
def read(p):return (r/p).read_text()
def stock(p):return (engine/'src'/p).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    start=0
    for token in tokens:
        start=s.find(token,start)
        assert start>=0,token
        start+=len(token)
manager=stock("xrGame/stalker_animation_manager_update.cpp")
ordered(manager,"void CStalkerAnimationManager::update_impl()","update_tracks()","play_delayed_callbacks()",
        "if (play_script())","if (play_global())","play_head()","play_torso()","play_legs()","torso().synchronize(m_skeleton_animated, m_legs)")
assert "head().animation(assign_head_animation())" in manager and "torso().animation(assign_torso_animation())" in manager
pair=stock("xrGame/stalker_animation_pair.cpp")
assert "m_blend = skeleton_animated->PlayCycle(animation(), TRUE, callback, m_object)" in pair
assert "blend()->timeCurrent = stalker_animation.blend()->timeCurrent" in pair
source=read("adapters/openxray16/native_npc_perception_capture.hpp")
capture=source.split("observe_stalker_pair(")[1].split("// This pass runs")[0]
ordered(capture,"pair.global_animation()","pair.actual()","pair.animation().valid()","pair.blend()","observed_token(anim,motion)",
        "def->bone_or_part","selected_live(anim,part)","b!=pair.blend()","b->motionID!=motion","b->timeCurrent,b->timeTotal,b->speed,b->stop_at_end")
ordered(source,"full_parts(anim,bones)","manager.global().animation().valid()","manager.script().animation().valid()",
        "observe_stalker_pair(manager.legs(),anim,all)","observe_stalker_pair(manager.torso(),anim,all)","observe_stalker_pair(manager.head(),anim,all)",
        "std::sort(out.extra.begin()","if(!np::valid_cycles(out.legs,out.extra))out.extra.clear()",
        "source->birth(*obj","scan.agents.same_birth","campaign_native::visible_model(*obj)",
        "npc.incarnation->kind==AgentKind::stalker","observe_stalker_parts(*stalker,*anim,*bones)","row->extra=std::move(extra)")
for forbidden in ("PlayCycle(","LL_CloseCycle(","->timeCurrent=","->speed="):
    assert forbidden not in source,forbidden
codec=read("core/include/oxrmp/native_npc_perception.hpp")
assert "subscribe_stalker=5,stalker_snapshot=6,subscribe_parts=7,parts_snapshot=8" in codec
ordered(codec,"bool valid_cycles(","extra.size()>(primary&&primary->grouped?max_global_extra:max_extra_cycles)","primary&&!primary->part&&!extra.empty()","cycle.part<=last","cycle.part==primary->part")
assert "max_extra_cycles=2" in codec and "std::array<Attempt,6>" in codec
assert "wire::row_size(f.op,r)" in codec and "bytes>wire::limit" in codec
assert "width=18,cycle_width=width+15,part_width=15,legacy_limit=header+max_rows*cycle_width,limit=1199" in codec
assert "cycles&&stalker&&parts?source.extra:ExtraCycles{}" in codec
ordered(codec,"Bytes encode(","c::put(b,r.id,8)","c::put(b,r.model,8)","c::put(b,std::uint8_t(r.engagement),1)",
        "c::put(b,r.visible?1:0,1)","if(cycle_snapshot(f.op))put_cycle(b,r.cycle.value_or(CreatureCycle{}))",
        "if(parts_snapshot(f.op)){c::put(b,r.extra.size(),1)","b.size()<=limit")
ordered(codec,"std::optional<Frame> decode(","n>limit","d[3]>12","count>max_rows",
        "!parts_snapshot(f.op)&&r.n!=count*","r.n<width","read_cycle(r,row.cycle,stalker_snapshot(f.op),true,global_snapshot(f.op))",
        "extra>(global_snapshot(f.op)?max_global_extra:max_extra_cycles)||r.n<extra*part_width","read_cycle(r,actual,true,false,global_snapshot(f.op))","!r.n&&valid(f)")
assert "parts_&&!parts_snapshot(f.op)" in codec and "parts_?4u" in codec
endpoint=read("net/src/native_npc_perception_endpoint.inc")
ordered(endpoint,"queue(np::Op::subscribe)","queue(np::Op::subscribe_cycles)","queue(np::Op::subscribe_stalker)","queue(np::Op::subscribe_parts)","native_npc_perception_parts_requested=true")
assert "(!row.extra.empty()&&a->kind!=AgentKind::stalker)" in endpoint
impl=read("net/src/native_npc_perception_impl.inc")
ordered(impl,"stage.parts?np::Op::parts_snapshot","np::for_recipient(current","cycles,stage.stalker,stage.parts","np::valid(projected)",
        "ranked_prefix(ranked,np::max_rows,","std::size_t bytes=np::wire::header","np::wire::row_size(op,r.second)","width>np::wire::limit-bytes",
        "bytes+=width;rows.push_back(r.second)","np::wire::encode({op")
assert "f->op==np::Op::subscribe_parts&&!stage.parts" in impl and "f->op==np::Op::parts_snapshot&&!native_npc_perception_parts_requested" in impl
state=read("net/src/native_guest_actor_state.inc")
assert "native_npc_perception_parts_requested=false" in state
renderer=read("adapters/openxray16/native_creature_cycle.hpp")
play=renderer.split("class Playback final")[1].split("class PlaybackSet final")[0]
assert "def->bone_or_part==part-1" in renderer and "parts&forbidden" in play
assert "anim.PlayCycle(part,motion_,FALSE,nullptr,nullptr)" in play and "LL_CloseCycle(part,1)" in play and "b->dwFrame=frame" in play
multi=renderer.split("class PlaybackSet final")[1]
ordered(multi,"std::array<Playback,MAX_PARTS+1> lanes_","active_parts()","lane.active_parts()","np::valid_cycles(primary,others)",
        "requested[cycle->part]=cycle","requested[actual.part]=&actual","if(!requested[n])","lanes_[n].update(anim,bones,nullptr",
        "if(requested[n])","lanes_[n].update(anim,bones,requested[n]")
mesh=read("adapters/openxray16/remote_npc_display.hpp")
assert "PlaybackSet creature_cycle_" in mesh and "observed_.gait_parts(authored)&~creature_cycle_.active_parts()" in mesh
ordered(mesh,"const auto* exact_extra=!monster_model_&&!death?extra:nullptr","creature_cycle_.update(","observed_.active_parts(),exact_extra",
        "const bool retired_native=creature_cycle_.take_retirement()","if(retired_native||(previously_native&&!native_cycle))gait_attempted_=false",
        "retired_native||torso_changed)&&(!local_action_.valid()")
assert "observed_cycle?&observed_cycle->extra:nullptr" in mesh
assert "if(!current_life(r.id,LifePhase::living))continue;" in mesh
assert "anim.UpdateTracks();" not in multi and "->Callback" not in multi
print("NATIVE_STALKER_PARTS_SOURCE_OK original concurrent stock pairs, bounded compatible own-scope projection and disjoint actual native playback")
