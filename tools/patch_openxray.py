#!/usr/bin/env python3
"""Opt-in local source integration; never rewrite upstream history."""
from patch_ground_loot import hooks as ground_loot_hooks, box_ui as ground_box_ui
from patch_transfer_preview import transfer_preview_edits
from patch_environment import environment_edits, idle_particle_edits
from patch_host_identity import host_identity_edits
from patch_registry_origin import registry_origin_edits
from patch_save_world_witness import save_world_edits
from patch_remote_authority import level_guard, source_edits as authority_source_edits
from patch_coop_markers import coop_marker_edits
from patch_dialogue import dialogue_edits
from patch_task_observation import task_observation_edits
from patch_player_collision import prepare as prepare_player_collision
from patch_coop_menu import menu_edits
from patch_packed_guid import packed_guid_edits
from patch_checkpoints import checkpoint_edits
import patch_remote_scene as scene_witness
from patch_resident_actor import resident_edits
import patch_static_surface as static_surface
from patch_spectator_render import renderer_edits, idle_library_edits
import patch_prepared_guest_actor as prepared_guest_actor
import patch_prepared_guest_game as prepared_guest_game
import patch_prepared_guest_tasks as prepared_guest_tasks
import patch_prepared_guest_hud as prepared_guest_hud
import patch_guest_story_role as guest_story_role
import patch_live_inventory as live_inventory
import patch_typed_stock_metadata as typed_stock_metadata
import patch_native_ruck_transfer as native_ruck_transfer
import patch_personal_currency as personal_currency
import patch_prepared_guest_physics as prepared_guest_physics
import patch_prepared_guest_world as prepared_guest_world
import patch_prepared_guest_body as prepared_guest_body
import patch_persistent_guest_frontend as persistent_guest_frontend
import patch_prepared_empty_inventory as prepared_empty_inventory
import patch_native_guest_lifecycle as guest_lifecycle
import patch_native_guest_runtime as guest_runtime
import patch_host_participant as host_participant
import patch_host_resources as host_resources
import patch_native_guest_motion as guest_motion
import patch_host_body as host_body
import patch_host_primary_contact as host_primary_contact
import patch_managed_ai_attention as managed_ai_attention
import patch_managed_projectile as managed_projectile
import patch_managed_mutant_condition as mutant_condition
import patch_managed_zone as managed_zone
import patch_managed_sleep_ui as managed_sleep_ui
import patch_surge_source as surge_source
import argparse
import pathlib
import subprocess
import sys
ROOT = pathlib.Path(__file__).resolve().parents[1]
ENGINE = ROOT / "engines" / "openxray16"
PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"
def verify_smart_binding_include_routes(engine,root,source_images,cmake):
    """Resolve the actual composed CSE translation units using the generated
    xrGame include roots. No header copies, compiler, fake build/libs or
    modification of the pinned checkout are needed.
    """
    import re
    import xml.etree.ElementTree as ET
    from pathlib import PureWindowsPath
    from patch_windows import adapter_include_roots,clean_project,fragment,NS
    project=engine/"src/xrGame/xrGame.vcxproj"
    game=project.parent
    actual_roots=adapter_include_roots(root)
    doc=ET.fromstring(fragment(clean_project(project),actual_roots))
    release=[node for node in doc.findall(".//m:ItemDefinitionGroup",NS)
             if "Release|x64" in (node.get("Condition") or "")]
    dirs=[]
    for group in release:
        for node in group.findall(".//m:ClCompile/m:AdditionalIncludeDirectories",NS):
            values=(node.text or "").split(";")
            if all(str(path) in values for path in actual_roots):
                dirs=[pathlib.Path(x) for x in values if x and "%" not in x and "$" not in x]
    expect=(root/"adapters/openxray16/stock_smart_dialogue_binding.hpp").resolve()
    if not dirs or not expect.is_file() or expect.parent not in [x.resolve() for x in dirs]:
        raise SystemExit("Missing configured Release x64 OXRMP adapter include root")
    # Resolve CMake's root from its actual project directory in the standard
    # repository layout, including when a source-only check supplies an
    # isolated detached engine path elsewhere.
    logical_game=root/"engines/openxray16/src/xrGame"
    cmroot=re.search(rb'set\(OXRMP_ROOT "\$\{CMAKE_CURRENT_LIST_DIR\}/([^"]+)"\)',cmake)
    cminc=re.search(rb'target_include_directories\(xrGame PRIVATE "\$\{OXRMP_ROOT\}/([^"]+)"\)',cmake)
    if not cmroot or not cminc:
        raise SystemExit("Missing composed xrGame CMake adapter include root")
    cm_include=(logical_game/cmroot.group(1).decode()/cminc.group(1).decode()).resolve()
    if cm_include!=expect.parent:
        raise SystemExit("CMake adapter include root differs from actual adapter")
    images={path.resolve():data for path,data in source_images.items()}
    for name in ("xrServer_Objects_script.cpp","xrServer_Objects_ALife_Monsters_script4.cpp"):
        source=(engine/"src/xrServerEntities"/name).resolve()
        sources=[(game.joinpath(*PureWindowsPath(node.get("Include","")).parts)).resolve()
                 for node in doc.findall(".//m:ClCompile",NS) if node.get("Include")]
        if sources.count(source)!=1 or ("../xrServerEntities/"+name).encode() not in cmake or source not in images:
            raise SystemExit("Missing composed xrGame CSE translation unit "+name)
        includes=[x.decode().replace("\\","/") for x in re.findall(rb'^\s*#include\s+"([^"]+)"',images[source],re.M)
                  if b"stock_smart_dialogue_binding.hpp" in x]
        if len(includes)!=1:
            raise SystemExit("Missing unique composed stock binding include "+name)
        for include_dirs in (dirs,[cm_include]):
            locations=[(base/includes[0]).resolve() for base in [source.parent,*include_dirs]]
            first=next((path for path in locations if path.is_file()),None)
            if first!=expect:
                raise SystemExit("Composed CSE adapter header does not resolve from xrGame include roots: "+name+" "+includes[0])
    print("Resolved both composed xrServerEntities binding includes through actual xrGame MSBuild/CMake adapter roots.")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true',help='Validate pinned source contexts without writing files')
    parser.add_argument("--prepared-guest-actor",action="store_true",help="Local full-engine native guest preparation fixture only; not compatible with standalone xrGame overlay")
    parser.add_argument("--native-guest-lifecycle-fixture",action="store_true",help="Local full-engine staged native guest lifecycle fixture; never enables live admission")
    parser.add_argument("--prepared-guest-game-context",action="store_true",help="Matched full-engine stock client Game resource fixture; never enables Game/HUD")
    parser.add_argument("--prepared-guest-physics",action="store_true",help="Matched full-engine dormant actor controller/material/sound/step resources; no world/body registration")
    parser.add_argument("--native-guest-runtime-fixture",action="store_true",help="Matched direct-single host preparation owner fixture; never enables gameplay or admission")
    parser.add_argument("--prepared-guest-world",action="store_true",help="Matched full-engine quiescent stock physics world proof; no body or solver frame")
    parser.add_argument("--prepared-guest-body",action="store_true",help="Matched full-engine exact one-shot native actor body fixture, no solver/stock player")
    parser.add_argument("--persistent-guest-frontend",action="store_true",help="Matched full-engine restrictive local native persistent frontend, no gameplay Ready")
    parser.add_argument("--native-guest-host-participant-fixture",action="store_true",help="Matched direct-single quarantined host CActor ownership fixture; no gameplay Ready")
    parser.add_argument("--native-guest-host-resources-fixture",action="store_true",help="Matched host controller/skin/CForm/AI location resource fixture; no active body, stock admission or solver")
    parser.add_argument("--native-guest-host-body-fixture",action="store_true",help="Matched exact ordinary native host solver body fixture, no stock gameplay admission")
    parser.add_argument("--native-guest-host-contact-fixture",action="store_true",help="Matched exact actor0 primary native contact-only fixture; no runtime auto-arm")
    args=parser.parse_args()
    if args.native_guest_host_contact_fixture and not args.native_guest_host_body_fixture:
        parser.error("--native-guest-host-contact-fixture requires matched actual host body fixture")
    if args.native_guest_host_body_fixture and not args.native_guest_host_resources_fixture:
        parser.error("--native-guest-host-body-fixture requires matched host resources fixture")
    if args.native_guest_host_resources_fixture and not args.native_guest_host_participant_fixture:
        parser.error("--native-guest-host-resources-fixture requires matched host participant fixture")
    if args.native_guest_host_participant_fixture and not (args.native_guest_runtime_fixture and args.prepared_guest_body):
        parser.error("--native-guest-host-participant-fixture requires matched runtime and body flags")
    if args.persistent_guest_frontend and not args.prepared_guest_body:
        parser.error("--persistent-guest-frontend requires --prepared-guest-body and all earlier flags")
    if args.prepared_guest_body and not args.prepared_guest_world:
        parser.error("--prepared-guest-body requires --prepared-guest-world and all earlier flags")
    if args.prepared_guest_world and not args.prepared_guest_physics:
        parser.error("--prepared-guest-world requires all prepared Guest Actor/Game/Physics flags")
    if args.prepared_guest_physics and not args.prepared_guest_game_context:
        parser.error("--prepared-guest-physics requires --prepared-guest-game-context and --prepared-guest-actor")
    if args.native_guest_runtime_fixture and not (args.prepared_guest_actor and args.native_guest_lifecycle_fixture):
        parser.error("--native-guest-runtime-fixture requires --prepared-guest-actor and --native-guest-lifecycle-fixture")
    if args.prepared_guest_game_context and not args.prepared_guest_actor:
        parser.error("--prepared-guest-game-context requires --prepared-guest-actor and a full matched local rebuild")
    if subprocess.check_output(["git","-C",str(ENGINE),"rev-parse","HEAD"],text=True).strip() != PIN:
        raise SystemExit("Unexpected OpenXRay revision")
    if subprocess.check_output(["git","-C",str(ENGINE),"status","--porcelain"],text=True).strip():
        raise SystemExit("OpenXRay working tree must be clean")
    checkpoint_files=checkpoint_edits(ENGINE)
    surge_console=ENGINE/"src/xrGame/console_commands.cpp"
    checkpoint_files[surge_console]=surge_source.console_source(checkpoint_files[surge_console])
    # Both features hook ALife: build one source image, never let a later
    # dictionary write silently drop the other feature's functional hooks.
    shared=ENGINE/"src/xrGame/alife_update_manager.cpp"
    transfer_files=transfer_preview_edits(ENGINE,checkpoint_files)
    if set(checkpoint_files).intersection(transfer_files)!={shared}:
        raise SystemExit("Unexpected checkpoint/handoff source overlap")
    combined=transfer_files.pop(shared)
    for required_hook in (b"begin_native_route(net_packet)",b"confirmed_route(net_packet)",b"checkpoints::travel_slot()",b"oxrmp_checkpoint(autoave_name,false)",b"begin_arrival_witness(autoave_name)",b"finish_arrival_witness(coop_saved)",b"handoff_receipts::replace({}, false)"):
        if combined.count(required_hook)!=1: raise SystemExit("Lost ALife hook: "+str(required_hook))
    # Arrival evidence must remain inside the temporary native actor relocation
    # window, after the exclusive writer returns but BEFORE restoring graph/node.
    route_order=(b"begin_arrival_witness(autoave_name)",b"oxrmp_checkpoint(autoave_name,false)",
        b"finish_arrival_witness(coop_saved)",b"graph().actor()->m_tGraphID = safe_graph_vertex_id;",
        b"if (!coop_saved || !private_arrival_ok)")
    if any(combined.count(h)!=1 for h in route_order) or list(map(combined.index,route_order))!=sorted(map(combined.index,route_order)):
        raise SystemExit("Native arrival witness escaped the stock actor relocation window")
    checkpoint_files[shared]=combined
    marker_files=registry_origin_edits(ENGINE,checkpoint_files)
    authority_files=authority_source_edits(ENGINE)
    if set(authority_files).intersection(marker_files):raise SystemExit("Unexpected remote authority source overlap")
    marker_files.update(authority_files)
    surface_files=static_surface.hooks(ENGINE)
    if set(surface_files).intersection(marker_files):raise SystemExit("Overlapping static surface source")
    marker_files.update(surface_files)
    spectator_files=renderer_edits(ENGINE)
    if set(spectator_files).intersection(marker_files):raise SystemExit("Overlapping spectator renderer source")
    marker_files.update(spectator_files)
    particle_library_files=idle_library_edits(ENGINE,marker_files)
    expected_particle_overlap={ENGINE/'src/Layers/xrRender_R2/r2.cpp'}
    if set(particle_library_files).intersection(marker_files)!=expected_particle_overlap:
        raise SystemExit("Unexpected idle particle library source overlap")
    marker_files.update(particle_library_files)
    if args.prepared_guest_actor:
        prepared_files=prepared_guest_actor.edits(ENGINE)
        if set(prepared_files).intersection(marker_files):raise SystemExit("Overlapping prepared native actor source")
        marker_files.update(prepared_files)
    if args.prepared_guest_game_context:
        game_files=prepared_guest_game.edits(ENGINE,marker_files)
        clock_source=ENGINE/"src/xrGame/game_cl_single.cpp"
        if set(game_files).intersection(marker_files)!={clock_source}:raise SystemExit("Unexpected prepared native Game source overlap")
        if game_files[clock_source].count(b"native_authority::single_clock_write")!=3:raise SystemExit("Lost remote authority clock guard")
        marker_files.update(game_files)
    if args.prepared_guest_physics:
        physics_files=prepared_guest_physics.edits(ENGINE,marker_files)
        actor_alive={ENGINE/"src/xrGame/entity_alive.h",ENGINE/"src/xrGame/entity_alive.cpp"}
        if set(physics_files).intersection(marker_files)!=actor_alive:raise SystemExit("Unexpected prepared native physics source overlap")
        marker_files.update(physics_files)
    if args.prepared_guest_world:
        world_files=prepared_guest_world.edits(ENGINE)
        if set(world_files).intersection(marker_files):raise SystemExit("Unexpected prepared native world source overlap")
        marker_files.update(world_files)
    if args.prepared_guest_body:
        body_files=prepared_guest_body.edits(ENGINE,marker_files)
        expected_overlap={ENGINE/"src/xrPhysics"/n for n in ("IPHWorld.h","PHWorld.h","PHWorld.cpp","PHSimpleCharacter.cpp","PHActorCharacter.h","CMakeLists.txt")}
        expected_overlap.update({ENGINE/"src/xrGame"/n for n in ("PHMovementControl.h","PHMovementControl.cpp","material_manager.h")})
        if set(body_files).intersection(marker_files)!=expected_overlap:raise SystemExit("Unexpected prepared native body source overlap")
        marker_files.update(body_files)
        empty_inventory_files=prepared_empty_inventory.edits(ENGINE)
        if set(empty_inventory_files).intersection(marker_files):raise SystemExit("Unexpected prepared empty inventory source overlap")
        marker_files.update(empty_inventory_files)
    save_world_edits(ENGINE,checkpoint_files,marker_files)
    storage=checkpoint_files[ENGINE/"src/xrGame/alife_storage_manager.cpp"]
    writer_order=(b"arrival_writer_scope(save_name)",b"header().save(stream)",
        b"arrival_writer_serialized(save_name,source_data,source_count,*arrivalFacts)",
        b"rtc_compress(dest_data, dest_count, source_data, source_count)",
        b"checkpoint_file::publish(directory,save_name,headerBytes,dest_data,dest_count)",
        b"arrival_writer_saved(save_name,headerBytes.data(),dest_data,dest_count)")
    if any(storage.count(h)!=1 for h in writer_order) or list(map(storage.index,writer_order))!=sorted(map(storage.index,writer_order)):
        raise SystemExit("Native arrival witness escaped the verified exclusive stock writer")
    scene_src=ENGINE/"src/xrGame/Level_network_spawn.cpp"
    if scene_src in marker_files: raise SystemExit("Overlapping stock scene witness")
    marker_files[scene_src]=scene_witness.spawn(scene_src.read_bytes())
    for edits in (resident_edits(ENGINE),coop_marker_edits(ENGINE),host_identity_edits(ENGINE),environment_edits(ENGINE),transfer_files):
        if set(edits).intersection(marker_files):raise SystemExit("Unexpected map/UI source overlap")
        marker_files.update(edits)
    talk_files=dialogue_edits(ENGINE)
    task_files=task_observation_edits(ENGINE)
    if set(task_files).intersection(talk_files):raise SystemExit("Overlapping stock task observation source")
    talk_files.update(task_files)
    if args.prepared_guest_game_context:
        guest_task_files=prepared_guest_tasks.manager_edits(ENGINE,talk_files)
        if set(guest_task_files)!=set(task_files):raise SystemExit("Unexpected prepared native task role source overlap")
        talk_files.update(guest_task_files)
        guest_hud_files=prepared_guest_hud.header_edits(ENGINE,talk_files)
        if set(guest_hud_files).intersection(talk_files)!={ENGINE/"src/xrGame/HUDManager.h"}:raise SystemExit("Unexpected prepared native HUD source overlap")
        talk_files.update(guest_hud_files)
        guest_story_files=guest_story_role.edits(ENGINE,talk_files)
        if set(guest_story_files).intersection(talk_files)!={ENGINE/"src/xrGame/actor_communication.cpp",ENGINE/"src/xrGame/ActorInput.cpp",ENGINE/"src/xrGame/PhraseScript.cpp"}:raise SystemExit("Unexpected optional guest story role source overlap")
        talk_files.update(guest_story_files)
        typed_stock_files=typed_stock_metadata.edits(ENGINE,{**marker_files,**talk_files})
        if set(typed_stock_files).intersection(talk_files)!={ENGINE/"src/xrGame/PhraseScript.h"}:raise SystemExit("Unexpected typed stock metadata dialogue overlap")
        game_object_header=ENGINE/"src/xrGame/GameObject.h"
        if set(typed_stock_files).intersection(marker_files)!={game_object_header}:raise SystemExit("Unexpected typed stock metadata actor overlap")
        marker_files[game_object_header]=typed_stock_files.pop(game_object_header)
        talk_files.update(typed_stock_files)
        ruck_files=native_ruck_transfer.edits(ENGINE,marker_files)
        for file,updated in ruck_files.items():marker_files[file]=updated
        marker_files.update(personal_currency.edits(ENGINE,marker_files))
    coop_files=menu_edits(ENGINE)
    # Observe the actual direction just applied by stock CTorch::UpdateCL.
    # No extra light setter, animation, activation or inferred camera aim.
    torch_header=ENGINE/"src/xrGame/Torch.h"
    torch_cpp=ENGINE/"src/xrGame/Torch.cpp"
    torch_source=torch_header.read_bytes();torch_impl=torch_cpp.read_bytes()
    torch_nl=b"\r\n" if b"\r\n" in torch_source else b"\n"
    torch_cpp_nl=b"\r\n" if b"\r\n" in torch_impl else b"\n"
    torch_anchor=b"    bool torch_active() const;"
    torch_fields=b"    Fvector2 m_prev_hp;"
    torch_switch=b"    m_switched_on = light_on;"
    torch_direction=b"                light_render->set_rotation(dir, right);"
    torch_active=b"bool CTorch::torch_active() const { return (m_switched_on); }"
    if (torch_source.count(torch_anchor)!=1 or torch_source.count(torch_fields)!=1 or
        any(torch_impl.count(key)!=1 for key in (torch_switch,torch_direction,torch_active)) or
        torch_header in coop_files or torch_cpp in coop_files):
        raise SystemExit("Unexpected CTorch visual observer context")
    torch_source=torch_source.replace(torch_fields,torch_fields+torch_nl+b"""    Fvector m_oxrmp_emitter_direction{};
    u32 m_oxrmp_emitter_frame = 0;
    bool m_oxrmp_emitter_known = false;""".replace(b"\n",torch_nl),1)
    coop_files[torch_header]=torch_source.replace(torch_anchor,torch_anchor+torch_nl+b"    bool OXRMP_ObserveEmitterDirection(Fvector& out) const;",1)
    torch_impl=torch_impl.replace(torch_switch,b"    if (light_on != m_switched_on) m_oxrmp_emitter_known = false;"+torch_cpp_nl+torch_switch,1)
    torch_impl=torch_impl.replace(torch_direction,torch_direction+torch_cpp_nl+b"""                m_oxrmp_emitter_direction = dir;
                m_oxrmp_emitter_frame = Device.dwFrame;
                m_oxrmp_emitter_known = light_render->get_active() && _valid(dir);""".replace(b"\n",torch_cpp_nl),1)
    torch_observer=b"""bool CTorch::OXRMP_ObserveEmitterDirection(Fvector& out) const
{
    if (!m_switched_on || !light_render || !light_render->get_active() ||
        !m_oxrmp_emitter_known || Device.dwFrame - m_oxrmp_emitter_frame > 1u) return false;
    out = m_oxrmp_emitter_direction;
    return _valid(out);
}""".replace(b"\n",torch_cpp_nl)
    coop_files[torch_cpp]=torch_impl.replace(torch_active,torch_active+torch_cpp_nl+torch_observer,1)
    static_surface.other_guards(ENGINE,marker_files,coop_files)
    coop_files.update(packed_guid_edits(ENGINE))
    aspects=[checkpoint_files,marker_files,talk_files,coop_files]
    if sum(map(len,aspects))!=len(set().union(*aspects)):
        raise SystemExit("Unexpected overlapping ALife/UI patch writers")
    level=ENGINE/"src/xrGame/Level.cpp"
    network=ENGINE/"src/xrGame/Level_network.cpp"
    cmake=ENGINE/"src/xrGame/CMakeLists.txt"
    door_header=ENGINE/"src/xrGame/PhysicObject.h"
    door_source=ENGINE/"src/xrGame/PhysicObject.cpp"
    actor_events=ENGINE/"src/xrGame/Actor_Events.cpp"
    game_object=ENGINE/"src/xrGame/GameObject.cpp"
    hud=ENGINE/"src/xrGame/HUDManager.cpp"
    actor_cpp,player_collision_bytes=prepare_player_collision(ENGINE)
    if args.prepared_guest_actor: player_collision_bytes=prepared_guest_actor.actor_cpp(player_collision_bytes)
    if args.native_guest_host_participant_fixture:
        player_collision_bytes+=b'\n#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)\n#include "native_host_participant.inc"\n#endif\n'
    data=level.read_bytes()
    nl=b"\r\n" if b"\r\n" in data else b"\n"
    edits=[
        (b'#include "Actor.h"',b'#include "Actor.h"'+nl+b'#include "runtime_impl.hpp"'),
        (b'#include "pch_script.h"',b'#include "pch_script.h"'+nl+b'#include "runtime_api.hpp"'),
        (b"inherited::OnFrame();",b"inherited::OnFrame();"+nl+b'''    if (!GEnv.isDedicatedServer && bReady && GameID() == eGameIDSingle)
        oxrmp::runtime::frame(g_actor, name().c_str());
    else
        oxrmp::runtime::shutdown();'''.replace(b"\n",nl)),
        (b"CLevel::~CLevel()"+nl+b"{",b"CLevel::~CLevel()"+nl+b"{"+nl+b"    oxrmp::runtime::shutdown();"),
    ]
    for old,new in edits:
        if data.count(old)!=1: raise SystemExit("Unexpected Level.cpp context")
        data=data.replace(old,new,1)
    data=level_guard(data)
    if args.prepared_guest_game_context:
        data=prepared_guest_tasks.level(data)
        data=prepared_guest_hud.level(data)
    net=network.read_bytes()
    nn=b"\r\n" if b"\r\n" in net else b"\n"
    old=b"void CLevel::net_Stop()"+nn+b"{"
    if net.count(old)!=1 or net.count(b'#include "pch_script.h"')!=1:
        raise SystemExit("Unexpected Level_network.cpp context")
    net=net.replace(b'#include "pch_script.h"',b'#include "pch_script.h"'+nn+b'#include "runtime_api.hpp"',1)
    net=net.replace(old,old+nn+b"    oxrmp::runtime::shutdown();",1)
    # Add a narrowly scoped animation endpoint API to the pinned engine class.
    dh=door_header.read_bytes()
    hn=b"\r\n" if b"\r\n" in dh else b"\n"
    old=b"    void anim_time_set(float time);"
    if dh.count(old)!=1: raise SystemExit("Unexpected PhysicObject.h context")
    dh=dh.replace(old,old+hn+b"    bool oxrmp_door_state(bool& forward);"+hn+b"    bool oxrmp_apply_door_state(bool forward);",1)
    ds=door_source.read_bytes()
    dn=b"\r\n" if b"\r\n" in ds else b"\n"
    old=b"void CPhysicObject::run_anim_forward()"
    if ds.count(old)!=1: raise SystemExit("Unexpected PhysicObject.cpp context")
    methods=b'''bool CPhysicObject::oxrmp_door_state(bool& forward)
{
    if (!m_anim_blend || !Visual() || !Visual()->dcast_PKinematics() || !PPhysicsShell()) return false;
    const float total=m_anim_blend->timeTotal, current=m_anim_blend->timeCurrent;
    if (!(total>0.f && total<=3600.f && current>=0.f && current<=total)) return false;
    // Only stable endpoints are representable by the current boolean wire state.
    if (current<=total*0.01f) { forward=false; return true; }
    if (current>=total*0.99f) { forward=true; return true; }
    return false;
}
bool CPhysicObject::oxrmp_apply_door_state(bool forward)
{
    if (!m_anim_blend || !Visual() || !Visual()->dcast_PKinematics() || !PPhysicsShell()) return false;
    const float total=m_anim_blend->timeTotal;
    if (!(total>0.f && total<=3600.f)) return false;
    bool current=false;
    if (oxrmp_door_state(current) && current==forward) return true;
    stop_anim();
    anim_time_set(forward?total:0.f);
    return oxrmp_door_state(current) && current==forward;
}
'''.replace(b"\n",dn)
    ds=ds.replace(old,methods+dn+old,1)
    # Observe successful ownership events without consuming or changing the packet.
    ae=actor_events.read_bytes()
    an=b"\r\n" if b"\r\n" in ae else b"\n"
    take=b"            inventory().Take(_GO, false, true);"
    drop=b"        if (!Obj->getDestroy() && inventory().DropItem(GO, just_before_destroy, dont_create_shell))"+an+b"        {"
    include=b'#include "Inventory.h"'
    if any(ae.count(key)!=1 for key in (take,drop,include)):
        raise SystemExit("Unexpected Actor_Events.cpp context")
    ae=ae.replace(include,include+an+b'#include "oxrmp_native_bridge.hpp"',1)
    ae=ae.replace(take,take+an+b'''            if (type == GE_OWNERSHIP_TAKE && Level().CurrentEntity() == this && oxrmp::native::native_inventory_enabled())
            {
                oxrmp::native::note_ownership(id);
                Msg("OXRMP: observed local ownership take item=%u", unsigned(id));
            }'''.replace(b"\n",an),1)
    ae=ae.replace(drop,drop+an+b'''            if (type == GE_OWNERSHIP_REJECT && Level().CurrentEntity() == this && oxrmp::native::native_inventory_enabled())
            {
                if (just_before_destroy) oxrmp::native::retire_native_item(id);
                else oxrmp::native::note_ownership(id);
                Msg("OXRMP: observed local ownership reject item=%u destroy=%d", unsigned(id), int(just_before_destroy));
            }'''.replace(b"\n",an),1)
    go=game_object.read_bytes()
    gn=b"\r\n" if b"\r\n" in go else b"\n"
    include=b'#include "GameObject.h"'
    destroy=b"void CGameObject::net_Destroy()"+gn+b"{"
    if go.count(include)!=1 or go.count(destroy)!=1:
        raise SystemExit("Unexpected GameObject.cpp context")
    go=go.replace(include,include+gn+b'#include "oxrmp_native_bridge.hpp"'+gn+b'#include "runtime_api.hpp"',1)
    go=go.replace(destroy,destroy+gn+b"    oxrmp::native::retire_native_item(ID());"+gn+b"    oxrmp::runtime::campaign_destroyed(ID());",1)
    ae,go=ground_loot_hooks(ae,go)
    box_files=ground_box_ui(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files})
    for file,updated in box_files.items():
        if file in checkpoint_files:checkpoint_files[file]=updated
        elif file in talk_files:talk_files[file]=updated
        elif file in coop_files:coop_files[file]=updated
        else:marker_files[file]=updated
    # The original X8 ph_idle button invokes autosave and then immediate
    # UI/world effects in the same Lua callback; guard the exact physical
    # use before any of those stock effects can run.
    route_include=b'#include "GameObject.h"'
    use=b'    callback(GameObject::eUseObject)(scriptObj, obj->lua_game_object());'+gn+b'    return true;'
    if go.count(route_include)!=1 or go.count(use)!=1:raise SystemExit("Unexpected stock physical route use context")
    go=go.replace(route_include,route_include+gn+b'#include "stock_route_autosave.hpp"',1)
    go=go.replace(use,b'''    oxrmp::stock_route_autosave::PhysicalGuard oxrmp_physical_route(*this,obj);
    if (oxrmp_physical_route.denied()) return false;
    callback(GameObject::eUseObject)(scriptObj, obj->lua_game_object());
    return oxrmp_physical_route.finish();'''.replace(b"\n",gn),1)
    go=scene_witness.gameobject(go)
    if args.prepared_guest_actor: go=prepared_guest_actor.game_object_cpp(go)
    data=scene_witness.level(data,b"CLevel::~CLevel()")
    net=scene_witness.level(net,b"void CLevel::net_Stop()")
    data=static_surface.lifetime(data,b"CLevel::~CLevel()",False)
    net=static_surface.lifetime(net,b"void CLevel::net_Stop()",True)
    if args.native_guest_lifecycle_fixture:
        lifecycle_files=guest_lifecycle.edits(ENGINE,{**checkpoint_files,**marker_files,level:data,network:net})
        data=lifecycle_files.pop(level)
        net=lifecycle_files.pop(network)
        for file,updated in lifecycle_files.items():
            if file in checkpoint_files:checkpoint_files[file]=updated
            else:marker_files[file]=updated
    if args.native_guest_runtime_fixture:
        runtime_files=guest_runtime.edits(ENGINE,{**checkpoint_files,**marker_files,level:data,network:net})
        for file,updated in runtime_files.items():
            if file in checkpoint_files:checkpoint_files[file]=updated
            else:marker_files[file]=updated
    if args.prepared_guest_game_context:
        # Merge late with actual existing transfer/ground ownership and staged
        # runtime source images; never replace any earlier owner hooks.
        inventory_files=live_inventory.edits(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files,actor_events:ae})
        ae=inventory_files.pop(actor_events)
        for file,updated in inventory_files.items():
            if file in checkpoint_files:checkpoint_files[file]=updated
            elif file in talk_files:talk_files[file]=updated
            elif file in coop_files:coop_files[file]=updated
            else:marker_files[file]=updated
    # Native route carry identifies the exact CLevel incarnation, not the
    # reusable raw address or State which net_Stop already cleared before the
    # destructor. Keep preceding lifecycle patches' old anchors intact.
    ctor=b"CLevel::CLevel()"
    if data.count(ctor)!=1:raise SystemExit("Native route Level birth context")
    # Use the actual constructor body, not the next statement: optional
    # local guest Game/task overlays may add their own body prologue.
    opening=nl+b"{"+nl
    body=data.index(opening,data.index(ctor))+len(opening)
    data=data[:body]+b"    oxrmp::runtime::route_level_birth(this);"+nl+data[body:]
    loaded=b"void CLevel::OnAlifeSimulatorLoaded()"+nl+b"{"+nl+b"    MapManager().ResetStorage();"+nl+b"    GameTaskManager().ResetStorage();"
    if data.count(loaded)!=1:raise SystemExit("Native cross-load return context")
    data=data.replace(loaded,loaded+nl+b"    oxrmp::party_rollback::manual_cross_load_returned(this);",1)
    dead=b"oxrmp::runtime::shutdown();"
    if data.count(dead)!=2 or net.count(dead)!=1:raise SystemExit("Native route Level teardown contexts")
    def route_shutdown(buf,method,retiring):
        pos=buf.index(method)
        at=buf.index(dead,pos)
        call=b"oxrmp::runtime::shutdown(this, "+(b"true" if retiring else b"false")+b");"
        return buf[:at]+call+buf[at+len(dead):]
    data=route_shutdown(data,b"CLevel::~CLevel()",True)
    data=route_shutdown(data,b"void CLevel::OnFrame()",False)
    net=route_shutdown(net,b"void CLevel::net_Stop()",True)
    hd=hud.read_bytes()
    nh=b"\r\n" if b"\r\n" in hd else b"\n"
    header=b'#include "HUDManager.h"'
    draw=b"        UI().RenderFont();"
    if hd.count(header)!=1 or hd.count(draw)!=1: raise SystemExit("Unexpected HUDManager.cpp context")
    hd=hd.replace(header,header+nh+b'#include "runtime_api.hpp"',1)
    hd=hd.replace(draw,b"        oxrmp::runtime::draw_campaign();"+nh+draw,1)
    reticle=b"    m_pHUDTarget->Render();"
    if hd.count(reticle)!=1: raise SystemExit("Unexpected journal HUD render context")
    hd=hd.replace(reticle,reticle+nh+b"    oxrmp::runtime::draw_journal(m_pHUDTarget->GetHUDCrosshair().OXRMP_PanelShader());",1)
    if args.prepared_guest_game_context: hd=prepared_guest_hud.source(hd)
    if args.persistent_guest_frontend:
        frontend_files,data,net=persistent_guest_frontend.edits(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files},data,net)
        for file,updated in frontend_files.items():
            if file in checkpoint_files:checkpoint_files[file]=updated
            elif file in talk_files:talk_files[file]=updated
            elif file in coop_files:coop_files[file]=updated
            else:marker_files[file]=updated
    if args.native_guest_host_participant_fixture:
        participant_files,data=host_participant.edits(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files},data)
        for file,updated in participant_files.items():
            if file in checkpoint_files:checkpoint_files[file]=updated
            elif file in talk_files:talk_files[file]=updated
            elif file in coop_files:coop_files[file]=updated
            else:marker_files[file]=updated
    if args.native_guest_host_resources_fixture:
        resource_files=host_resources.edits(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files})
        for file,updated in resource_files.items():
            if file in checkpoint_files:checkpoint_files[file]=updated
            elif file in talk_files:talk_files[file]=updated
            elif file in coop_files:coop_files[file]=updated
            else:marker_files[file]=updated
    if args.native_guest_host_participant_fixture:
        motion_files=guest_motion.edits(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files})
        for file,updated in motion_files.items():
            if file in checkpoint_files:checkpoint_files[file]=updated
            elif file in talk_files:talk_files[file]=updated
            elif file in coop_files:coop_files[file]=updated
            else:marker_files[file]=updated
    if args.native_guest_host_body_fixture:
        body_host_files=host_body.edits(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files})
        for file,updated in body_host_files.items():
            if file in checkpoint_files:checkpoint_files[file]=updated
            elif file in talk_files:talk_files[file]=updated
            elif file in coop_files:coop_files[file]=updated
            else:marker_files[file]=updated
    if args.native_guest_host_contact_fixture:
        contact_files=host_primary_contact.edits(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files})
        for file,updated in contact_files.items():
            if file in checkpoint_files:checkpoint_files[file]=updated
            elif file in talk_files:talk_files[file]=updated
            elif file in coop_files:coop_files[file]=updated
            else:marker_files[file]=updated
    if args.native_guest_host_contact_fixture:
        attention_files=managed_ai_attention.edits(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files})
        # Compose the existing remote-stalker quarantine with the local
        # threat's per-NPC synchronous object handler. All other source
        # overlaps still fail closed instead of silently replacing a patch.
        expected_attention_overlap={ENGINE/'src/xrGame/ai/stalker/ai_stalker.cpp'}
        if (set(attention_files)&set().union(checkpoint_files,marker_files,talk_files,coop_files)!=expected_attention_overlap or
            not expected_attention_overlap.issubset(marker_files)):
            raise SystemExit("Unexpected overlapping managed sight/weapon patch writer")
        for file in expected_attention_overlap:marker_files[file]=attention_files.pop(file)
        coop_files.update(attention_files)
        projectile_files=managed_projectile.edits(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files})
        form=ENGINE/"src/xrEngine/xr_collide_form.h"
        # The host resource stage already owns this exact stock declaration.
        # Preserve its native CForm preflight and add only the separate
        # managed projectile cache refresh to the same header image.
        weapon=ENGINE/"src/xrGame/WeaponMagazined.cpp"
        weapon_modes=ENGINE/"src/xrGame/WeaponMagazined.h"
        if set(projectile_files)&set().union(checkpoint_files,marker_files,talk_files,coop_files)!={form,weapon,weapon_modes} or form not in marker_files or weapon not in coop_files or weapon_modes not in coop_files:
            raise SystemExit("Unexpected overlapping managed projectile patch writer")
        merged=projectile_files.pop(form)
        if merged.count(b"OXRMP_PrepareHostOwned(")!=1 or merged.count(b"OXRMP_RefreshManagedProjectile(")!=1:
            raise SystemExit("Lost existing private CForm proof or projectile cache refresh")
        marker_files[form]=merged
        # Preserve the ordinary NPC's exact managed-target shot loop while
        # fencing the distinct private PM entry before any stock mutation.
        merged_weapon=projectile_files.pop(weapon)
        if merged_weapon.count(b"permit_stock_shot(")!=1 or merged_weapon.count(b"block_private_discharge(")!=2:
            raise SystemExit("Lost ordinary NPC shot permit or private weapon entry fences")
        coop_files[weapon]=merged_weapon
        merged_modes=projectile_files.pop(weapon_modes)
        if merged_modes.count(b"friend class oxrmp::managed_supply::LocalPM;")!=1 or merged_modes.count(b"ShotPermit m_oxrmp_managed_fire{}")!=1:
            raise SystemExit("Lost ordinary NPC shot permit or private mode source witness")
        coop_files[weapon_modes]=merged_modes
        coop_files.update(projectile_files)
        zone_files=managed_zone.edits(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files})
        # Two server entity files now also own the actual retail actor RTTI
        # query, emitted earlier by the factory-pair patch. Preserve BOTH
        # independently verified witnesses exactly once; reject every other
        # previously unexpected overlap.
        actor_zone_header=ENGINE/'src/xrServerEntities/xrServer_Objects_ALife_Monsters.h'
        actor_zone_tu=ENGINE/'src/xrServerEntities/xrServer_Objects_ALife_Monsters_script3.cpp'
        expected_zone={actor_zone_header,actor_zone_tu}
        if set(zone_files)&set().union(checkpoint_files,marker_files,talk_files,coop_files)!=expected_zone or not expected_zone.issubset(marker_files):
            raise SystemExit("Unexpected overlapping managed zone patch writer")
        if (zone_files[actor_zone_header].count(b"bool OXRMP_RetailActorScriptWrapper(")!=1 or
            zone_files[actor_zone_header].count(b"bool OXRMP_ManagedAnomalyScriptWrapper(")!=1 or
            zone_files[actor_zone_header].count(b"bool OXRMP_ManagedVisualZoneScriptWrapper(")!=1 or
            zone_files[actor_zone_tu].count(b"bool OXRMP_RetailActorScriptWrapper(")!=1 or
            zone_files[actor_zone_tu].count(b"bool OXRMP_ManagedVisualZoneScriptWrapper(")!=1 or
            zone_files[actor_zone_tu].count(b"#include <typeinfo>")!=1):
            raise SystemExit("Lost actual retail actor or original zone wrapper proof")
        for file in expected_zone:marker_files[file]=zone_files.pop(file)
        coop_files.update(zone_files)
        mutant_files=mutant_condition.edits(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files,game_object:go})
        expected_mutant={ENGINE/'src/xrGame'/name for name in ('GameObject.h','GameObject.cpp','EntityCondition.h','EntityCondition.cpp','CharacterPhysicsSupport.h','CharacterPhysicsSupport.cpp','ai/monsters/control_animation_base.h','ai/monsters/control_animation_base.cpp','ai/monsters/basemonster/base_monster.h','ai/monsters/basemonster/base_monster.cpp','Entity.h','Entity.cpp','entity_alive.h','entity_alive.cpp','CustomMonster.h','CustomMonster.cpp','ai/monsters/ai_monster_squad.h','ai/monsters/ai_monster_squad.cpp','ai/monsters/ai_monster_squad_manager.h','ai/monsters/ai_monster_squad_manager.cpp')}
        if set(mutant_files)!=expected_mutant:
            raise SystemExit("Unexpected managed mutant condition patch writers")
        # GameObject.cpp is held in the direct writer (written after the maps).
        # Merge from its current bytes, never add a second writer.
        go=mutant_files.pop(game_object)
        if go.count(b'OXRMP_NoCombatCallbacks() const')!=1 or go.count(b'campaign_destroyed(ID())')!=1:
            raise SystemExit("Lost ordinary GameObject hooks or managed callback guard")
        for file,updated in mutant_files.items():
            owners=[group for group in (checkpoint_files,marker_files,talk_files,coop_files) if file in group]
            if len(owners)>1:raise SystemExit("Ambiguous managed mutant condition patch owner")
            if owners:owners[0][file]=updated
            else:coop_files[file]=updated

    if args.native_guest_host_contact_fixture:
        sleep_ui_files=managed_sleep_ui.edits(ENGINE)
        if set(sleep_ui_files)&set().union(checkpoint_files,marker_files,talk_files,coop_files):
            raise SystemExit("Unexpected managed native sleep UI writer")
        coop_files.update(sleep_ui_files)

    # Local Lua APIs for independently authored cooperative mods; native
    # owner/frame proof is re-established for every actual effect.
    # Available in every overlay but returns unavailable outside exact managed host.
    level_script=ENGINE/"src/xrGame/level_script.cpp"
    if level_script in set().union(checkpoint_files,marker_files,talk_files,coop_files):
        raise SystemExit("Unexpected overlapping OXRMP level Lua export")
    lua_source=level_script.read_bytes()
    nl=b"\r\n" if b"\r\n" in lua_source else b"\n"
    include=b'#include "pch_script.h"'
    registration=b'        def("get_target_obj", &g_get_target_obj),'
    if lua_source.count(include)!=1 or lua_source.count(registration)!=1:
        raise SystemExit("Unexpected stock level Lua registration")
    lua_source=lua_source.replace(include,include+nl+b'#include "runtime_api.hpp"'+nl+b'#include "GameTask.h"'+nl+b'#include "managed_clock_change_native.hpp"'+nl+b'#include "xrEngine/GameFont.h"',1)
    save_binding=nl.join((b'        def("IsImportantSave", &IsImportantSave)',b'    ];'))
    if lua_source.count(save_binding)!=1:raise SystemExit("Unexpected original important-save binding")
    lua_source=lua_source.replace(save_binding,save_binding+nl+b'    oxrmp::stock_route_autosave::binding::capture(luaState);'+nl+b'    oxrmp::stock_route_autosave::cutscene_binding::capture_level(luaState);',1)
    lua_source=lua_source.replace(include,include+nl+b'#include "stock_route_autosave_binding.hpp"',1)
    stock_clock=nl.join((b'        u32 value = days * 86400 + hours * 3600 + mins * 60;',
        b'        float fValue = static_cast<float>(value);',
        b'        value *= 1000; // msec',
        b'        g_pGamePersistent->Environment().ChangeGameTime(fValue);',
        b'        tpGame->alife().time_manager().change_game_time(value);'))
    if lua_source.count(stock_clock)!=1:raise SystemExit("Unexpected stock Lua clock mutation")
    lua_source=lua_source.replace(stock_clock,nl.join((
        b'        const auto oxrmp_clock_scene = static_cast<const void*>(&Level());',
        b'        const auto oxrmp_clock_server = static_cast<const void*>(Level().Server);',
        b'        const auto oxrmp_clock_before = tpGame->alife().time_manager().game_time();',
        b'        u32 value = days * 86400 + hours * 3600 + mins * 60;',
        b'        const auto oxrmp_environment_seconds = value;',
        b'        float fValue = static_cast<float>(value);',
        b'        value *= 1000; // msec',
        b'        const auto oxrmp_sleep_admission = oxrmp::runtime::sleep_clock_prepare(oxrmp_clock_scene,oxrmp_clock_server,oxrmp_environment_seconds,value,oxrmp_clock_before);',
        b'        if (oxrmp_sleep_admission < 0) return;',
        b'        g_pGamePersistent->Environment().ChangeGameTime(fValue);',
        b'        tpGame->alife().time_manager().change_game_time(value);',
        b'        const auto oxrmp_clock_after = tpGame->alife().time_manager().game_time();',
        b'        const bool oxrmp_sleep_verified = oxrmp_sleep_admission == 1 && oxrmp::runtime::sleep_clock_applied(oxrmp_clock_scene,oxrmp_clock_server,oxrmp_environment_seconds,value,oxrmp_clock_before,oxrmp_clock_after);',
        b'        if (!oxrmp_sleep_verified && oxrmp::managed_clock_change::record_stock_change(oxrmp_clock_scene, oxrmp_clock_server, oxrmp_environment_seconds, value, oxrmp_clock_before, oxrmp_clock_after))',
        b'            Msg("! OXRMP: stock script time jump requires the previous verified shared checkpoint (no exact shared sleep settlement)");')),1)
    lua_source=lua_source.replace(registration,
        b'        def("oxrmp_party_restrictor_status", +[](double id) -> int { return oxrmp::runtime::party_restrictor_status(id); }),'+nl+
        b'        def("oxrmp_task_party_zone", +[](CGameTask* task,const char* id,const CScriptGameObject* zone) -> bool { return oxrmp::runtime::stock_task_party_zone(task,id,zone); }),'+nl+
        b'        def("oxrmp_story_party_inside", +[](const CScriptGameObject* zone,const CScriptGameObject* actor) -> bool { return oxrmp::runtime::stock_story_party_inside(zone,actor); }),'+nl+
        b'        def("oxrmp_story_party_exit", +[](const CScriptGameObject* zone,const CScriptGameObject* actor) -> bool { return oxrmp::runtime::stock_story_party_exit(zone,actor); }),'+nl+
        b'        def("oxrmp_smart_party_distance", +[](double id) -> double { return oxrmp::runtime::stock_smart_party_distance(id); }),'+nl+
        b'        def("oxrmp_squad_spawn_near", +[](double id,double squad,double node,double graph) -> bool { return oxrmp::runtime::stock_squad_spawn_near(id,squad,node,graph); }),'+nl+
        b'        def("oxrmp_corpse_party_distance", +[](double id) -> double { return oxrmp::runtime::stock_corpse_party_distance(id); }),'+nl+
        b'        def("oxrmp_story_party_finale", +[](const CScriptGameObject* zone,const CScriptGameObject* actor) -> int { return oxrmp::runtime::stock_story_party_finale(zone,actor); }),'+nl+
        b'        def("oxrmp_task_money_due", +[](CGameTask* task,const char* id,double money,bool no_items) -> int { return oxrmp::runtime::stock_task_money_due(task,id,money,no_items); }),'+nl+
        b'        def("oxrmp_surge_party_active", +[]() -> int { return oxrmp::runtime::original_surge_party_active(); }),'+nl+
        b'        def("oxrmp_cop_loaded_final_ready", +[]() -> int { return oxrmp::runtime::cop_loaded_final_ready(); }),'+nl+
        b'        def("oxrmp_cop_phase_observed", +[](double phase,bool active,bool task,bool rumble,bool shock,bool quake,bool final,bool prior_rumble) { oxrmp::runtime::cop_phase_observed(phase,active,task,rumble,shock,quake,final,prior_rumble); }),'+nl+
        b'        def("oxrmp_surge_roster_status", +[](const char* roster,double nearest) -> int { return oxrmp::runtime::original_surge_roster_status(roster,nearest); }),'+nl+
        b'        def("oxrmp_original_surge_telepatic", +[](const char* roster,double serial,double power) -> int { return oxrmp::runtime::original_surge_telepatic_pulse(roster,serial,power); }),'+nl+
        b'        def("oxrmp_original_first_wave_birth", +[](double serial,double tick,double origin,double prior,double phase) -> bool { return oxrmp::runtime::original_first_wave_birth(serial,tick,origin,prior,phase); }),'+nl+
        b'        def("oxrmp_original_first_wave_observation", +[](const char* roster,double wave,double serial,double tick,double z,double power) -> int { return oxrmp::runtime::original_first_wave_observation(roster,wave,serial,tick,z,power); }),'+nl+
        b'        def("oxrmp_original_first_wave_end", +[](double wave) -> bool { return oxrmp::runtime::original_first_wave_end(wave); }),'+nl+
        b'        def("oxrmp_original_final_wave_birth", +[](double serial,double tick,double origin,double prior,double phase) -> bool { return oxrmp::runtime::original_final_wave_birth(serial,tick,origin,prior,phase); }),'+nl+
        b'        def("oxrmp_original_final_wave_observation", +[](const char* roster,double wave,double tick,double z) -> int { return oxrmp::runtime::original_final_wave_observation(roster,wave,tick,z); }),'+nl+
        b'        def("oxrmp_cop_surge_event", +[](const char* roster,double serial,double phase,bool final) -> int { return oxrmp::runtime::cop_surge_event(roster,serial,phase,final); }),'+nl+
        b'        def("oxrmp_original_final_wave_end", +[](double wave) -> bool { return oxrmp::runtime::original_final_wave_end(wave); }),'+nl+
        b'        def("oxrmp_emission_health_pulse", +[](double shelter,double serial,double loss) -> int { return oxrmp::runtime::scripted_emission_health_pulse(shelter,serial,loss); }),'+nl+
        b'        def("oxrmp_sleep_status", +[](double hours,CGameFont* font) -> const char* { return oxrmp::runtime::sleep_status(hours,font); }),'+nl+
        b'        def("oxrmp_sleep_request", +[](double hours) -> int { return oxrmp::runtime::sleep_request(hours); }),'+nl+
        b'        def("oxrmp_sleep_time_begin", +[](double hours) -> bool { return oxrmp::runtime::sleep_time_begin(hours); }),'+nl+
        b'        def("oxrmp_sleep_time_end", +[](double hours) -> bool { return oxrmp::runtime::sleep_time_end(hours); }),'+nl+
        b'        def("oxrmp_sleep_finish", +[]() { oxrmp::runtime::sleep_finish(); }),'+nl+
        b'        def("oxrmp_sleep_cancel", +[]() { oxrmp::runtime::sleep_cancel(); }),'+nl+registration,1)
    # Capture the actual pinned level.name closure immediately after its
    # native module is registered, not after loading a dialogue script.
    level_registered=b'    module(luaState, "actor_stats")'
    stock_name=b'        def("name", +[]() { return Level().name().c_str(); }),'
    if lua_source.count(level_registered)!=1 or lua_source.count(stock_name)!=1 or lua_source.index(stock_name)>=lua_source.index(level_registered):
        raise SystemExit("Unexpected native CoP level predicate registration")
    lua_source=lua_source.replace(include,include+nl+b'#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)'+nl+
        b'#include "stock_level_condition_native.hpp"'+nl+b'#endif',1)
    lua_source=lua_source.replace(level_registered,nl.join((
        b'#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)',
        b'    oxrmp::stock_level_condition::capture_registered_level_name(luaState);',
        b'#endif',b'',level_registered)),1)
    # The original game.translate_string registration follows level and
    # actor_stats. Capture its exact closure at the end of stock export.
    game_end=nl.join((b'            jump_to_level(m_position, m_level_vertex_id, m_game_vertex_id, {});',b'        })',b'    ];',b'}'))
    if lua_source.count(game_end)!=1 or lua_source.count(b'        def("translate_string", &translate_string),')!=1:
        raise SystemExit("Unexpected pinned game translation registration")
    lua_source=lua_source.replace(include,include+nl+b'#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)'+nl+
        b'#include "stock_farewell_translation_binding.hpp"'+nl+b'#endif',1)
    lua_source=lua_source.replace(game_end,game_end[:-1]+nl.join((
        b'#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)',
        b'    oxrmp::stock_farewell_translation::capture_stock(luaState);',b'#endif',b'}')),1)
    coop_files[level_script]=lua_source
    # One exact privately supplied AtmosFear source adapter: transform only
    # the already opened effective VFS script in its original native loader.
    # The normal compiler, namespace, error and reader lifetimes are unchanged.
    script_engine=ENGINE/"src/xrScriptEngine/script_engine.cpp"
    if script_engine in set().union(checkpoint_files,marker_files,talk_files,coop_files):
        raise SystemExit("Unexpected overlapping OXRMP original surge loader")
    script_data=script_engine.read_bytes();sn=b"\r\n" if b"\r\n" in script_data else b"\n"
    script_include=b'#include "script_engine.hpp"'
    stock_read=sn.join((b'    if (!load_buffer(lua(), static_cast<LPCSTR>(l_tpFileReader->pointer()), l_tpFileReader->length(),',
        b'        l_caLuaFileName, caNameSpaceName))'))
    if script_data.count(script_include)!=1 or script_data.count(stock_read)!=1:
        raise SystemExit("Unexpected pinned original script reader context")
    script_data=script_data.replace(script_include,script_include+sn+b'#include "../../../../adapters/openxray16/original_surge_task_adapter_native.hpp"'+sn+b'#include "../../../../adapters/openxray16/stock_task_party_script_native.hpp"',1)
    script_data=script_data.replace(stock_read,sn.join((
        b'    auto oxrmp_original_surge = oxrmp::original_surge_task::installed_source(caScriptName, caNameSpaceName,',
        b'        static_cast<LPCSTR>(l_tpFileReader->pointer()), l_tpFileReader->length());',
        b'    if (oxrmp_original_surge) Msg("OXRMP: exact mounted cooperative surge adapter enabled");',
        b'    if (!oxrmp_original_surge) oxrmp_original_surge = oxrmp::stock_task_party::installed_source(caScriptName, caNameSpaceName,',
        b'        static_cast<LPCSTR>(l_tpFileReader->pointer()), l_tpFileReader->length());',
        b'    if (!load_buffer(lua(), oxrmp_original_surge ? oxrmp_original_surge->data() : static_cast<LPCSTR>(l_tpFileReader->pointer()),',
        b'        oxrmp_original_surge ? oxrmp_original_surge->size() : l_tpFileReader->length(), l_caLuaFileName, caNameSpaceName))')),1)
    # Capture the actual stock Lua PRNG after its native library is opened,
    # before scripts can rebind it. Only the exact original dynamic farewell
    # draw (1..99) is exposed to the native host dialogue provider.
    stock_math=b'    luajit::open_lib(lua(), LUA_MATHLIBNAME, luaopen_math);'
    if script_data.count(stock_math)!=1:raise SystemExit("Unexpected original Lua math registration")
    script_data=script_data.replace(script_include,script_include+sn+b'#include "../../../../adapters/openxray16/stock_farewell_random_native.hpp"',1)
    script_data=script_data.replace(stock_math,stock_math+sn+b'    oxrmp::stock_farewell_random::capture_stock(lua());',1)
    script_data+=sn+b'bool CScriptEngine::OXRMP_StockFarewellRandom(bool consume, unsigned& result) noexcept { return oxrmp::stock_farewell_random::verified(lua(),consume,result); }'+sn
    script_header=ENGINE/"src/xrScriptEngine/script_engine.hpp"
    script_decl=b'    lua_State* lua() { return m_virtual_machine; }'
    header_data=script_header.read_bytes();hn=b"\r\n" if b"\r\n" in header_data else b"\n"
    if script_header in set().union(checkpoint_files,marker_files,talk_files,coop_files) or header_data.count(script_decl)!=1:
        raise SystemExit("Unexpected original Lua facade context")
    coop_files[script_header]=header_data.replace(script_decl,script_decl+hn+b'    bool OXRMP_StockFarewellRandom(bool consume, unsigned& result) noexcept;',1)
    coop_files[script_engine]=script_data
    # Native owner-only reverse census of the real stock server's entity map.
    # No public enumeration/RPC API; preserve all fixture lifecycle overlays.
    census_server=ENGINE/"src/xrGame/xrServer.h"
    blood_header=ENGINE/"src/xrGame/ai/monsters/bloodsucker/bloodsucker.h"
    blood_source=ENGINE/"src/xrGame/ai/monsters/bloodsucker/bloodsucker.cpp"
    for file,old,new in (
        (census_server,b"class xrServer : public IPureServer\n{",
         b"namespace oxrmp::campaign_native { struct HostAgentSource; }\nclass xrServer : public IPureServer\n{\n    friend struct oxrmp::campaign_native::HostAgentSource;"),
        (blood_header,b"    void renderable_Render(u32 context_id, IRenderable* root) override;",
         b"    void renderable_Render(u32 context_id, IRenderable* root) override;\n    bool OXRMP_StockModelVisible() const noexcept { return m_visibility_state != no_visibility; }"),
        (blood_source,b"    if (m_visibility_state != no_visibility)\n    {\n        inherited::renderable_Render(context_id, root);",
         b"    if (OXRMP_StockModelVisible())\n    {\n        inherited::renderable_Render(context_id, root);")):
        owners=[m for m in (checkpoint_files,marker_files,talk_files,coop_files) if file in m]
        if len(owners)>1:raise SystemExit("Ambiguous native census source owner: "+str(file))
        data0=owners[0][file] if owners else file.read_bytes()
        line=b"\r\n" if b"\r\n" in data0 else b"\n";before=old.replace(b"\n",line);after=new.replace(b"\n",line)
        if data0.count(before)!=1:raise SystemExit("Unexpected native census source context: "+str(file))
        (owners[0] if owners else coop_files)[file]=data0.replace(before,after,1)
    # The stock idle observation composes after the optional CustomZone
    # native damage hooks, without replacing them or a second disk writer.
    particle_files=idle_particle_edits(ENGINE,{**checkpoint_files,**marker_files,**talk_files,**coop_files})
    for file,updated in particle_files.items():
        owners=[m for m in (checkpoint_files,marker_files,talk_files,coop_files) if file in m]
        if len(owners)>1:raise SystemExit("Ambiguous native idle particle source owner: "+str(file))
        (owners[0] if owners else coop_files)[file]=updated
    cm=cmake.read_bytes()
    append=b"""
# OXRMP experimental integration (local overlay)
set(OXRMP_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../..")
set(OXRMP_ENET ON CACHE BOOL "" FORCE)
set(OXRMP_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${OXRMP_ROOT}" "${CMAKE_BINARY_DIR}/oxrmp")
target_include_directories(xrGame PRIVATE "${OXRMP_ROOT}/adapters/openxray16")
target_link_libraries(xrGame PRIVATE oxrmp_net ${CMAKE_DL_LIBS})
"""
    if args.prepared_guest_actor:
        if append.count(b'add_subdirectory("${OXRMP_ROOT}"')!=1: raise SystemExit("Unexpected prepared fixture CMake context")
        append=append.replace(b'add_subdirectory("${OXRMP_ROOT}"',b'set(OXRMP_PREPARED_GUEST_ACTOR ON)\ntarget_compile_definitions(xrGame PRIVATE OXRMP_PREPARED_GUEST_ACTOR=1)\nadd_subdirectory("${OXRMP_ROOT}"',1)
    if args.prepared_guest_game_context:
        append=append.replace(b'add_subdirectory("${OXRMP_ROOT}"',b'set(OXRMP_PREPARED_GUEST_GAME_CONTEXT ON)\ntarget_compile_definitions(xrGame PRIVATE OXRMP_PREPARED_GUEST_GAME_CONTEXT=1)\nadd_subdirectory("${OXRMP_ROOT}"',1)
    if args.prepared_guest_physics:
        append=append.replace(b'add_subdirectory("${OXRMP_ROOT}"',b'set(OXRMP_PREPARED_GUEST_PHYSICS ON)\ntarget_compile_definitions(xrGame PRIVATE OXRMP_PREPARED_GUEST_PHYSICS=1)\nadd_subdirectory("${OXRMP_ROOT}"',1)
    if args.prepared_guest_world:
        append=append.replace(b'add_subdirectory("${OXRMP_ROOT}"',b'set(OXRMP_PREPARED_GUEST_WORLD ON)\ntarget_compile_definitions(xrGame PRIVATE OXRMP_PREPARED_GUEST_WORLD=1)\nadd_subdirectory("${OXRMP_ROOT}"',1)
    if args.prepared_guest_body:
        append=append.replace(b'add_subdirectory("${OXRMP_ROOT}"',b'set(OXRMP_PREPARED_GUEST_BODY ON)\ntarget_compile_definitions(xrGame PRIVATE OXRMP_PREPARED_GUEST_BODY=1)\nadd_subdirectory("${OXRMP_ROOT}"',1)
    if args.persistent_guest_frontend:
        append=append.replace(b'add_subdirectory("${OXRMP_ROOT}"',b'set(OXRMP_PERSISTENT_GUEST_FRONTEND ON)\ntarget_compile_definitions(xrGame PRIVATE OXRMP_PERSISTENT_GUEST_FRONTEND=1)\nadd_subdirectory("${OXRMP_ROOT}"',1)
    if args.native_guest_lifecycle_fixture:
        append+=b"target_compile_definitions(xrGame PRIVATE OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1)\ntarget_compile_definitions(oxrmp_net PRIVATE OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1)\n"
    if args.native_guest_runtime_fixture:
        append+=b"target_compile_definitions(xrGame PRIVATE OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE=1)\n"
    if args.native_guest_host_participant_fixture:
        append=append.replace(b'add_subdirectory("${OXRMP_ROOT}"',b'set(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE ON)\ntarget_compile_definitions(xrGame PRIVATE OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE=1)\nadd_subdirectory("${OXRMP_ROOT}"',1)
    if args.native_guest_host_resources_fixture:
        append=append.replace(b'add_subdirectory("${OXRMP_ROOT}"',b'set(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE ON)\ntarget_compile_definitions(xrGame PRIVATE OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE=1)\nadd_subdirectory("${OXRMP_ROOT}"',1)
    if args.native_guest_host_participant_fixture:
        append=append.replace(b'add_subdirectory("${OXRMP_ROOT}"',b'set(OXRMP_NATIVE_GUEST_MOTION ON)\nadd_subdirectory("${OXRMP_ROOT}"',1)
    if args.native_guest_host_body_fixture:
        append=append.replace(b'add_subdirectory("${OXRMP_ROOT}"',b'set(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE ON)\ntarget_compile_definitions(xrGame PRIVATE OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE=1)\nadd_subdirectory("${OXRMP_ROOT}"',1)
    if args.native_guest_host_contact_fixture:
        append=append.replace(b'add_subdirectory("${OXRMP_ROOT}"',b'set(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE ON)\ntarget_compile_definitions(xrGame PRIVATE OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE=1)\nadd_subdirectory("${OXRMP_ROOT}"',1)
    # xrGame is at engines/openxray16/src/xrGame; four parents reach project root.
    if not (ROOT/"third_party/enet/CMakeLists.txt").exists(): raise SystemExit("Initialize ENet first")
    required=('runtime_api.hpp','runtime_impl.hpp','oxrmp_native_bridge.hpp','bridge.hpp','visual_proxy.hpp','actor_spatial.hpp','native_query_body.hpp','world_binding.hpp','native_inventory.hpp','campaign_native.hpp','npc_community_native.hpp','host_agent_source.hpp','campaign_capture.hpp','campaign_view.hpp','player_collision.hpp','collision_math.hpp','held_visual.hpp','held_attachment.hpp','held_asset.hpp','dialogue_native.inc','dialogue_runtime.hpp','dialogue_transport.hpp','dialogue_transport.inc','dialogue_hud.hpp','dialogue_hud_style.hpp','dialogue_card_skin.hpp','dialogue_view.hpp')
    required+=('prepared_guest_actor.hpp','prepared_guest_actor.inc','prepared_guest_binding.hpp','native_guest_lifecycle.hpp','prepared_guest_game_seed.hpp','prepared_guest_game_context.hpp','prepared_guest_game_context.inc','prepared_guest_physics.inc')
    required+=('native_guest_host_owner.hpp','native_guest_host_runtime.hpp','managed_clock_change_native.hpp','managed_sleep_state.hpp','managed_sleep_native.hpp','managed_sleep_registry.inc','managed_zone_geometry.hpp','managed_zone_hooks.hpp','managed_artifact_hooks.hpp','managed_artifact_native.hpp','managed_artifact_stock_native.hpp')
    if args.native_guest_host_participant_fixture: required+=('native_guest_motion.hpp','native_guest_motion_native.hpp','native_guest_motion_actor.inc','managed_stamina.hpp','managed_stamina_native.inc','native_guest_motion_world.inc','native_guest_motion_shape.inc','native_guest_body_shape.hpp')
    if args.native_guest_host_participant_fixture: required+=('native_host_participant.hpp','native_host_participant.inc','native_host_participant_bank.hpp')
    if args.native_guest_host_participant_fixture: required+=('native_guest_managed_frame.inc',)
    if args.native_guest_host_resources_fixture: required+=('native_host_resources.inc',)
    if args.native_guest_host_body_fixture: required+=('managed_pstor_source.hpp','managed_pstor_native.hpp')
    if args.native_guest_host_body_fixture: required+=('native_host_body_world.inc','native_host_body_owner.inc','native_host_foot_path.hpp','managed_stock_ruck.hpp','managed_stock_local.hpp','managed_stock_cartridge.hpp','managed_stock_pm.hpp','managed_stock_ammo.hpp','managed_stock_jacket.hpp','managed_stock_echo.hpp','managed_medusa_recipe.hpp','managed_stock_medusa.hpp','managed_echo_active.hpp','managed_echo_scan_native.hpp','managed_pm_reload.hpp','managed_pm_hand.hpp','managed_ruck_layout.hpp','managed_ruck_registry.inc','managed_world_drop_registry.inc','managed_medkit.hpp','managed_medkit_native.hpp','managed_medkit_native.inc','managed_medkit_registry.inc','managed_consumable_native.hpp','managed_consumable_native.inc','managed_projectile.hpp','managed_projectile_native.inc','managed_projectile_registry.inc','managed_zone_damage.hpp','managed_zone_damage_native.hpp','managed_zone_damage_native.inc','managed_material_radiation.hpp','managed_material_native.inc','managed_zone_registry.inc','managed_scripted_emission_native.inc','managed_wound_native.inc','managed_survival_native.inc','managed_sleep_condition.hpp','managed_sleep_condition_native.inc','managed_avatar_native.hpp','managed_weapon_visual_native.hpp','native_pm_sound.hpp',)
    if args.native_guest_host_contact_fixture: required+=('native_host_primary_contact_world.inc','native_host_primary_contact_geom.inc','native_host_contact_classes.hpp','managed_projectile_stamp.hpp','managed_projectile_receipt.hpp','managed_mutant_impact.hpp','managed_mutant_species_native.hpp','managed_guest_flight.hpp','managed_guest_flight_target.inc','managed_guest_flight_contact.inc','managed_projectile_hooks.hpp','managed_projectile_native.hpp','managed_zone_hooks.hpp','managed_zone_native.hpp','managed_zone_stock_native.hpp','managed_gigant_stomp_native.hpp','managed_shelter_native.hpp','managed_sleep_zone.hpp')
    if args.native_guest_host_contact_fixture: required+=('managed_guest_discharge_native.inc',)
    required+=('managed_scripted_emission.hpp','managed_alife_proximity.hpp','managed_alife_switch_native.hpp','managed_scripted_first_wave.hpp','managed_scripted_final_wave.hpp','managed_guest_attribution.hpp','surge_source_export_native.hpp','sleep_source_export_native.hpp','original_surge_task_adapter.hpp','original_surge_task_adapter_native.hpp','original_cop_surge.hpp','original_surge_shelter_roster.hpp','stock_task_party_script.hpp','stock_task_party_script_native.hpp','stock_story_zone_script.hpp','stock_story_zone_native.hpp','stock_story_stalker_data.inc','stock_story_anomaly_native.inc','stock_story_relocation_native.inc','stock_base_alarm_script.hpp','stock_base_alarm_native.inc','stock_story_actor_identity.hpp','stock_smart_proximity_script.hpp','stock_smart_proximity_native.inc','stock_squad_spawn_script.hpp','stock_squad_spawn_native.inc','stock_corpse_cleanup_script.hpp','stock_corpse_cleanup_native.inc','stock_finale_zone_native.hpp','stock_task_party_scope.hpp','stock_task_party_native.hpp','stock_task_grant.hpp','stock_task_grant_native.inc','stock_task_grant_guest.inc','stock_task_completion_source.hpp','stock_task_completion_predicates_native.hpp','stock_task_completion_shape.inc','stock_task_completion_native.inc','stock_task_grant_row.hpp','stock_task_grant_index.hpp','stock_dynamic_reward_native.hpp','stock_task_reward_source.hpp','stock_task_shared_effect_native.hpp','stock_dynamic_hello_native.hpp','stock_farewell_random_native.hpp','stock_farewell_native.hpp','stock_farewell_translation_binding.hpp')
    required+=('prepared_guest_game_binding.hpp','prepared_guest_game_owner.inc')
    required+=('prepared_guest_world_order.hpp','prepared_guest_world_native.inc','prepared_guest_world_owner.hpp')
    required+=('prepared_empty_inventory.inc','prepared_guest_body_config.hpp','prepared_guest_body_config_native.hpp','oxrmp_prepared_body_native.inc','prepared_guest_body_owner.inc','persistent_guest_frontend.hpp','persistent_guest_owner.inc')
    required+=('prepared_guest_pose.hpp','prepared_guest_sweep.hpp','prepared_guest_solved_pose.hpp','prepared_guest_solved_sweep.hpp','oxrmp_solved_body_refresh.inc','oxrmp_prepared_body_refresh.inc','persistent_guest_actor_native.inc','prepared_guest_view_contract.hpp','prepared_guest_view_native.hpp','prepared_guest_scene_rows.hpp','native_ground_display.hpp','native_atmosphere_display.hpp','native_idle_particles_display.hpp','guest_level_modifiers.hpp','native_zone_observation.hpp','native_combat_capture.hpp','native_npc_perception_capture.hpp','native_creature_cycle.hpp','stock_party_gait_native.hpp','stock_host_animation_native.hpp','stock_gadget_native.hpp','native_stalker_sight.hpp','native_mount_pose.hpp','managed_ai_attention_hooks.hpp','managed_ai_attention_native.hpp','managed_melee_species_native.hpp','managed_npc_fire_stock.hpp','managed_guest_contact_threat.hpp','managed_stalker_contact_native.hpp')
    required+=('native_guest_runtime_bridge.hpp','native_guest_transport_gate.hpp','native_guest_seed_gate.hpp','managed_avatar.hpp','stock_weapon_animation.hpp','stock_weapon_animation_native.hpp')
    required+=('prepared_guest_task_role.hpp','prepared_guest_task_role.inc','prepared_guest_hud_policy.hpp')
    required+=('guest_story_scope.hpp','guest_story_native.hpp','guest_story_native.inc','live_inventory_native.hpp','live_inventory_native.inc','live_inventory_events.hpp','live_inventory_capture.hpp','native_ruck_transfer.hpp','native_ruck_transfer_runtime.hpp','native_ruck_transfer_runtime.inc','personal_currency_ledger.hpp','personal_currency_native.hpp','personal_currency_native.inc','guest_story_adopt.hpp')
    required+=('stock_sokolov_note_native.hpp','stock_kovalsky_dialogue_rules.hpp','stock_raid_rules.hpp','stock_raid_native.hpp','stock_campaign_custody_rules.hpp','stock_campaign_custody_native.hpp','stock_pripyat_start_rules.hpp')
    required+=('stock_registry_world_reads.hpp','stock_simulation_contact_native.hpp','stock_universal_dialogue.hpp','stock_universal_dialogue_native.hpp','stock_smart_dialogue_binding.hpp','stock_quest_inquiry.hpp','stock_quest_inquiry_native.hpp')
    required+=('typed_stock_quest.hpp','stock_shared_turnin_rules.hpp','stock_shared_turnin_native.hpp','typed_stock_metadata.hpp','stock_actor_info_binding_native.hpp','stock_actor_info_callback_native.hpp','stock_dialogue_money_rules.hpp','stock_dialogue_money_native.hpp','typed_stock_native.hpp','typed_stock_native.inc','stock_script_shape_lua.hpp','stock_level_condition_native.hpp','stock_surge_condition_native.hpp','stock_alife_condition_rules.hpp','stock_alife_info_binding_native.hpp','stock_alife_condition_native.hpp','stock_story_life_rules.hpp','stock_story_life_native.hpp','stock_registered_contact.hpp','stock_registered_contact_native.hpp','stock_actor_wallet_condition_rules.hpp','stock_actor_wallet_binding_native.hpp','stock_actor_wallet_condition_native.hpp','stock_member_predicates.hpp','stock_dialogue_graph.hpp','stock_dialogue_party.hpp','stock_dialogue_final_receipt.hpp','stock_task_marker.hpp','stock_task_marker_lookup.hpp','stock_task_marker_enum_native.hpp','stock_task_spot_recipe.hpp','native_quest_marker_capture.hpp')
    required+=('remote_host_transport.hpp','static_surface_ticket.hpp','static_surface_entry.hpp','static_surface_native.inc','remote_checkpoint_scene_native.hpp','remote_guest_resume.hpp','remote_checkpoint_scene_owner.inc','static_surface_layout.hpp','spectator_renderer.hpp','static_surface_mode.hpp','observer_view_input.hpp','managed_view_input.hpp','observer_action_panel.hpp','observer_action_display.hpp','managed_dialogue_panel.hpp','managed_dialogue_display.hpp','dialogue_watch_display.hpp','remote_private_bag_display.hpp','remote_inventory_grid.hpp','remote_native_optic.hpp','remote_native_scope_mask.hpp','managed_pm_recipe.hpp','remote_native_vital_hud.hpp','remote_native_quick_hud.hpp','remote_native_minimap.hpp','remote_native_pda.hpp','remote_native_pda_map.hpp','remote_held_hud_pass.hpp','remote_held_pm_display.hpp','managed_party_radar.hpp','managed_party_radar_display.hpp')
    required+=('managed_supply_checkpoint.hpp','managed_supply_hooks.hpp','managed_supply_debit.hpp','managed_world_drop.hpp','managed_jacket_recipe.hpp','managed_jacket_wear_receipt.hpp','managed_echo_recipe.hpp','pending_observer_npc.hpp','pending_observer_reach.hpp','pending_observer_quest_api.hpp','pending_observer_quest_gate.hpp','pending_observer_quest_native.inc','pending_inventory_actions.hpp','pending_inventory_activation.hpp','pending_inventory_hooks.hpp','pending_inventory_native.inc','pending_inventory_startup.hpp','personal_checkpoint_native.hpp','private_route_run.hpp','menu_host_route.hpp','private_route_hooks.hpp','private_route_native.inc')
    required+=('host_identity.hpp','host_field.hpp','remote_gaze.hpp','loadout_projection.hpp','gadget_visual.hpp')
    required+=('visual_overlay_native.hpp','host_only_rollback.hpp','host_only_recovery.hpp','remote_checkpoint_cache.hpp','remote_host_campaign.hpp','menu_host_loaded_group.hpp','remote_member_continuity.hpp','remote_native_owner_group.hpp','remote_native_owner_startup.hpp','remote_native_pending_body.hpp','remote_native_registry_owner.hpp','remote_prepared_ruck.hpp','remote_prepared_ruck_registry.inc','remote_first_enrollment_registry.inc','remote_active_role_registry.inc','remote_gift_registry.inc','remote_quest_handoff_registry.inc','remote_emission_registry.inc','remote_zone_registry.inc','remote_zone_condition.hpp','remote_live_group_save.hpp','remote_common_archive.hpp','host_epoch_owner.hpp','remote_manual_load.hpp','manual_shared_rejoin.hpp','cross_shared_rejoin.hpp','cold_shared_rejoin.hpp','managed_life_edge.hpp','managed_rejoin_timing.hpp')
    required+=('corpse_rig_native.hpp','corpse_capture_native.hpp','native_world_props_capture.hpp','native_world_props_display.hpp')
    required+=('stock_route_autosave.hpp','stock_route_autosave_binding.hpp','stock_route_autosave_native.inc')
    required+=('stock_plant_custody_native.hpp','stock_plant_custody_native.inc','stock_quest_pickup_native.hpp','stock_quest_pickup_native.inc')
    required+=('coop_map_draw.hpp','host_checkpoint_map.hpp','coop_peer_view.hpp','coop_transfer_preview.hpp','host_ruck_transfer_ui.hpp','host_ruck_transfer_source.inc','corpse_ruck_source.inc','host_medkit_credit.hpp','cop_host_credit_script.hpp')
    required+=('bounded_format.hpp','journal_capture.hpp','journal_runtime.hpp','journal_view_native.hpp','journal_view.hpp','shared_quest_panel.hpp')
    required+=('checkpoint_file.hpp','stock_save_file.hpp','checkpoint_hooks.hpp','arrival_writer_hooks.hpp','native_arrival_writer.hpp','checkpoint_options.hpp','checkpoint_runtime.inc','checkpoint_transport.hpp','checkpoint_transport.inc','handoff_save_chunks.hpp')
    required+=('peer_nickname.hpp','peer_aim.hpp','peer_label_native.hpp','peer_name_edit.hpp','peer_identity_native.hpp','peer_identity_transport.hpp','peer_identity_transport.inc')
    required+=('personal_native.hpp','personal_native_body.inc','remote_authority_policy.hpp')
    required+=('coop_menu.hpp','coop_menu_layout.hpp','coop_menu_widgets.hpp','remote_ip_approval_menu.hpp','remote_join_flow.hpp','remote_join_probe.hpp','checkpoint_preflight_recovery.hpp','menu_entry.hpp','menu_text.hpp','menu_session.hpp','menu_session.inc')
    required+=('ground_loot_hooks.hpp','host_ground_source.hpp','item_script_policy.hpp','ground_save_gate.hpp','ground_loot_native.inc','cop_world_supply_script.hpp','cop_medusa_script.hpp','cop_box_script.hpp','ground_loot_render.hpp','ground_loot_tracking.hpp','ground_target.hpp','ground_target_native.hpp','ground_loot_spatial.hpp','ground_loot_transport.hpp')
    missing=[name for name in required if not (ROOT/'adapters/openxray16'/name).is_file()]
    if missing: raise SystemExit('Missing adapter headers: '+', '.join(missing))
    if args.prepared_guest_game_context:
        verify_smart_binding_include_routes(ENGINE,ROOT,{**checkpoint_files,**marker_files,**talk_files,**coop_files},cm+append)
    if args.check:
        print('Pinned source contexts and adapter headers validated; no files modified.')
        return
    # Use a unique include name to avoid colliding with an engine header.
    for file,updated in checkpoint_files.items(): file.write_bytes(updated)
    for file,updated in coop_files.items(): file.write_bytes(updated)
    level.write_bytes(data)
    network.write_bytes(net)
    cmake.write_bytes(cm+append)
    door_header.write_bytes(dh)
    door_source.write_bytes(ds)
    actor_events.write_bytes(ae)
    for file,content in marker_files.items(): file.write_bytes(content)
    for file,data in talk_files.items(): file.write_bytes(data)
    actor_cpp.write_bytes(player_collision_bytes)
    hud.write_bytes(hd)
    game_object.write_bytes(go)
    print("Local overlay applied; build with upstream CMake instructions.")
if __name__=="__main__":
    main()
