#!/usr/bin/env python3
"""Read-only pinned native actor STATE boundary and optional supplied CoP oracle."""
import argparse
import hashlib
from pathlib import Path
import re
import sys
import zipfile

root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("engine",type=Path)
parser.add_argument("--private-input",type=Path)
args=parser.parse_args()
engine=args.engine.resolve()
a=root/"adapters/openxray16"

def ordered(body,*tokens):
    i=0
    for token in tokens:i=body.index(token,i)+len(token)

def text(path):return path.read_text(encoding="utf-8-sig")

entity=engine/"src/xrServerEntities"
monster=entity/"xrServer_Objects_ALife_Monsters.cpp"
stock=text(monster)
ordered(stock,"void CSE_ALifeCreatureActor::STATE_Write(NET_Packet& tNetPacket)",
        "inherited1::STATE_Write(tNetPacket);","inherited2::STATE_Write(tNetPacket);",
        "inherited3::STATE_Write(tNetPacket);","tNetPacket.w_u16(m_holderID);")
ordered(text(entity/"xrServer_Object_Base.cpp"),"void CSE_Abstract::Spawn_Write(", "tNetPacket.w_begin(M_SPAWN);",
        "u32 position = tNetPacket.w_tell();","tNetPacket.w_u16(0);","STATE_Write(tNetPacket);",
        "tNetPacket.w_tell() - position","tNetPacket.w_seek(position")
ordered(text(entity/"script_net_packet_script.cpp"),'.def("w_bool", +[](NET_Packet* self, bool value)',"self->w_u8(value ? 1 : 0);")
assert "w_tell() { return B.count; }" in text(engine/"src/xrCore/net_utils.h")
assert 'XRGAME_EXPORTS' in text(engine/"src/xrGame/xrGame.vcxproj")
assert 'XRGAME_EXPORTS' in text(engine/"src/xrGame/CMakeLists.txt")

# Apply actual pinned edits in memory; no engine file, compiler or game touched.
sys.path.insert(0,str(root/"tools"))
from patch_checkpoints import checkpoint_edits
from patch_save_world_witness import save_world_edits
parts=checkpoint_edits(engine)
extras={}
save_world_edits(engine,parts,extras)
modified=extras[monster].decode()
i=modified.index('#include "save_world_witness.hpp"')
assert modified.rfind("#ifdef XRGAME_EXPORTS",0,i)>modified.rfind("#endif",0,i), "include escaped xrGame-only source block"
ordered(modified,"void CSE_ALifeCreatureActor::STATE_Write(", "inherited3::STATE_Write(tNetPacket);",
        "tNetPacket.w_u16(m_holderID);","#ifdef XRGAME_EXPORTS",
        "stock_actor_state_end(&tNetPacket,ID,","static_cast<const CSE_ALifeDynamicObject*>(this)",
        "tNetPacket.w_tell(),m_holderID);","#endif")
registry=extras[engine/"src/xrGame/alife_object_registry.cpp"].decode()
ordered(registry,"stock_object_enter(&memory_stream,oxrmp_parent_id,oxrmp_parent_instance)",
        "NET_Packet tNetPacket;", "stock_actor_packet_begin(&memory_stream,oxrmp_parent_id,oxrmp_parent_instance,&tNetPacket)",
        "object->Spawn_Write(tNetPacket, TRUE);","stock_actor_packet_end(&memory_stream,oxrmp_parent_id,oxrmp_parent_instance,&tNetPacket,tNetPacket.B.count)",
        "memory_stream.w_u16(u16(tNetPacket.B.count));","memory_stream.w(tNetPacket.B.data, tNetPacket.B.count);")

writer=text(a/"save_world_witness.hpp")
ordered(writer,"void actor_packet_begin(","actor_packet_seen_||!packet||!registry_row(owner,id,instance)",
        "actor_packet_=packet;actor_instance_=instance",
        "void actor_state_end(","packet!=actor_packet_","instance==actor_instance_)actor_fault()",
        "id!=0||instance!=actor_instance_||actor_state_||end<4","actor_state_=ActorStateBoundary{end,0,holder}",
        "void actor_packet_end(","packet!=actor_packet_||instance!=actor_instance_||!actor_state_",
        "actor_state_->packet_size=size;actor_packet_complete_=true","Frozen freeze(","if(actor_packet_complete_&&!actor_packet_fault_)f->actor_state=actor_state_")
