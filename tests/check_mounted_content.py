#!/usr/bin/env python3
"""Read-only mounted CoP resource scope, exact local pinning and digest contract."""
from pathlib import Path
import hashlib
import struct
import sys
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
def read(path):return (r/path).read_text(encoding='utf-8-sig')
def stock(path):return (engine/'src'/path).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
# Actual engine enumeration traverses only the current registered VFS file
# table, with explicit winning descriptor and stock CRC of unpacked bytes.
fs=stock('xrCore/LocatorAPI.cpp')
ordered(fs,'const CLocatorAPI::file* CLocatorAPI::GetFileDesc','file_find_it(path)','return it != m_files.end() ? &*it : nullptr')
ordered(fs,'xr_vector<pstr>* CLocatorAPI::file_list_open(pcstr _path','check_pathes();','for (++I; I != m_files.end(); ++I)','const file& entry = *I','FS_ListFiles','FS_RootOnly','xr_strdup(entry_begin)')
ordered(fs,'CLocatorAPI::r_open_impl','check_for_file(path, _fname, fname, desc)','VFS_STANDARD_FILE == desc->vfs','file_from_cache','file_from_archive')
assert 'crc32(src->pointer(), src->length())' in stock('utils/xrCompress/xrCompress.cpp')
spawn=stock('xrGame/alife_spawn_registry.cpp')
ordered(spawn,'m_spawn_name = spawn_name','FS.exist(file_name, "$game_spawn$", m_spawn_name.c_str(), ".spawn")','load(*m_file)','chunk = file_stream.open_chunk(0)','m_header.load','m_chunk = file_stream.open_chunk(4)','xr_new<CGameGraph>(*m_chunk)','header().graph_guid() == ai().game_graph().header().guid()')
assert '"level.ai"' in stock('Common/LevelStructure.hpp')
assert '"$game_ai$"' in stock('xrGame/ef_pattern.cpp')
assert '"gamemtl.xr"' in stock('xrMaterialSystem/GameMtlLib.h')
core=read('core/include/oxrmp/mounted_content.hpp')
assert 'using checkpoint_digest::Digest' in core and 'using checkpoint_digest::Sha256' in core
ordered(core,'canonical_name(', 'raw.size()>max_name', 'part!="."&&part!=".."','if(c==\'\\\\\'||c==\'/\')','name.push_back(\'/\')','static_cast<unsigned char>(c)<32','name.push_back(c>=\'A\'&&c<=\'Z\'')
ordered(core,'manifest(std::vector<Entry> rows)','rows.size()>max_files','*name!=row.name','std::sort(rows.begin(),rows.end()','OXRMP-COP-MOUNTED-CONTENT-V1','put(hash,rows.size(),4)','row.name==previous','row.size>max_total-total','put(hash,row.name.size(),2)','hash.update(row.name.data(),row.name.size())','put(hash,row.size,8)','hash.update(row.bytes.data(),row.bytes.size())','hash.finish()')
# Independent Python oracle for the portable manifest fixture, not a C++ run.
rows=[('configs/system.ltx',b'[actor]\nhealth=1.0\n'),('scripts/bind_stalker.script',b'local fixture = true\r\n'),('level/zaton/level.ai',bytes(range(17))),('configs/empty.ltx',b'')]
wire=b'OXRMP-COP-MOUNTED-CONTENT-V1'+struct.pack('<I',len(rows))
for name,body in sorted(rows):
    name=name.encode('ascii')
    wire+=struct.pack('<H',len(name))+name+struct.pack('<Q',len(body))+hashlib.sha256(body).digest()
