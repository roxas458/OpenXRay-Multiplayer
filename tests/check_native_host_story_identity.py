#!/usr/bin/env python3
"""Pinned native host story identity/census proof; read-only, no compiler."""
from pathlib import Path
import subprocess,sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
assert subprocess.check_output(['git','-C',str(e),'rev-parse','HEAD'],text=True).strip()=='e973013044fd9afcfa4eb214a811988d14b71a0d'
stock=e/'src/xrGame'
source=(r/'adapters/openxray16/host_agent_source.hpp').read_text()
assert 'ai().alife().initialized()' in source and 'sim.objects().object(obj.ID(),true)' in source
assert 'npc->m_story_id==INVALID_STORY_ID||sim.story_objects().object(npc->m_story_id,true)==npc' in source
assert 'const CALifeStoryRegistry& story_objects() const;' in (stock/'alife_simulator_base.h').read_text()
registry=(stock/'alife_story_registry.cpp').read_text();assert 'Specified story object is already in the Story registry!' in registry
assert 'm_objects.insert(std::make_pair(id, object));' in registry
inline=(stock/'alife_story_registry_inline.h').read_text();assert 'CALifeStoryRegistry::object(ALife::_STORY_ID id, bool no_assert) const' in inline and 'return (*I).second;' in inline
census=(r/'adapters/openxray16/campaign_view.hpp').read_text()
assert 'sample.story!=UINT32_MAX&&!story_ids_.insert(sample.story).second' in census
assert census.index('!story_ids_.insert(sample.story).second')<census.index('if(!full||!valid_)return false;')<census.index('owner=std::move(next);')
scan=(r/'adapters/openxray16/campaign_native.hpp').read_text()
assert 'source->birth(*obj,a.kind==AgentKind::stalker)' in scan and '!admitted.emplace(local,*birth).second' in scan
assert 'complete=complete&&source&&source->reverse_matches(admitted)' in scan and 'complete=census.commit(complete,s.agents,submit,publish)' in scan
assert scan.index('source->reverse_matches(admitted)')<scan.index('complete=census.commit(')<scan.index('s.local_scan_complete=complete')
assert 's.enabled=native::shared_campaign()||s.panel_enabled||native::talk_enabled()' in scan and 'if(!s.enabled&&!native::shared_campaign()) return;' in scan
assert 'it->second.life=AgentLife::retired; it->second.health=0;state().local_scan_complete=false;' in scan
# Bidirectional source: real admitted scene birth, actual original factory
# server entity, global ALife object registry (not only graph-level objects).
factory=(e/'src/xrServerEntities/object_factory_register.cpp').read_text()
for client,cls in (
        ('CAI_Flesh','CLSID_AI_FLESH'),('CChimera','CLSID_AI_CHIMERA'),('CAI_Dog','CLSID_AI_DOG_RED'),
        ('CAI_Bloodsucker','CLSID_AI_BLOODSUCKER'),('CAI_Boar','CLSID_AI_BOAR'),('CAI_PseudoDog','CLSID_AI_DOG_BLACK'),
        ('CPsyDog','CLSID_AI_DOG_PSY'),('CBurer','CLSID_AI_BURER'),('CPseudoGigant','CLSID_AI_GIANT'),
        ('CController','CLSID_AI_CONTROLLER'),('CPoltergeist','CLSID_AI_POLTERGEIST'),('CZombie','CLSID_AI_ZOMBIE'),
        ('CFracture','CLSID_AI_FRACTURE'),('CSnork','CLSID_AI_SNORK'),('CCat','CLSID_AI_CAT'),('CTushkano','CLSID_AI_TUSHKANO')):
    assert 'ADD('+client+', CSE_ALifeMonsterBase, '+cls in factory and 'case '+cls+':' in source
assert 'ADD(CAI_Stalker, CSE_ALifeHumanStalker, CLSID_AI_STALKER' in factory and 'case CLSID_AI_STALKER:' in source
assert 'ADD(CPsyDogPhantom, CSE_ALifePsyDogPhantom, CLSID_AI_DOG_PSY_PHANTOM' in factory and 'case CLSID_AI_DOG_PSY_PHANTOM:' in source
for bad in ('CLSID_AI_TRADER','CLSID_AI_CROW','CLSID_AI_RAT','CLSID_AI_FLESH_GROUP','CLSID_AI_PHANTOM'):
    assert 'case '+bad+':' not in source