native=text(a/"native_arrival_writer.hpp")
ordered(native,"bound.packet_size!=packet_size||bound.native_end>packet_size||bound.native_end<state_start+18",
        "bound.holder!=UINT16_MAX","native_end=payload+bound.native_end-2","View holder{native_end-2,2}",
        "holder.le(2)!=bound.holder","trailer=packet_size-bound.native_end","encoding==ActorStateKind::direct","if(trailer)return {}",
        "encoding==ActorStateKind::retail_script","trailer!=3||native_end[0]>1||native_end[1]!=1||native_end[2]!=0",
        "p.graph=static_cast<std::uint16_t>", "position!=p.position||yaw!=p.angle[1]||pitch!=p.angle[0]||roll!=0.f")
ordered(native,"bool serialized(const std::string& slot", "!facts.world_sample->actor_state",
        "route_.source.actor_state_kind,*facts.world_sample->actor_state")
checkpoint=text(a/"checkpoint_runtime.inc")
ordered(checkpoint,"stock_story_actor_identity::exact(*g_actor,*story)",
        "story->m_tClassID==stock_story_actor_identity::retail_clsid?aw::ActorStateKind::retail_script",
        'cop_resource("$game_scripts$","se_actor.script",actor_pin)',
        'cop_resource("$game_scripts$","_g.script",marker_pin)',
        "canonical,std::move(tasks),actor_state_kind")

if args.private_input:
    # Private archives supplied by the owner; inspect only exact script shape
    # and hashes. No retail bytes are copied into public tests or adapter code.
    with zipfile.ZipFile(args.private_input/"scripts.zip") as z:
        def entry(name):
            paths=[v for v in z.namelist() if v.replace("\\","/").rsplit("/",1)[-1]==name]
            assert len(paths)==1
            return z.read(paths[0])
        actor=entry("se_actor.script")
        marker=entry("_g.script")
    pins=[]
    for label,raw in (("actor_pin",actor),("marker_pin",marker)):
        pin=re.search(rf'{label}\{{(\d+),\{{\{{([^}}]+)\}}\}},UINT64_C\((0x[0-9a-f]+)\)\}}',checkpoint)
        assert pin
        sha=bytes(int(v,16) for v in pin.group(2).split(","))
        h=14695981039346656037
        for char in raw:h=((h^char)*1099511628211)&0xffffffffffffffff
        assert len(raw)==int(pin.group(1)) and hashlib.sha1(raw).digest()==sha and h==int(pin.group(3),16)
        pins.append(label)
    def uncomment(raw):
        return "\n".join(line.split("--",1)[0].strip() for line in raw.decode("cp1251").splitlines())
    src=uncomment(actor)
    shape=src[src.index("function se_actor:STATE_Write(packet)"):src.index("function se_actor:STATE_Read(packet, size)")]
    active=[l for l in shape.strip().splitlines() if l.strip()]
    assert active==["function se_actor:STATE_Write(packet)","cse_alife_creature_actor.STATE_Write(self, packet)",
        'set_save_marker(packet, "save", false, "se_actor")',"packet:w_bool(self.start_position_filled)",
        'set_save_marker(packet, "save", true, "se_actor")',"end"]
    global_src=uncomment(marker)
    marker_body=global_src[global_src.index("function set_save_marker(p, mode, check, prefix)"):global_src.index("function vec_to_str")]
    ordered(marker_body,'if check == true then','if mode == "save" then','local dif = p:w_tell() - save_markers[result]',
            'p:w_u16(dif)','return','if mode == "save" then','save_markers[result] = p:w_tell()')
    assert marker_body.count("p:w_u16(")==1
    print("PRIVATE_COP_ACTOR_TAIL_OK exact native base, one bool, one original marker count")
print("NATIVE_ARRIVAL_ACTOR_STATE_SOURCE_OK exact same packet native holder, original three-byte S_ACTOR tail, direct writer unchanged")
