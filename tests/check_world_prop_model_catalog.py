#!/usr/bin/env python3
"""Source-only regression: actual optional stock prop roots and atomic local catalogue."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
def read(p):return (root/p).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        start=s.find(token,start)
        assert start>=0,token
        start+=len(token)
# The pinned native API distinguishes absent directory from a complete
# (possibly empty) list. Native root-only folders contain trailing separators;
# stock Register inserts ancestor directories even for archived files.
stock=(engine/'src/xrCore/LocatorAPI.cpp').read_text(encoding='utf-8-sig')
register=stock.split("const CLocatorAPI::file* CLocatorAPI::Register(")[1].split("void CLocatorAPI::")[0]
ordered(register,'m_files.insert(desc)','// Try to register folder(s)','_splitpath(temp, path, folder','if (!exist(path))','m_files.insert(desc)')
listing=stock.split("xr_vector<pstr>* CLocatorAPI::file_list_open(pcstr _path")[1].split("void CLocatorAPI::file_list_close")[0]
ordered(listing,"check_pathes()","m_files.find(desc)","return nullptr","xr_new<xr_vector<char*>>","FS_ListFolders","FS_RootOnly","strchr(entry_begin, _DELIMITER) != end_symbol","dest->push_back(xr_strdup(entry_begin))","return dest;")
catalog=read("core/include/oxrmp/world_prop_model_catalog.hpp")
wire=read("core/include/oxrmp/native_world_props.hpp")
assert 'model_roots{{"physics\\\\","dynamics\\\\","objects\\\\","props\\\\","equipments\\\\","artefacts\\\\"}}' in wire
ordered(catalog,'std::map<std::uint64_t,std::string> staged','scan_roots(','if(!roots_complete||rejected)return {}','for(std::size_t n=0;n<model_roots.size();++n)','if(!present[n])continue','scan_files(model_roots[n],remaining','if(!complete||rejected)return {}','files_.swap(staged);built_=true')
assert 'max_files=32768' in catalog and 'max_folders=32768' in catalog
assert 'if(!remaining){rejected=true;return false;}' in catalog
assert 'if(!ogf(leaf)' in catalog and 'model(std::string(model_roots[n])+std::string(leaf))' in catalog
assert 'if(!i.second&&i.first->second!=name)i.first->second.clear();' in catalog
assert 'now+std::chrono::seconds(2)' in catalog and 'now+std::chrono::seconds(10)' in catalog
assert 'if(now<retry_)return {}' in catalog
display=read("adapters/openxray16/native_world_props_display.hpp")
models=display.split('class Models final')[1].split('class Pool final')[0]
ordered(models,'if(!current()){clear();return {};}', 'catalog_.get(hash,now,',
        'FS.file_list_open("$game_meshes$","",FS_ListFolders|FS_RootOnly)','if(!folders)return false',
        'FS.file_list_close','folders->size()>LocalModelCatalog::max_folders','if(!folder||!offer(folder))return false','return current();',
        'FS.file_list_open("$game_meshes$",root,FS_ListFiles)','if(!files)return false',
        'FS.file_list_close','files->size()>remaining','if(!leaf||!offer(leaf))return false','return current();',
        'model_id(path)!=hash','!FS.exist(file,"$game_meshes$"','catalog_.withdraw(now)')
assert 'if(!files)continue' not in models and 'built_=true' not in models
assert 'FS.path_exist("$game_meshes$")' in models and 'CLocatorAPI::flNeedRescan' in models
pool=display.split('class Pool final')[1]
ordered(pool,'if(!Models::current()){clear();return;}','const auto path=models_.get(p.model)',
        'model_id(path)==p.model','FS.exist(file,"$game_meshes$"','Models::current()','std::make_unique<Mesh>')
assert 'native_rig::Override' in display and 'net_Register' not in display and 'net_Spawn' not in display
print("NATIVE_WORLD_PROP_MODEL_CATALOG_SOURCE_OK exact mounted optional root census, bounded atomic index, current exact resource recheck and retry")
