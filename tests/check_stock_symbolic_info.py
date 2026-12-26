#!/usr/bin/env python3
"""Read-only proof of installed CoP's real unindexed symbolic info semantics."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(text,*need):
    offset=0
    for item in need:offset=text.index(item,offset)+len(item)
stock=(e/'src/xrGame/InfoPortion.cpp').read_text()
ordered(stock,'const ITEM_DATA* item_data = GetById(m_InfoId, true);','if (item_data == nullptr)','if (ShadowOfChernobylMode || ClearSkyMode)','return;','CUIXml* pXML = item_data->_xml')
shared=(e/'src/xrServerEntities/shared_data.h').read_text()
ordered(shared,'_data = xr_new<SHARED_TYPE>()','void load_shared(KEY_TYPE key, LPCSTR section)','_sd = pSharedObj->get_shared(key)','if (!get_sd()->IsLoaded())','load_shared(section)','get_sd()->SetLoad()')
inventory=(e/'src/xrGame/inventory_owner_info.cpp').read_text()
ordered(inventory,'bool CInventoryOwner::OnReceiveInfo','known_info.emplace_back(info_id, Level().GetGameTime())','info_portion.Load(info_id)','info_portion.RunScriptActions','info_portion.DisableInfos()')
index=(e/'src/xrServerEntities/xml_str_id_loader.h').read_text()
assert 'm_pItemDataVector->end() == it' in index or 'it == m_pItemDataVector->end()' in index
assert 'return nullptr;' in index
task=(e/'src/xrGame/GameTask.cpp').read_text()
assert 'objective.m_completeInfos[j] = gameTaskXml.Read(l_root, "infoportion_complete", j, nullptr);' in task
assert 'objective.m_failInfos[j] = gameTaskXml.Read(l_root, "infoportion_fail", j, nullptr);' in task
predicate=task[task.index('bool SGameTaskObjective::CheckInfo('):task.index('bool SGameTaskObjective::CheckFunctions(')]
assert 'Actor()->HasInfo(*it)' in predicate and 'CInfoPortion' not in predicate

patch=read('tools/patch_typed_stock_metadata.py')
assert 'OXRMP_IndexIdentity() noexcept { return m_pItemDataVector; }' in patch
metadata=read('adapters/openxray16/typed_stock_metadata.hpp')
lookup=metadata[metadata.index('template<class Catalogue>'):metadata.index('inline bool loaded_unlocks(')]
ordered(lookup,'OXRMP_IndexIdentity()','OXRMP_IndexCount()','GetByIndex','if(one)return {}','GetById(flag.c_str(),true)!=one','OXRMP_IndexIdentity()!=identity')
data=metadata[metadata.index('inline std::optional<StoryInfo> symbolic_info('):metadata.index('inline std::optional<TaskIcon> task_icon(')]
assert 'catalogue.row' in data and 'info(portion)' in data and 'portion.DialogNames().empty()' in data
native=read('adapters/openxray16/typed_stock_native.inc')
source=native[native.index('bool symbolic_info_mode('):native.index('std::optional<StoryInfo> current_story_info(')]
assert 'CallOfPripyatMode&&!ShadowOfChernobylMode&&!ClearSkyMode' in source
ordered(source,'metadata::info_catalogue<CInfoPortion>(flag)','!catalogue->row','symbolic_info_mode()','portion.Load(flag.c_str())','metadata::symbolic_info')
derive=native[native.index('std::optional<Definition> derive_info('):native.index('std::optional<Definition> derive(')]
ordered(derive,'metadata::info_catalogue<CInfoPortion>(info_id)','story.HasInfo(info_id.c_str())','else{','symbolic_info_mode()','portion.Load(info_id.c_str())','metadata::symbolic_info','metadata::info(portion)','metadata::dormant_info(*t,known)','if(!grant&&!root)','d.story_info=*info','task_info_reference(tx->complete_info)','d.symbolic_effect=symbolic','compatible(d,view)')
assert 'task_info_reference(flag)' in derive
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'d.symbolic_effect&&!(current_story_source(d.give_info)==d.symbolic_effect)','story->TransferInfo(d.give_info.c_str(),true)','terminal_info_readback','UpdateState()!=terminal','SetTaskState','gate().finish')
assert execute.count('current_story_source(d.give_info)==d.symbolic_effect')>=2
model=read('adapters/openxray16/typed_stock_quest.hpp')
assert 'bool symbolic()const noexcept' in model and 'd.symbolic_effect' in model
assert 'd.kind==Kind::grant' in model[model.index('if(d.symbolic_effect'):model.index('if(story){')]
fixture=read('tests/native_typed_stock_metadata.cpp')
assert 'struct SymbolicCatalogue' in fixture and 'm::symbolic_info' in fixture
assert 'symbolic_finish' in read('tests/typed_stock_quest.cpp')
print('STOCK_SYMBOLIC_INFO_SOURCE_OK exact CoP installed absent lookup + actual empty loaded native data, original XML and task reference only, no script or synthetic grant')