assert hashlib.sha256(wire).hexdigest() in read('tests/mounted_content.cpp')
native=read('adapters/openxray16/mounted_content_native.hpp')
ordered(native,'filesystem_ready()','flReady','flNeedRescan','flCacheFiles','flBuildCopy','bool resource(','fits_path(alias,raw)','FS.update_path','FS.GetFileDesc(path)','d->size_real>max_file','world_asset::cap','src.f->open(world_asset::file_path(d->name))','src.f->length()!=src.real','file->same_open_archive(a.hSrcFile)','ArchivePin{std::move(file),a.hSrcFile,a.size,a.path}', 'if(!it->second.matches(a))return false;', 'src.f=it->second.file', 'src.begin>src.f->length()||src.packed>src.f->length()-src.begin', 'packed_ok(src.real,src.packed)', 'if(!unpack_)unpack_=world_asset::decoder();','if(!unpack_)return false;', 'src.unpack=unpack_;')
ordered(native,'bool tree(','FS.file_list_open(alias,FS_ListFiles)','FS.file_list_open(alias,folder.c_str(),FS_ListFiles)','canonical_name(local)','resource(alias,folder+local,*key)')
ordered(native,'target_folder(std::string_view local_level)','remote_entry::component(local_level)','FS_ListFolders|FS_RootOnly','remote_entry::same_component(n,local_level)','if(folder)return {}')
ordered(native,'collect_world()','if(g_pGameLevel||!filesystem_ready()||!resource("$game_spawn$","all.spawn","spawn/all.spawn")','collect(std::string_view target','g_pGameLevel!=expected','target_folder(target)','get_spawn_name().c_str()','std::strcmp(spawn,"all")','campaign_world::capture()','resource("$game_spawn$","all.spawn"','resource("$game_data$","gamemtl.xr"','tree("$game_ai$"','tree("$game_config$"','tree("$game_scripts$"','tree("$game_levels$",*folder','rows[n-1].name==rows[n].name','configs/system.ltx','scripts/bind_stalker.script','scripts/xr_effects.script','"level.ai"')
# The owner thread may capture the WHOLE VFS while three guests continue
# to play. File handles are verified at the first and closing archive
# boundary per snapshot, not per archive leaf. Every winning descriptor
# still needs exact stock handle/path/size and its own extent and metadata.
archive_decl=stock('xrCore/LocatorAPI.h').split('struct archive\n',1)[1].split('archive() = default',1)[0]
for field in ('size_t size', 'shared_str path', 'void *hSrcFile', 'int hSrcFile'): assert field in archive_decl
assert 'return (p_ == rhs.p_);' in stock('xrCore/xrstring.h')  # exact interned shared_str identity
pin=native.split('struct ArchivePin',1)[1].split('bool tree(',1)[0]
ordered(pin,'decltype(CLocatorAPI::archive::hSrcFile) handle;', 'decltype(CLocatorAPI::archive::size) size;', 'shared_str path;',
        'handle==a.hSrcFile&&size==a.size&&path.equal(a.path)', 'bool pins_current()const', 'for(const auto& item:archives_)',
        'item.first>=FS.m_archives.size()', 'const auto& a=FS.m_archives[item.first]', '!pin.matches(a)||!pin.file->same_open_archive(a.hSrcFile)||!pin.file->stable()')
assert pin.count('same_open_archive(')==2
ordered(pin,'auto it=archives_.find(d->vfs)','if(it==archives_.end())','loose_+archives_.size()>=max_pins',
        'file->open(', 'file->same_open_archive(a.hSrcFile)', 'file->length()!=a.size','archives_.emplace', '!it->second.matches(a)')
ordered(native,'collect_world()', '!pins_current()', 'return std::move(snapshot_);','collect(std::string_view target', '!pins_current()', 'return std::move(snapshot_);',
        'return Collector{}.collect(', 'return Collector{}.collect(level,expected,true)','return Collector{}.collect_world()')
# Independent work-accounting / failure oracle. A census is reusable
# only within one invocation, even when the next map reuses all indices.
def simulated_census(indices, descriptors, finish, sizes, leaves):
    assert len(indices)==len(descriptors)==len(leaves)
    pins={};os_reads=0;decoded=0
    for i,desc,(offset,size,packed) in zip(indices,descriptors,leaves):
        if i not in pins:
            if desc!=sizes[i]:return None
            pins[i]=desc;os_reads+=1
        if desc!=pins[i] or offset>desc[1] or packed>desc[1]-offset:return None
        if packed!=size:decoded=1
    for i,desc in pins.items():
        if finish.get(i)!=desc:return None
        os_reads+=1
    return os_reads,decoded
