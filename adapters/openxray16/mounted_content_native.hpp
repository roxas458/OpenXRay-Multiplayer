#pragma once
#include "oxrmp/mounted_content.hpp"
#include "world_asset_native.hpp"
#include "remote_worker_drain.hpp"
#include "campaign_world.hpp"
#include "remote_level_entry.hpp"
#include "xrEngine/IGame_Level.h"
#include <cstring>
#include <future>
#include <limits>
#include <map>
#include <memory>
#include <thread>

namespace oxrmp::mounted_content {
// No raw asset is sent or retained as a transferable payload. This local
// worker hashes only fixed effective VFS roots, using independent, pinned
// read-only file handles and exact archive decoding from the existing
// world-asset witness. No FS calls, Lua, map load or archive mount on worker.
namespace detail {
struct Resource {std::string name;world_asset::Source source;};
struct Snapshot {
    std::string level;
    std::optional<party_profile::World> loaded; // only actual local host
    std::vector<Resource> rows;
};
inline bool filesystem_ready()noexcept{
    return CallOfPripyatMode&&FS.m_Flags.test(CLocatorAPI::flReady)&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan)&&
        !FS.m_Flags.test(CLocatorAPI::flCacheFiles)&&!FS.m_Flags.test(CLocatorAPI::flBuildCopy);
}
inline bool fits_path(const char* alias,std::string_view leaf){
    if(!FS.path_exist(alias))return false;
    const auto* path=FS.get_path(alias);const auto* base=path?path->m_Path:nullptr;
    return base&&std::strlen(base)<sizeof(string_path)&&leaf.size()<sizeof(string_path)-std::strlen(base);
}
inline bool packed_ok(std::uint64_t real,std::uint64_t packed)noexcept{
    return packed&&packed<real&&packed<=32ull*1024*1024&&real<=64ull*1024*1024&&real<=packed*256ull;
}
class Collector {
    // A Collector lives for ONE owner-thread enumeration. Keep the actual
    // engine handle and interned stock path by value (never a reference
    // into the resizable archive vector). All leaves still resolve their
    // own winning descriptor and bounds; only OS identity probes are shared.
    struct ArchivePin {
        std::shared_ptr<world_asset::File> file;
        decltype(CLocatorAPI::archive::hSrcFile) handle;
        decltype(CLocatorAPI::archive::size) size;
        shared_str path;
        bool matches(const CLocatorAPI::archive& a)const noexcept{
            return handle==a.hSrcFile&&size==a.size&&path.equal(a.path);
        }
    };
    std::map<std::size_t,ArchivePin> archives_;
    bool pins_current()const{
        for(const auto& item:archives_){
            if(item.first>=FS.m_archives.size())return false;
            const auto& a=FS.m_archives[item.first];const auto& pin=item.second;
            if(!pin.matches(a)||!pin.file->same_open_archive(a.hSrcFile)||!pin.file->stable())return false;
        }
        return true;
    }
    world_asset::Decoder unpack_{}; // installed xrCore dependency, only within this census
    std::uint64_t total_{};std::size_t loose_{};
    Snapshot snapshot_;
    static constexpr std::size_t max_pins=4096;
    bool resource(const char* alias,const std::string& raw,const std::string& name){
        if(snapshot_.rows.size()>=max_files||!fits_path(alias,raw))return false;
        string_path path{};if(!FS.update_path(path,alias,raw.c_str(),false))return false;
        // GetFileDesc returns the winning actual registered VFS descriptor,
        // after any loose/patch precedence. No separate raw retail tree scan.
        const auto* d=FS.GetFileDesc(path);
        if(!d||!d->name||d->size_real>max_file||d->size_real>max_total-total_)return false;
        world_asset::Source src;src.real=d->size_real;src.packed=d->size_compressed;src.crc=d->crc;
        if(name=="spawn/all.spawn"&&(src.real<112||src.real>world_asset::cap||
           (src.packed!=src.real&&!world_asset::bounded_entry(src.real,src.packed))))return false;
        if(d->vfs==(std::numeric_limits<std::size_t>::max)()){
            if(src.real!=src.packed||d->ptr||loose_+archives_.size()>=max_pins)return false;
            src.f=std::make_shared<world_asset::File>();
            if(!src.f->open(world_asset::file_path(d->name))||src.f->length()!=src.real)return false;
            ++loose_;
        }else{
            if(d->vfs>=FS.m_archives.size())return false;
            const auto& a=FS.m_archives[d->vfs];if(!a.hSrcFile||!a.path.c_str())return false;
            auto it=archives_.find(d->vfs);
            if(it==archives_.end()){
                if(loose_+archives_.size()>=max_pins)return false;
                auto file=std::make_shared<world_asset::File>();
                if(!file->open(world_asset::file_path(a.path.c_str()))||!file->same_open_archive(a.hSrcFile)||file->length()!=a.size)return false;
                it=archives_.emplace(d->vfs,ArchivePin{std::move(file),a.hSrcFile,a.size,a.path}).first;
            }
            if(!it->second.matches(a))return false;
            src.f=it->second.file;src.begin=d->ptr;src.archive=true;
            if(src.begin>src.f->length()||src.packed>src.f->length()-src.begin)return false;
            if(src.packed!=src.real){
                if(!packed_ok(src.real,src.packed))return false;
                if(!unpack_)unpack_=world_asset::decoder();
                if(!unpack_)return false;
                src.unpack=unpack_;
            }
        }
        total_+=src.real;snapshot_.rows.push_back({name,std::move(src)});return true;
    }
    bool tree(const char* alias,const std::string& folder,const std::string& prefix){
        if(!filesystem_ready()||!fits_path(alias,folder))return false;
        auto* list=folder.empty()?FS.file_list_open(alias,FS_ListFiles):FS.file_list_open(alias,folder.c_str(),FS_ListFiles);
        if(!list)return false;
        struct Close{decltype(list) p;~Close(){FS.file_list_close(p);}} close{list};
        if(list->empty()||list->size()>max_files-snapshot_.rows.size())return false;
        for(const auto* local:*list){
            if(!local)return false;
            const auto key=canonical_name(prefix+local);
            // Validate the relative part independently: prefix must not hide
            // a leading slash or a dot-traversal component in the local list.
            if(!canonical_name(local)||!key||!resource(alias,folder+local,*key))return false;
        }
        return filesystem_ready();
    }
    static std::optional<std::string> target_folder(std::string_view local_level){
        if(!remote_entry::component(local_level)||!fits_path("$game_levels$",""))return {};
        auto* list=FS.file_list_open("$game_levels$",FS_ListFolders|FS_RootOnly);if(!list)return {};
        struct Close{decltype(list) p;~Close(){FS.file_list_close(p);}} close{list};
        if(list->size()>512)return {};
        std::optional<std::string> folder;
        for(const auto* name:*list){
            if(!name)return {};
            std::string_view n(name);
            if(n.size()<2||(n.back()!='/'&&n.back()!='\\'))continue;
            n.remove_suffix(1);
            if(!remote_entry::component(n)||!remote_entry::same_component(n,local_level))continue;
            if(folder)return {};folder=name;
        }
        return folder;
    }
public:
    std::optional<Snapshot> collect_world(){
        // Before the remote peer has even disclosed a level/offer, read the
        // fixed installed all.spawn descriptor in a genuinely cold menu.
        if(g_pGameLevel||!filesystem_ready()||!resource("$game_spawn$","all.spawn","spawn/all.spawn")||!pins_current()||g_pGameLevel||!filesystem_ready())return {};
        return std::move(snapshot_);
    }
    std::optional<Snapshot> collect(std::string_view target,const IGame_Level* expected,bool serverless=false){
        if(g_pGameLevel!=expected||!filesystem_ready())return {};
        const auto folder=target_folder(target);if(!folder)return {};
        const auto level=canonical_name(std::string_view(*folder).substr(0,folder->size()-1));
        if(!level||!remote_entry::component(*level))return {};
        snapshot_.level=*level;
        // Remote serverless acquisition is independently rechecked against
        // the same cold title snapshot; it must not borrow a host ALife
        // observation or reinterpret an already running game as cold.
        if(serverless&&(!expected||(g_ai_space&&ai().get_alife())))return {};
        if(expected&&!serverless){
            const auto actual_name=g_pGameLevel->name();const auto* local_name=actual_name.c_str();
            if(!local_name||!g_ai_space||!ai().get_alife()||!remote_entry::same_component(local_name,*level))return {};
            const auto* spawn=ai().get_alife()->spawns().get_spawn_name().c_str();
            if(!spawn||std::strcmp(spawn,"all"))return {};
            const auto local=campaign_world::capture();if(!local.valid())return {};
            snapshot_.loaded=local;
        }
        // Actual game AI, stock material table, original scripts/configs,
        // full all.spawn (including embedded game graph), and all effective
        // current-level files. Leaf names are local VFS paths, not peer paths.
        if(!resource("$game_spawn$","all.spawn","spawn/all.spawn")||!resource("$game_data$","gamemtl.xr","data/gamemtl.xr")||
           !tree("$game_ai$","","ai/")||!tree("$game_config$","","configs/")||!tree("$game_scripts$","","scripts/")||
           !tree("$game_levels$",*folder,"level/"+*level+"/"))return {};
        auto& rows=snapshot_.rows;std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.name<b.name;});
        for(std::size_t n=1;n<rows.size();++n)if(rows[n-1].name==rows[n].name)return {};
        const auto has=[&](const std::string& name){return std::any_of(rows.begin(),rows.end(),[&](const auto& row){return row.name==name&&row.source.real;});};
        if(!has("configs/system.ltx")||!has("scripts/bind_stalker.script")||!has("scripts/xr_effects.script"))return {};
        for(const char* file:{"level","level.ltx","level.geom","level.cform","level.ai"})if(!has("level/"+*level+"/"+file))return {};
        if(!pins_current()||g_pGameLevel!=expected||!filesystem_ready())return {};
        return std::move(snapshot_);
    }
};
inline std::optional<Snapshot> capture(std::string_view level,const IGame_Level* expected)noexcept{
    try{return Collector{}.collect(level,expected);}catch(...){return {};}
}
inline std::optional<Snapshot> capture_serverless(std::string_view level,const IGame_Level* expected)noexcept{
    try{return Collector{}.collect(level,expected,true);}catch(...){return {};}
}
inline std::optional<Snapshot> capture_world()noexcept{
    try{return Collector{}.collect_world();}catch(...){return {};}
}
inline bool same(const Snapshot& a,const Snapshot& b)noexcept{
    if(a.level!=b.level||a.loaded.has_value()!=b.loaded.has_value()||(a.loaded&& !(*a.loaded==*b.loaded))||a.rows.size()!=b.rows.size())return false;
    for(std::size_t n=0;n<a.rows.size();++n){
        const auto& left=a.rows[n];const auto& right=b.rows[n];
        if(left.name!=right.name||!world_asset::same(left.source,right.source))return false;
        // A packed archive has one pinned File per capture, often shared
        // by thousands of consecutive descriptors. Per-entry metadata
        // (offset/size/CRC/decoder/identity) was still checked above. Stat
        // the two *actual* handles at the end of each run, not per leaf.
        // Loose files and either side changing its pin end the run.
        const bool last_pair=n+1==a.rows.size()||
            a.rows[n+1].source.f.get()!=left.source.f.get()||b.rows[n+1].source.f.get()!=right.source.f.get();
        if(last_pair&&(!left.source.f->stable()||!right.source.f->stable()))return false;
    }
    return true;
}
inline std::optional<Witness> observe(const Snapshot& snapshot)noexcept{
    try{
        std::vector<Entry> rows;rows.reserve(snapshot.rows.size());
        std::vector<std::uint8_t> chunk(1024*1024);std::optional<party_profile::World> world;
        for(const auto& row:snapshot.rows){
            const auto& src=row.source;
            if(!src.f||!src.f->stable()||src.real>max_file||src.begin>src.f->length()||src.packed>src.f->length()-src.begin)return {};
            Sha256 hash;std::uint32_t crc=0;
            if(src.real==src.packed){
                for(std::uint64_t off=0;off<src.real;){
                    const auto n=std::size_t((std::min)(src.real-off,std::uint64_t(chunk.size())));
                    if(!src.f->at(src.begin+off,chunk.data(),n)||!hash.update(chunk.data(),n))return {};
                    if(src.archive)crc=::crc32(chunk.data(),static_cast<u32>(n),crc);
                    off+=n;
                }
                if(row.name=="spawn/all.spawn")world=world_asset::parse(src.real,[&](std::uint64_t pos,void* out,std::size_t n){return src.f->at(src.begin+pos,out,n);});
            }else{
                if(!src.archive||!src.unpack||!packed_ok(src.real,src.packed))return {};
                std::vector<std::uint8_t> in(static_cast<std::size_t>(src.packed)),out(static_cast<std::size_t>(src.real));
                for(std::size_t off=0;off<in.size();){
                    const auto n=(std::min)(in.size()-off,chunk.size());if(!src.f->at(src.begin+off,in.data()+off,n))return {};off+=n;
                }
                if(!src.f->stable()||!src.unpack(in.data(),static_cast<u32>(in.size()),out.data(),static_cast<u32>(out.size()))||!hash.update(out.data(),out.size()))return {};
                crc=::crc32(out.data(),static_cast<u32>(out.size()));
                if(row.name=="spawn/all.spawn")world=world_asset::parse(out.size(),[&](std::uint64_t pos,void* dest,std::size_t n){
                    if(pos>out.size()||n>out.size()-pos)return false;
                    std::memcpy(dest,out.data()+pos,n);return true;});
            }
            const auto digest=hash.finish();if(!valid(digest)||!src.f->stable()||(src.archive&&crc!=src.crc))return {};
            rows.push_back({row.name,src.real,digest});
        }
        if(!world||!world->valid()||(snapshot.loaded&&!(*snapshot.loaded==*world)))return {};
        const auto digest=manifest(std::move(rows));if(!digest)return {};
        return Witness{*world,*digest};
    }catch(...){return {};}
}
}
// Cold all.spawn only: this is a prerequisite identity, not the content
// digest. A later full target-level witness MUST be measured after selection.
// Separate type prevents accidentally authorizing with a spawn-only digest.
class WorldMatch final {
    friend class WorldAsync;detail::Snapshot source_;party_profile::World world_;std::thread::id thread_;
    WorldMatch(detail::Snapshot source,party_profile::World world,std::thread::id thread):source_(std::move(source)),world_(world),thread_(thread){}
public:
    const party_profile::World& world()const noexcept{return world_;}
    bool current()const noexcept{
        if(thread_!=std::this_thread::get_id()||!world_.valid())return false;
        const auto actual=detail::capture_world();return actual&&detail::same(source_,*actual);
    }
};
struct WorldResult{std::optional<WorldMatch> proof;};
class WorldAsync final {
    detail::Snapshot pin_;std::future<std::optional<Witness>> work_;std::uint64_t id_{};std::thread::id thread_{};bool active_{};
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
public:
    bool available()noexcept{
        return (thread_==std::thread::id{}||owner())&&!active_&&remote_worker::drained(work_);
    }
    void cancel(std::uint64_t id)noexcept{
        // The existing worker owns its own copied handles and will finish
        // the bounded read. Do not block the title thread or publish its old
        // result; drop owner-side pins immediately and drain on next start.
        if(!owner()||!id||id!=id_)return;active_=false;pin_={};
        try{if(work_.valid()&&work_.wait_for(std::chrono::seconds(0))==std::future_status::ready)(void)work_.get();}catch(...){}
    }
    std::uint64_t start()noexcept{
        try{
            if(thread_==std::thread::id{})thread_=std::this_thread::get_id();
            if(!owner()||id_==UINT64_MAX||!available())return 0;
            auto source=detail::capture_world();if(!source)return 0;pin_=std::move(*source);
            work_=std::async(std::launch::async,[snapshot=pin_]{return detail::observe(snapshot);});active_=true;return ++id_;
        }catch(...){active_=false;pin_={};return 0;}
    }
    std::optional<WorldResult> poll(std::uint64_t id)noexcept{
        try{
            if(!owner()||!active_||!id||id!=id_||!work_.valid())return WorldResult{};
            if(work_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return {};
            active_=false;const auto witness=work_.get();const auto actual=detail::capture_world();
            if(!witness||!witness->world.valid()||!actual||!detail::same(pin_,*actual)){pin_={};return WorldResult{};}
            auto proof=WorldMatch(std::move(pin_),witness->world,thread_);pin_={};return WorldResult{std::move(proof)};
        }catch(...){active_=false;pin_={};return WorldResult{};}
    }
};
inline WorldAsync& world_job(){static WorldAsync job;return job;}
// Local observation retained together with the exact source handles. Never
// deserialize this from a packet. Owner thread rechecks the effective VFS
// descriptors and on-disk identities before use; mismatch invalidates it.
class Match final {
    friend class Async;detail::Snapshot source_;Witness witness_;std::thread::id thread_;
    Match(detail::Snapshot source,Witness witness,std::thread::id thread):source_(std::move(source)),witness_(witness),thread_(thread){}
public:
    const Witness& witness()const noexcept{return witness_;}
    std::string_view level()const noexcept{return source_.level;}
    bool current(const IGame_Level* expected=nullptr)const noexcept{
        if(thread_!=std::this_thread::get_id()||!valid(witness_))return false;
        const auto actual=detail::capture(source_.level,expected);return actual&&detail::same(source_,*actual);
    }
    // Only the real static scene owner may use this narrow recheck; it
    // separately proves restricted CLevel, no Game/Server/actor, actual
    // mounted folder + completed geometry. This is not a loader itself.
    bool current_serverless(const IGame_Level* expected)const noexcept{
        if(thread_!=std::this_thread::get_id()||!expected||source_.loaded||!valid(witness_))return false;
        const auto actual=detail::capture_serverless(source_.level,expected);
        return actual&&!actual->loaded&&detail::same(source_,*actual);
    }
};
enum class Status {unverified,verified};
struct Result {Status status{Status::unverified};std::optional<Match> proof;};
// Independently scoped host/cold-menu jobs; workers never touch CLevel or FS.
// A pending or failed old job is not a compatibility proof. No DOS path,
// peer-provided content or unauthenticated digest is accepted as local evidence.
class Async final {
    detail::Snapshot pin_;std::future<std::optional<Witness>> work_;std::uint64_t id_{};
    const IGame_Level* expected_{};std::thread::id thread_{};bool active_{};
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
public:
    bool available()noexcept{
        return (thread_==std::thread::id{}||owner())&&!active_&&remote_worker::drained(work_);
    }
    void cancel(std::uint64_t id)noexcept{
        if(!owner()||!id||id!=id_)return;active_=false;pin_={};expected_=nullptr;
        try{if(work_.valid()&&work_.wait_for(std::chrono::seconds(0))==std::future_status::ready)(void)work_.get();}catch(...){}
    }
    std::uint64_t start(std::string_view level,const IGame_Level* expected=nullptr)noexcept{
        try{
            if(thread_==std::thread::id{})thread_=std::this_thread::get_id();
            if(!owner()||id_==UINT64_MAX||!available())return 0;
            auto source=detail::capture(level,expected);if(!source)return 0;
            pin_=std::move(*source);expected_=expected;
            work_=std::async(std::launch::async,[snapshot=pin_]{return detail::observe(snapshot);});active_=true;return ++id_;
        }catch(...){active_=false;pin_={};expected_=nullptr;return 0;}
    }
    // nullopt means pending; a completed Result with no proof means refusal.
    std::optional<Result> poll(std::uint64_t id)noexcept{
        try{
            if(!owner()||!active_||!id||id!=id_||!work_.valid())return Result{};
            if(work_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return {};
            active_=false;const auto witness=work_.get();auto actual=detail::capture(pin_.level,expected_);
            if(!witness||!valid(*witness)||!actual||!detail::same(pin_,*actual)){pin_={};return Result{};}
            auto proof=Match(std::move(pin_),*witness,thread_);pin_={};return Result{Status::verified,std::move(proof)};
        }catch(...){active_=false;pin_={};expected_=nullptr;return Result{};}
    }
};
inline Async& host_job(){static Async job;return job;}
inline Async& guest_job(){static Async job;return job;}
}
