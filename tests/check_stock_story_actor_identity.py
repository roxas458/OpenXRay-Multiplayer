"""Retail actor0 factory identity, exact registered wrapper and stock scope audit."""
import argparse
import hashlib
from pathlib import Path
import re
import sys
import zipfile

root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser();parser.add_argument('engine',type=Path);parser.add_argument('--scripts',type=Path);parser.add_argument('--configs',type=Path)
args=parser.parse_args();a=root/'adapters/openxray16'
header=(a/'stock_story_actor_identity.hpp').read_text();checkpoint=(a/'checkpoint_runtime.inc').read_text();route=(a/'private_route_native.inc').read_text()
sys.path.insert(0,str(root/'tools'))
from patch_cop_factory_pair import edits
engine=args.engine/'src';base=engine/'xrServerEntities';overlay=edits(args.engine,{})

def ordered(text,*parts):
    n=0
    for p in parts:n=text.index(p,n)+len(p)

assert 'OXRMP_RETAIL_ACTOR_WRAPPER_WITNESS_PRESENT' in overlay[base/'xrServer_Objects_ALife_Monsters.h'].decode('utf-8-sig')
script=overlay[base/'xrServer_Objects_ALife_Monsters_script3.cpp'].decode('utf-8-sig')
ordered(script,'#include <typeinfo>','bool OXRMP_RetailActorScriptWrapper(const CSE_ALifeCreatureActor& entity) noexcept','typeid(entity)==typeid(CWrapperAbstractCreature<CSE_ALifeCreatureActor>)','void CSE_ALifeCreatureActor::script_register','luabind_class_creature3(CSE_ALifeCreatureActor, "cse_alife_creature_actor"')
macros=(base/'xrServer_script_macroses.h').read_text()
assert 'DEFINE_LUABIND_CLASS_WRAPPER_3(a, CWrapperAbstractCreature<a>, b, c, d, e)' in macros
assert 'class_<CActor, CGameObject>("CActor")' in (engine/'xrGame/actor_script.cpp').read_text()
assert 'object->GetClassId() = clsid;' in (engine/'xrGame/xrGame.cpp').read_text()
assert 'CLASS_ID CLS_ID;' in (engine/'xrEngine/EngineAPI.h').read_text() and 'virtual CLASS_ID& GetClassId() override' in (engine/'xrEngine/EngineAPI.h').read_text()
assert 'CLSID_OBJECT_ACTOR               = xray::make_clsid("O_ACTOR ")' in (base/'clsid_game.h').read_text()
ordered(header,'retail_clsid=xray::make_clsid("S_ACTOR ")','OXRMP_SCRIPT_PAIR_WITNESS_PRESENT','OXRMP_RETAIL_ACTOR_WRAPPER_WITNESS_PRESENT','OXRMP_MatchesScriptPair(retail_clsid,"CActor","se_actor.se_actor","script_actor")','class_supported(const CInifile& settings)','settings.r_clsid("actor","class")','cls==CLSID_OBJECT_ACTOR','cls==retail_clsid','exact(const CActor& local,const CSE_ALifeCreatureActor& story)','local.ID()!=0','story.ID!=0','typeid(local)!=typeid(CActor)','local.CLS_ID!=story.m_tClassID','story.m_tClassID==CLSID_OBJECT_ACTOR','typeid(story)==typeid(CSE_ALifeCreatureActor)','story.m_tClassID!=retail_clsid','class_supported(*pSettings)','pSettings->r_clsid("actor","class")!=retail_clsid','OXRMP_RetailActorScriptWrapper(story)','local.cNameSect()','story.s_name.c_str()','actual_section.c_str())=="actor"','server_section)=="actor"')
assert 'GetClassId()' not in header and 'const_cast' not in header
assert '#include "stock_story_actor_identity.hpp"' in checkpoint
for path in (checkpoint,route):
    ordered(path,'!stock_story_actor_identity::exact(*g_actor,*story)','local->flags.bLocal','local->flags.bConnected','story->owner','sim.objects().object(')
    assert 'typeid(*story)!=typeid(CSE_ALifeCreatureActor)' not in path
print('STOCK_RETAIL_HOST_ACTOR_IDENTITY_SOURCE_OK exact original S_ACTOR registered class and native wrapper, direct O_ACTOR unchanged, caller registry proof retained')

if args.scripts or args.configs:
    assert args.scripts and args.configs
    with zipfile.ZipFile(args.scripts) as z:factory=z.read('scripts/class_registrator.script');actor=z.read('scripts/se_actor.script')
    with zipfile.ZipFile(args.configs) as z:config=z.read('configs/creatures/actor.ltx')
    for blob,size,sha in [(factory,11286,'caea4ba1cd80aff510a69a2036c4c63ac5419ae1'),(actor,5513,'01777dd77ae853c6374c75a0e2bfb1589636d6ca'),(config,17861,'94ac7e877f5b09ed58ba93533014b482458464cf')]:
        assert len(blob)==size and hashlib.sha1(blob).hexdigest()==sha
    line=factory.decode('cp1251').splitlines()[22];assert all(x in line for x in ('"CActor"','"se_actor.se_actor"','"S_ACTOR"','"script_actor"'))
    assert re.search(r'^class\s+"se_actor"\s*\(cse_alife_creature_actor\)',actor.decode('cp1251'),re.M)
    block=config.decode('cp1251').split('[actor]',1)[1].split('\n[',1)[0]
    assert re.search(r'^\s*class\s*=\s*S_ACTOR\s*\r?$',block,re.M)
    print('PRIVATE_COP_RETAIL_HOST_ORACLE_OK original actor config S_ACTOR, exact class_registrator script pair and se_actor stock wrapper')
