#!/usr/bin/env python3
"""Read-only pinned native shared sleep shape membership/original UI hook."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
import patch_managed_sleep_ui as patch
def read(p):return (root/p).read_text()
def stock(p):return (engine/'src'/p).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    start=0
    for token in tokens:
        start=s.find(token,start)
        assert start>=0,token
        start+=len(token)
# Actual pinned stock factory, cName mapping, CCF shape source and native
# inside() method used by the original script API. No retail script copied.
factory=stock("xrServerEntities/object_factory_register.cpp")
assert 'ADD(CSpaceRestrictor, CSE_ALifeSpaceRestrictor, CLSID_SPACE_RESTRICTOR' in factory
assert 'ADD(CSpaceRestrictor, CSE_ALifeSpaceRestrictor, make_clsid("SPC_RS_S")' in factory
ordered(stock("xrGame/GameObject.cpp"),"cName_set(E->s_name)","if (E->name_replace()[0])","cName_set(E->name_replace())")
assert "CScriptGameObject::Name() const { return (object().cName().c_str()); }" in stock("xrGame/script_game_object_use.cpp")
ordered(stock("xrGame/space_restrictor.cpp"),"CSpaceRestrictor::net_Spawn","se_shape->shapes","shape->add_sphere","shape->add_box","shape->ComputeBounds()","setEnabled(FALSE)","setVisible(FALSE)")
ordered(stock("xrGame/script_game_object.cpp"),"CScriptGameObject::inside(const Fvector& position, float epsilon)","sphere.P = position","sphere.R = epsilon","space_restrictor->inside(sphere)","inside(position, EPS_L)")
source=read("adapters/openxray16/managed_sleep_zone.hpp")
for name in ("zat_a2_sr_sleep","jup_a6_sr_sleep","pri_a16_sr_sleep","actor_surge_hide_2"):
    assert f'"{name}"' in source
ordered(source,"bool same_scope(const Membership& b)","lease.same_lifetime(b.lease)","native_guest_actor::same_identity(guest,b.guest)","world==b.world","zone.same(b.zone)")
ordered(source,"std::optional<geo::Geometry> geometry","CCF_Shape*","form->Owner()!=&target","cse.shapes.size()","local.type!=canonical.type","geo::sphere","geo::box","*a==*b","geo::valid(out)")
proof=source.split("std::optional<Restrictor> prove")[1].split("inline bool same_position")[0]
ordered(proof,"const auto name=target.cName()","names[index]!=name.c_str()","stock_class(cls)","typeid(target)!=typeid(CSpaceRestrictor)",
        "target.Local()","target.is_spawned()","Level().Objects.net_Find(target.ID())!=&target","typeid(*cse)!=typeid(CSE_ALifeSpaceRestrictor)",
        "cse->m_tClassID!=cls","cse->ID_Phantom!=UINT16_MAX","cse->m_tSpawnID==ALife::_SPAWN_ID(-1)","names[index]!=cse->name_replace()",
        "cse->m_space_restrictor_type!=target.m_space_restrictor_type","host_world_row(","source.sim.objects().object(target.ID(),true)",
        "story_objects().object(cse->m_story_id,true)!=cse","geometry(target,*cse)")
assert "target.getVisible()" not in proof and "target.getEnabled()" not in proof
world=source.split("std::optional<managed_scripted_emission::World> world()")[1].split("inline void stock_destroyed")[0]
assert "ordinary_host_pending()" in world and "checkpoints::travel_active()" in world and "party_rollback::recovery_required()" in world
assert "campaign_actions_blocked()" not in world
actual=source.split("inline std::optional<std::vector<Membership>> current()")[1]
assert "visit_sleep_party(inspect)" in actual and "visit_managed_sensory_party(inspect)" in actual
ordered(actual,"const auto inspect=","++visited","lease.alive()","native_guest_actor::valid(pose)","pose.body==solved.body",
        "!solved.grounded","solved.stance!=guest_motion::Box::standing","same_solved_position(guest.Position(),pose)","idle_story(*g_actor)",
        "HostAgentSource::bind(*host)","source->sim.graph().actor()","source->sim.objects().object(0,true)!=story",
        "host_position=host->Position()","guest_position=guest.Position()","bounds.contains(host_position)","bounds.contains(guest_position)",
        "Level().Objects.o_get_by_iterator","if(candidates[*index]||!target)return;","detail::prove(*source,*target,*index)",
        "source->sim.objects().objects()","row->ID!=id","source->graph.valid_vertex_id(row->m_tGraphID)","Level().name().c_str()",
        "candidate->facts.entity!=reinterpret_cast<std::uintptr_t>(canonical)","detail::inside(*candidate.target,host_position)",
        "detail::inside(*candidate.target,guest_position)","if(common)return;","rechecked->same(candidate.facts)",
        "detail::watch(*common)","result.front().zone.same(*common)","result.push_back(Membership","result.size()!=visited","detail::watched(row.zone)")
assert "sphere.P=p;sphere.R=EPS_L" in source and "return zone.inside(sphere)" in source
assert "actor.MovingState()&(mcAnyMove" in source and "body->CheckInvironment()!=peOnGround" in source
assert "body->GetVelocity(velocity);return stationary(velocity)" in source
assert "for(auto& row:detail::watches)if(row.id==id)row={};" in source
# Actual authoritative visitor rejects an omitted pending/extra member and
# reborrows the current motion role/ACK. Not just the first reported body.
runtime=read("adapters/openxray16/native_guest_host_runtime.hpp")
registry=read("adapters/openxray16/native_guest_registry.hpp")
assert "peers_.size()!=1" in runtime and "registry->visit_single_managed_party(lease" in runtime
assert "++count!=1" in registry and "endpoint_.native_guest_only_party_member(expected)" in registry
assert "visit_managed_attention(" in registry and "acknowledged_motion(h,lease,member,*motion)" in registry
# Source-generate the exact pinned original script, without writing or
# replacing anything in the engine checkout. Solo path retains the stock
# button, camera, time, weather, surge, power and cleanup operations.
ui_path=engine/'res/gamedata/scripts/ui_sleep_dialog.script'
before=ui_path.read_bytes()
files=patch.edits(engine)
assert list(files)==[ui_path] and ui_path.read_bytes()==before
ui=files[ui_path].decode().replace('\r\n','\n')
original=before.decode().replace('\r\n','\n')
button=ui.split("function sleep_dialog:OnButtonSleep()")[1].split("function sleep_dialog:OnButtonCancel()")[0]
ordered(button,"level.oxrmp_sleep_request(hours)","decision ~= 1 and decision ~= 2","return",
        "decision == 2","oxrmp_dream = { hours = hours, phase = 1 }","oxrmp_dream = nil","self:HideDialog()",
        "xr_effects.disable_ui","level.add_cam_effector","level.add_pp_effector","db.actor:give_info_portion",
        "get_console():execute(\"snd_volume_music 0\")","surge_manager.resurrect_skip_message()")
for token in ("OnButtonCancel","OnMessageBoxOk","if bind == key_bindings.kQUIT"):
    assert "level.oxrmp_sleep_cancel()" in ui.split(token)[-1][:300],token
dream=ui.split("function dream_callback()")[1].split("function dream_callback2()")[0]
# The pinned UI can be finalized after HideDialog; the already admitted
# native transaction must not re-read a destroyed/recreated slider.
assert "function sleep_dialog:__finalize()\n\tsleep_control = nil" in original
pre_clock=dream.split("level.oxrmp_sleep_time_begin(shared.hours)",1)[0]
assert "sleep_control" not in pre_clock, "shared callback depends on hidden/deleted sleep dialog"
ordered(dream,"shared.phase ~= 1","shared.phase = 2","level.oxrmp_sleep_time_begin(shared.hours)",
        "shared.phase = 3","dream_callback2()","return","level.add_cam_effector",
        "local hours = shared and shared.hours or sleep_control.time_track:GetIValue()",
        "level.change_game_time(0,hours,0)","level.oxrmp_sleep_time_end(hours)","shared.phase = 3","if not complete then return end","forced_weather_change()",
        "time_forwarded = true","level.stop_weather_fx()","db.actor.power = 1")
cleanup=ui.split("function dream_callback2()")[1].split("function sleep()")[0]
ordered(cleanup,"shared.phase ~= 3","shared.phase = 4","xr_effects.enable_ui","snd_volume_music","snd_volume_eff",
        "db.actor:give_info_portion(\"tutorial_sleep\")","disable_info(\"actor_is_sleeping\")","disable_info(\"sleep_active\")","level.oxrmp_sleep_finish()")
for fact in ("level.change_game_time(0,hours,0)","db.actor.power = 1","xr_effects.disable_ui","xr_effects.enable_ui",
             "surge_manager.resurrect_skip_message()","time_forwarded = true","level.stop_weather_fx()"):
    assert ui.count(fact)==original.count(fact),fact
assert "db.actor.bleeding>0 or db.actor.radiation>0" in ui
overlay=read("tools/patch_openxray.py")
assert "if args.native_guest_host_contact_fixture:\n        sleep_ui_files=managed_sleep_ui.edits(ENGINE)" in overlay
assert "coop_files.update(sleep_ui_files)" in overlay
# Real upstream resource pack explicitly includes all gamedata folders.
assert "gamedata" in read("tools/build-native-guest-fixture.ps1")
assert '.\\              = true' in (engine/'res/openxray_plus.ltx').read_text()
print("MANAGED_SLEEP_ZONE_UI_SOURCE_OK exact same canonical named stock restrictor, actual full managed party, guarded pinned original camera/time/cleanup")
