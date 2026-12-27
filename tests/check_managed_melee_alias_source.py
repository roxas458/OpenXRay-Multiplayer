#!/usr/bin/env python3
"""Source-only regression: exact original native mutant alias to private wound lane."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
def read(p):return (root/p).read_text()
def stock(p):return (engine/'src'/p).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    start=0
    for token in tokens:
        start=s.find(token,start)
        assert start>=0,token
        start+=len(token)
# Pinned native classes and stock alias categories are independently
# mapped by the contact proof; exact actual C++ type is still mandatory.
closed=read("adapters/openxray16/managed_melee_species_native.hpp")
for typ,kind in (("CAI_Boar","boar"),("CAI_Dog","blind_dog"),("CZombie","zombie"),
    ("CSnork","snork"),("CAI_PseudoDog","pseudodog"),("CFracture","fracture"),("CAI_Flesh","flesh"),("CTushkano","tushkano")):
    assert f'typeid(monster)==typeid({typ})&&host_contact_class(OXRMPHostContactKind::{kind}).matches(cls)' in closed,typ
    assert f'case Species::{kind}:return host_contact_class(OXRMPHostContactKind::{kind});' in closed,kind
proof=closed.split("inline std::uint64_t source_incarnation(")[1].split("inline bool engage(")[0]
ordered(proof,"const auto actual=ready(monster)","*actual!=expected","monster.H_Parent()","PPhysicsShell()",
        "scan.local_scan_complete","scan.epoch!=epoch","scan.level!=level","const auto birth=source.birth(monster,false)",
        "scan.agents.same_birth(monster.ID(),birth)","row->second.kind!=AgentKind::mutant","row->second.life!=AgentLife::alive",
        "row->second.level!=scan.level","row->second.story!=monster.story_id()","const auto* cse=dynamic_cast<const CSE_ALifeMonsterBase*",
        "cse->m_tClassID!=cls","cse->m_bALifeControl","cse->m_bOnline","cse->g_Alive()",
        "cls==pair.stock","source.owns(monster,false)","HostAgentSource::stock_entity","HostAgentSource::census_entity",
        "monster.character_physics_support()","support->movement()->PHCharacter()","body->PhysicsRefObject()!=&monster",
        "body->CastAICharacter()","body->b_exist","body->get_body()","body->dSpace()","body->IsFreezed()","body->RestrictionType()!=rtMonsterMedium",
        "body->GetSpatialData()","data.node_ptr","return row->second.id")
for forbidden in ("net_Register(","set_health(","GE_HIT","GE_DIE","HitEntity(","lua_game_object(","CSE_ALifeMonsterBase*>(const_cast"):
    assert forbidden not in proof,forbidden
ai=read("adapters/openxray16/managed_ai_attention_native.hpp")
threat=ai.split("select_monster_threat(CBaseMonster& monster)")[1].split("bool monster_threat(")[0]
ordered(threat,"const auto species=managed_melee_species_native::ready(monster)","monster_incarnation(monster,*species,*source)","select_sensory_candidate(",
        "exact_frame_body(","monster.EnemyMan.is_enemy(&guest)","direct_guest_view(","managed_melee_species_native::engage(",
        "with_managed_melee_member(target->lease","registry.managed_melee_role(guest,pose,solved.step,role)","const MeleeKey key{frame.epoch,pose.birth,incarnation,role",
        "monster_incarnation(monster,*species,*final_source)!=incarnation","return target")
marker=ai.split("bool stock_melee_marker(")[1]
ordered(marker,"intent.same(monster.OXRMP_MeleeIntent())","*species!=intent.key.species","select_monster_threat(monster)","current.melee.same(intent.key)",
        "with_managed_melee_member(target->lease","exact_frame_body(","managed_melee_role(","monster_incarnation(monster,key.species)!=key.incarnation",
        "delta.magnitude()>params.dist","is_angle_between(","rig->LL_GetBoneRoot()","record_managed_melee(")
registry=read("adapters/openxray16/managed_projectile_registry.inc")
queue=registry.split("bool queue_managed_melee(")[1]
ordered(queue,"melee_owner(target,pose,step)","key.role!=r->managed->exact.managed->role","Level().Objects.net_Find(key.npc)!=&source_object",
        "dynamic_cast<CBaseMonster*>","&source->host!=&server_","managed_melee_species_native::source_incarnation(",
        "!=key.incarnation","managed_melee_species_native::engage(","mutant->EnemyMan.get_enemy()",
        "mutant->EnemyMan.is_enemy(&target)","mutant->OXRMP_MeleeIntent().same(intent)","bone!=rig->LL_GetBoneRoot()","r->managed->melee.push(hit,step)")
# Existing unrelated stock firearm and generic direct source lanes are not
# widened just because a script alias may use the isolated melee marker.
assert "managed_npc_fire_stock::weapon_source(npc,*weapon,*source)" in ai and "managed_npc_fire_stock::receiver_weapon_source(*npc,*weapon,*source)" in registry.split("bool queue_managed_melee(")[0]
assert "source.owns(obj,stalker)" in ai
assert "source->owns(monster,false)" not in threat
print("MANAGED_NATIVE_MELEE_ALIAS_SOURCE_OK canonical exact stock class/body/source on actual native marker, existing private wound/role fences and ordinary stock lanes preserved")