assert 'typeid(row)==typeid(CSE_ALifeHumanStalker)' in source and 'typeid(row)==typeid(CSE_ALifePsyDogPhantom)' in source
assert 'typeid(row)==typeid(CSE_ALifeMonsterBase)' in source and 'npc->m_tClassID!=obj.GetClassId()' in source
# CoP's pinned factory exports actual Luabind native-derived server classes,
# and the stock spawner itself recognizes these script factory IDs. Use those
# aliases for read-only census only (not active gameplay/mutation).
spawner=(e/'src/xrServerEntities/object_factory_spawner.h').read_text()
alias_source=source.split('static std::optional<AgentKind> census_kind',1)[1].split('static bool stock_entity',1)[0]
for alias in ('AI_STL_S','SM_BLOOD','SM_BOARW','SM_DOG_S','SM_FLESH','SM_P_DOG','SM_BURER',
              'SM_CAT_S','SM_CHIMS','SM_CONTR','SM_IZLOM','SM_POLTR','SM_GIANT','SM_ZOMBI','SM_SNORK',
              'SM_TUSHK','SM_DOG_P','SM_DOG_F'):
    assert f'case make_clsid("{alias}"):' in spawner and f'case xray::make_clsid("{alias}"):' in alias_source,alias
for excluded in ('SM_RAT  ','AI_TRD_S'):
    assert f'case xray::make_clsid("{excluded}"):' not in alias_source
assert 'dynamic_cast<const CSE_ALifeHumanStalker*>(&row)!=nullptr' in alias_source
assert 'dynamic_cast<const CSE_ALifeMonsterBase*>(&row)!=nullptr' in alias_source
# A retail phantom's actual Lua server constructor is se_monster, a
# normal CSE_ALifeMonsterBase. Built-in CPsyDogPhantom still has its exact
# dedicated CSE; a single valid retail phantom must not poison the roster.
assert 'row.m_tClassID==CLSID_AI_DOG_PSY_PHANTOM' in alias_source
assert 'dynamic_cast<const CSE_ALifePsyDogPhantom*>(&row)!=nullptr' in alias_source
assert 'if(row.m_tClassID==xray::make_clsid("SM_DOG_F"))return retail_phantom_entity(row);' in alias_source
retail=source.split('static bool retail_phantom_entity(',1)[1].split('static std::optional<AgentKind> census_kind(',1)[0]
for phrase in ('dynamic_cast<const CSE_ALifeMonsterBase*>(&row)',
               'dynamic_cast<const CSE_ALifePsyDogPhantom*>(&row)',
               'pSettings->r_clsid(section,"class")==row.m_tClassID',
               'g_object_factory->OXRMP_MatchesScriptPair(row.m_tClassID,"CPsyDogPhantom","se_monster.se_monster","psy_dog_phantom_s")'):
    assert phrase in retail,phrase
assert 'read_only_census&&obj.GetClassId()==xray::make_clsid("SM_DOG_F")&&typeid(obj)!=typeid(CPsyDogPhantom)' in source
phantom=(stock/'ai/monsters/pseudodog/psy_dog.cpp').read_text()
assert 'CSE_ALifeMonsterBase* se_monster = smart_cast<CSE_ALifeMonsterBase*>(dc)' in phantom and 'm_parent_id = se_monster->m_spec_object_id' in phantom

assert 'return owns_checked(obj,stalker,false);' in source and '!owns_checked(obj,stalker,true)' in source
assert 'read_only_census?census_entity(*npc,kind):stock_entity(*npc,kind)' in source
assert 'const auto kind=census_kind(entity->m_tClassID);' in source and '!census_kind(row->m_tClassID)' in source
script=(e/'src/xrServerEntities/xrServer_Objects_ALife_Monsters_script2.cpp').read_text()
assert 'luabind_class_monster2(CSE_ALifeMonsterBase,' in script and 'luabind_class_monster2(CSE_ALifeHumanStalker,' in script
macro=(e/'src/xrServerEntities/xrServer_script_macroses.h').read_text()
assert 'DEFINE_LUABIND_CLASS_WRAPPER_2(a, CWrapperAbstractMonster<a>, b, c, d)' in macro
assert 'object = m_server_creator(section);' in (e/'src/xrServerEntities/object_item_script.cpp').read_text()

