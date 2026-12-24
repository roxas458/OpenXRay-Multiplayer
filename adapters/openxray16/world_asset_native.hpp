#pragma once
#include "world_asset_archive.hpp"
#include <future>
#include "menu_text.hpp"
#include "Common/LevelStructure.hpp"
#include "xrAICore/Navigation/game_graph_space.h"
#include <algorithm>
namespace oxrmp::world_asset {
static_assert(XRAI_VERSION_CS_COP==version&&sizeof(xrGUID)==16&&sizeof(GameGraph::_GRAPH_ID)==2&&CFS_CompressMark==0x80000000u,
              "Re-audit the pinned CoP asset header if stock layout changes");
inline fs::path file_path(const char* local){
    if(!local||!*local)return {};
    std::string spelling=local;
#ifndef _WIN32
    std::replace(spelling.begin(),spelling.end(),'\\','/');
#endif
    // Stock game paths may be relative to the engine directory. Reject alias
    // traversals rather than normalizing through a symlink or trusting a remote path.
    fs::path p(spelling);for(const auto& part:p)if(part=="..")return {};
    return fs::absolute(p).lexically_normal();
}
// Own the descriptor lookup on the engine thread; workers see a private file
// handle and copied bounds, never FS/m_archives, a UI instance, or game objects.
inline Source capture(const IGame_Level* expected_cold=nullptr) noexcept {
    try{
        if(g_pGameLevel!=expected_cold||!CallOfPripyatMode||!dropin_local::opt_in()||
           FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_spawn$"))return {};
        string_path path{};
        if(!FS.update_path(path,"$game_spawn$","all.spawn",false))return {};
        const auto* d=FS.GetFileDesc(path);
        if(!d||!d->name||!d->size_real||d->size_real>cap||!d->size_compressed)return {};
        Source s;s.f=std::make_shared<File>();s.real=d->size_real;s.packed=d->size_compressed;s.crc=d->crc;
        if(d->vfs==(std::numeric_limits<std::size_t>::max)()){
            if(s.packed!=s.real||!s.f->open(file_path(d->name))||d->ptr||s.f->length()!=s.real)return {};
        }else{
            if(d->vfs>=FS.m_archives.size())return {};
            const auto& a=FS.m_archives[d->vfs];
            if(!a.hSrcFile||!s.f->open(file_path(a.path.c_str()))||!s.f->same_open_archive(a.hSrcFile)||a.size!=s.f->length())return {};
            s.begin=d->ptr;s.archive=true;
            if(s.begin>s.f->length()||s.packed>s.f->length()-s.begin)return {};
            if(s.packed!=s.real){if(!bounded_entry(s.real,s.packed))return {};s.unpack=decoder();}
        }
        return s;
    }catch(...){return {};}
}
inline Status inspect(const World& offer) noexcept {return read_source(capture(),offer);}
class Match final {
    friend class Async;Source source_;World world_;
    Match(Source source,World world):source_(std::move(source)),world_(world){}
public:
    bool current(const World& world,const IGame_Level* expected_cold)const noexcept {
        return world.valid()&&world==world_&&same(source_,capture(expected_cold))&&source_.f->stable();
    }
};
class Async final {
    std::future<Status> work_;World checking_{};Source pin_;std::uint64_t id_=0;
public:
    void drain()noexcept{try{if(work_.valid())(void)work_.get();}catch(...){}pin_={};}
    std::uint64_t start(World world){
        if(!world.valid()||id_==UINT64_MAX)return 0;
        if(work_.valid()){
            if(work_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return 0;
            drain();
        }
        checking_=world;pin_=capture();if(!pin_.f)return 0;
        work_=std::async(std::launch::async,[s=pin_,world]{return read_source(s,world);});return ++id_;
    }
    std::optional<Status> result(std::uint64_t id,std::optional<Match>* retained=nullptr){
        if(retained)retained->reset();
        if(!id||id!=id_||!work_.valid())return Status::unverified;
        if(work_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return {};
        const auto observed=work_.get();const bool current=same(pin_,capture());
        if(retained&&current&&matched(observed))*retained=Match(pin_,checking_);
        pin_={};
        return current?observed:Status::unverified;
    }
};
inline Async& archive_job(){static Async job;return job;}
inline const char* text(Status s,bool ru){
#define OXRMP_GUID_LINE(v,r,e) case Status::v:{static constexpr auto msg=menu_text::russian(u##r);return ru?msg.data():e;}
    switch(s){
    OXRMP_GUID_LINE(matched,"ID спавна и графа в копии клиента совпали с хостом.","Client spawn and graph IDs match the host.")
    OXRMP_GUID_LINE(mismatch,"ID мира различаются. Проверь версии игры и моды.","World IDs differ. Check the game versions and mods.")
    OXRMP_GUID_LINE(compressed,"Сжатый all.spawn: базовый xrCore не проверяет ID.","Packed all.spawn: this xrCore cannot verify IDs.")
    OXRMP_GUID_LINE(checking,"Проверка локальных данных мира…","Checking local world assets...")
    OXRMP_GUID_LINE(unverified,"Не удалось проверить ID мира в локальном all.spawn.","Could not verify world IDs in the local all.spawn.")
    }
#undef OXRMP_GUID_LINE
    return "";
}
}