mounts={n:(100+n,4096,"archive"+str(n)) for n in range(3)}
indices=[0,1,2]*2000;exact=[mounts[i] for i in indices];leaves=[(0,128,64)]*len(indices)
assert simulated_census(indices,exact,mounts,mounts,leaves)==(6,1)
for bad in ((500,4096,"archive0"),(100,4095,"archive0"),(100,4096,"remounted")):
    replaced=exact.copy();replaced[3]=bad
    assert simulated_census(indices,replaced,mounts,mounts,leaves) is None
    assert simulated_census(indices,exact,{**mounts,0:bad},mounts,leaves) is None
assert simulated_census(indices,exact,{0:mounts[0],1:mounts[1]},mounts,leaves) is None
assert simulated_census(indices,exact,mounts,mounts,leaves[:-1]+[(4080,128,64)]) is None
print('MOUNTED_ARCHIVE_CENSUS_SOURCE_OK 6000 interleaved rows, six stock handle comparisons across three pins in cost oracle; every extent, final handle set and decoder guard retained')
# Every effective VFS row is compared, but thousands of adjacent rows backed
# by the very same two open archive File objects need one final OS identity
# read per handle per run, not two OS queries for every contained resource.
comparison=native.split('inline bool same(const Snapshot& a,const Snapshot& b)',1)[1].split('inline std::optional<Witness>',1)[0]
ordered(comparison,'a.rows.size()!=b.rows.size()','for(std::size_t n=0;n<a.rows.size();++n)',
        'left.name!=right.name','!world_asset::same(left.source,right.source)',
        'const bool last_pair=','n+1==a.rows.size()',
        'a.rows[n+1].source.f.get()!=left.source.f.get()','b.rows[n+1].source.f.get()!=right.source.f.get()',
        'if(last_pair&&(!left.source.f->stable()||!right.source.f->stable()))return false;')
def checked_runs(left,right):
    assert len(left)==len(right)
    return [n for n in range(len(left)) if n+1==len(left) or
            left[n+1] is not left[n] or right[n+1] is not right[n]]
a,b,c,d=object(),object(),object(),object()
assert checked_runs([a]*2000,[b]*2000)==[1999]
assert checked_runs([a,a,c,c,c],[b,d,d,b,b])==[0,1,2,4]
assert checked_runs([],[])==[]
worker=native[native.index('inline std::optional<Witness> observe('):native.index('// Cold all.spawn only:')]
assert 'FS.' not in worker and 'g_pGameLevel' not in worker
ordered(worker,'src.f->stable()','src.real==src.packed','src.f->at(src.begin+off','hash.update(chunk.data(),n)','::crc32(chunk.data()','world_asset::parse(src.real','packed_ok(src.real,src.packed)','src.unpack(in.data()','hash.update(out.data(),out.size())','::crc32(out.data()','world_asset::parse(out.size()','hash.finish()','src.f->stable()','crc!=src.crc','snapshot.loaded','manifest(std::move(rows))','Witness{*world,*digest}')
ordered(native,'class WorldMatch final','const party_profile::World& world()','detail::capture_world()','class WorldAsync final','void cancel(std::uint64_t id)noexcept','active_=false;pin_={};','std::future_status::ready','std::async(std::launch::async','detail::observe(snapshot)','detail::capture_world()','detail::same(pin_,*actual)','WorldMatch(std::move(pin_),witness->world,thread_)')
ordered(native,'class Match final','const Witness& witness()','bool current(','detail::capture(source_.level,expected)','detail::same(source_,*actual)','class Async final','void cancel(std::uint64_t id)noexcept','active_=false;pin_={};expected_=nullptr;','detail::capture(level,expected)','std::async(std::launch::async','detail::observe(snapshot)','detail::capture(pin_.level,expected_)','detail::same(pin_,*actual)','Match(std::move(pin_),*witness,thread_)')
# Neither remote direction can substitute a GUID-only match, raw host
# filename, unbounded archive read, retail bytes, or legacy launch opt-in.
assert 'dropin_local::opt_in' not in native and 'FS.r_open' not in native and 'LoadArchive(' not in native
print('MOUNTED_COP_CONTENT_SOURCE_OK: independent cold spawn identity plus exact bounded effective script/config/AI/material/spawn/level digest, pinned source revalidation, Python manifest oracle')
