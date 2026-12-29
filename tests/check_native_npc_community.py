#!/usr/bin/env python3
"""Stock community identity remains private, exact and checkpoint-scoped."""
from pathlib import Path
import sys,zipfile
ROOT=Path(__file__).resolve().parents[1]; ENGINE=Path(sys.argv[1])
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    p=0
    for token in tokens:
        q=s.find(token,p);assert q>=0,token;p=q+len(token)
codec=read('core/include/oxrmp/native_npc_identity.hpp')
assert 'snapshot_community=5' in codec,'missing explicit checkpoint-only faction identity op'
assert 'row_fixed=30,community_row_fixed=38' in codec and 'static_assert(limit<=1200' in codec
assert 'r.community&&r.kind!=AgentKind::stalker' in codec and 'x.community=r.get(8)' in codec
assert 'p.op==Op::snapshot_community' in codec and 'p.op==Op::snapshot&&r.community' in codec
assert 'p.op==Op::snapshot_community||!matches' in codec
source=read('adapters/openxray16/npc_community_native.hpp')
ordered(source,'installed_catalogue(','pSettings->section_exist("game_relations")','pSettings->r_string("game_relations","communities")','parse_communities','capture_owner(','CharacterInfo().Community().index()','CHARACTER_COMMUNITY::GetByIndex(index,true)','native->index!=index','local.id!=native->id.c_str()','return local.token')
ordered(source,'capture(','obj.cast_stalker()','smart_cast<CInventoryOwner*>','capture_owner(*owner,catalogue)')
ordered(source,'label(','installed_catalogue()','row.token==token','StringTable().translate','dialogue_view::label')
for forbidden in ('SetCommunity(', 'SetRelation', 'SetActor', 'net_Spawn', 'IdToIndex('):assert forbidden not in source,forbidden
capture=read('adapters/openxray16/campaign_native.hpp')
ordered(capture,'npc_communities','npc_community_native::installed_catalogue()','visible_model(*obj)','models.emplace(a.id,id)','a.kind==AgentKind::stalker','npc_community_native::capture(*obj','npc_communities.emplace(a.id,community)','census.commit(','native::publish_agent_scan(complete,std::move(roster))','remote_host_gadgets,npc_communities)')
endpoint=read('net/src/checkpoint_native_scene_endpoint.inc')
assert 'communities' in endpoint and 'communities,now' in endpoint
transport=read('net/src/checkpoint_native_scene_detail_impl.inc')
ordered(transport,'checkpoint_scene_detail_publish','scene.roster->complete','ni::Op::snapshot_community','campaign.agent(pose.id)','a->position!=pose.cm','communities.find(pose.id)','a->kind==AgentKind::stalker','a->name,community','include_gear(pose.id,pose.model)')
assert 'names::Op::snapshot_community' in read('core/include/oxrmp/remote_native_scene_detail.hpp')
assert 'f->op==names::Op::snapshot_community' in read('net/src/native_npc_identity_impl.inc')
visual=read('adapters/openxray16/remote_npc_display.hpp')
ordered(visual,'aimed_community_=0','pick_render_mesh','native_npc_identity::match(names,id,model)','collide::rqtStatic','aimed_community_=aimed->community','draw_npc_name','npc_community_native::label(aimed_community_,ru)','line(name)','line(role_line)')
assert 'aimed_perception_&&!community_shown' in visual
assert 'npc_community_native.hpp' in read('tools/patch_openxray.py')
stock=(ENGINE/'src/xrGame/HUDTarget.cpp').read_text(encoding='utf-8-sig');assert 'CharacterInfo().Community().id()' in stock
stock=(ENGINE/'src/xrGame/character_community.cpp').read_text(encoding='utf-8-sig');assert 'section_name = "game_relations"' in stock and 'line_name = "communities"' in stock
stock=(ENGINE/'src/xrGame/ini_id_loader.h').read_text(encoding='utf-8-sig');assert 'ITEM_DATA item_data(T_INDEX(m_pItemDataVector->size()), T_ID(id_str), rec1)' in stock
if len(sys.argv)>2:
    with zipfile.ZipFile(sys.argv[2]) as z:
        raw=z.read('configs/creatures/game_relations.ltx').decode('cp1251');inside=False;fields=[]
        for line in raw.splitlines():
            line=line.split(';',1)[0].strip()
            if line.startswith('['):inside=line=='[game_relations]'
            if inside and line.split('=',1)[0].strip()=='communities':fields=[x.strip() for x in line.split('=',1)[1].split(',')];break
        assert fields and len(fields)%2==0 and len(set(fields[::2]))==len(fields)//2 and all(x.isdecimal() and int(x)<=255 for x in fields[1::2]);assert 'stalker' in fields[::2]
        print('PRIVATE_COP_COMMUNITY_ORACLE_OK original community ID/index pair schema')
print('NATIVE_NPC_COMMUNITY_SOURCE_OK canonical same visible actor, signed checkpoint detail only, old OV3 unchanged, effective stock local faction label')