assert 'obj.Local()' in source and 'obj.is_spawned()' in source and 'obj.spawn_time()' in source
assert 'bool(living->g_Alive())!=npc->g_Alive()' in source and 'npc->get_killer_id()!=UINT16_MAX' in source
assert 'Level().IsServer()||!psNET_direct_connect||!IsGameTypeSingle()' in source
# The pinned server stores unique keys in one of two map implementations;
# direct exact comparison with the admitted map plus cardinality is therefore
# equivalent to rebuilding a second tree of identical NativeBirth rows.
server=(stock/'xrServer.h').read_text()
assert 'using xrS_entities = xr_unordered_map<u16, CSE_Abstract*>;' in server
assert 'using xrS_entities = xr_map<u16, CSE_Abstract*>;' in server
assert 'for(const auto& [id,entity]:host.entities)' in source and 'const auto expected=admitted.find(id);' in source
assert 'expected==admitted.end()||!(expected->second==*witness)' in source and '++actual_count;' in source
assert 'if(actual_count!=admitted.size())return false;' in source
assert 'for(const auto& [id,row]:sim.objects().objects())' in source and 'dynamic_cast<const CSE_ALifeDynamicObject*>(it->second)!=row' in source
assert '!admitted.count(id)' in source and 'std::map<std::uint16_t,campaign_view::NativeBirth> actual;' not in source
group=(stock/'alife_online_offline_group.cpp').read_text()
assert 'alife().graph().level().remove(object)' in group and 'alife().add_online((*I).second, false)' in group
assert 'object->m_bOnline = true;' in (stock/'alife_switch_manager.cpp').read_text()
assert 'm_spawn_time = Device.dwFrame;' in (stock/'GameObject.cpp').read_text()
assert 'VERIFY(m_spawned);' in (stock/'GameObject.h').read_text()
assert 'm_game_death_time =' in (e/'src/xrServerEntities/xrServer_Objects_ALife_Monsters.cpp').read_text()
assert 'struct NativeBirth' in census and 'owner.same_birth(id,r.birth)' in census and 'next.assign(id,r.sample,stage,r.birth)' in census
assert 'births.erase(local)' in census
# True stock visibility is a separate render projection, not life or receipt.
blood=(stock/'ai/monsters/bloodsucker/bloodsucker.cpp').read_text()
assert 'void CAI_Bloodsucker::renderable_Render' in blood and 'if (m_visibility_state != no_visibility)' in blood
assert 'setVisible(FALSE);' in (stock/'ai/monsters/pseudodog/psy_dog.cpp').read_text()
assert 'setVisible(false);' in (stock/'ai/monsters/poltergeist/poltergeist.cpp').read_text()
patcher=(r/'tools/patch_openxray.py').read_text()
assert 'friend struct oxrmp::campaign_native::HostAgentSource;' in patcher
assert 'OXRMP_StockModelVisible() const noexcept { return m_visibility_state != no_visibility; }' in patcher
assert 'if (OXRMP_StockModelVisible())' in patcher
assert '!obj.getVisible()||!obj.Visual()' in scan and 'blood->OXRMP_StockModelVisible()' in scan
assert 'if(shared)roster.emplace_back(a.id,a.life)' in scan and '&&visible_model(*obj)' in scan
perception=(r/'adapters/openxray16/native_npc_perception_capture.hpp').read_text()
assert 'scan.agents.same_birth(id,birth)' in perception and 'model&&campaign_native::visible_model(*obj)' in perception
runtime=(r/'adapters/openxray16/runtime_impl.hpp').read_text()
assert 'census.local_scan_complete=false' in runtime and 'census.next=failed+std::chrono::milliseconds(250)' in runtime
assert 'native::publish_agent_scan(false,{});native::publish_checkpoint_native_scene(false,{},{});native::publish_npc_models({});' in runtime
print('canonical bidirectional stock scene/server/ALife census, actual birth/life and visibility, no partial false completion')

# Optional owner-provided original retail resources inspected in place.
# Only hashes and the exact constructor pair/class identities are retained.
if len(sys.argv)>2:
    import zipfile,hashlib,re
    assert len(sys.argv)==6 and sys.argv[2]=='--scripts' and sys.argv[4]=='--configs'
    with zipfile.ZipFile(sys.argv[3]) as archive:
        raw=archive.read('scripts/class_registrator.script')
        assert hashlib.sha256(raw).hexdigest()=='e82535d4046f9264e82d7e8b54c92ba9b0eb6c4027fda96151e2ccfae128f1d3'
        assert re.search(r'cs_register\s*\(object_factory,\s*"CPsyDogPhantom",\s*"se_monster\.se_monster",\s*"SM_DOG_F",\s*"psy_dog_phantom_s"\)',raw.decode('cp1251'))
        raw=archive.read('scripts/se_monster.script')
        assert hashlib.sha256(raw).hexdigest()=='6ee5e43fd3a80671f47583f8258e21125c4f56f553e57e6de4a3d818b77dcbfe'
        assert 'class "se_monster" (cse_alife_monster_base)' in raw.decode('cp1251')
    with zipfile.ZipFile(sys.argv[5]) as archive:
        raw=archive.read('configs/creatures/m_pseudodog.ltx')
        assert hashlib.sha256(raw).hexdigest()=='9437d2a4c462e72eef5542eada4d98bceab19c4fc51d56e1bd56cadbf059f51b'
        row=raw.decode('cp1251').split('[psy_dog_phantom]',1)[1].split('[',1)[0]
        assert re.search(r'^class\s*=\s*SM_DOG_F\s*$',row,re.MULTILINE)
    print("PINNED_RETAIL_PSY_PHANTOM_CENSUS_SOURCE_OK actual original CoP class registration and server base type")
