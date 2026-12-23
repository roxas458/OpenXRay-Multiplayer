#pragma once
#include "world_asset_file.hpp"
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
inline Status inspect(const World& offer) noexcept {
    try{
        if(g_pGameLevel||!CallOfPripyatMode||!offer.valid()||!dropin_local::opt_in()||
           FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_spawn$"))return Status::unverified;
        string_path path{};
        if(!FS.update_path(path,"$game_spawn$","all.spawn",false))return Status::unverified;
        const auto* d=FS.GetFileDesc(path); // registered VFS file only; never RegisterExternal/mount.
        if(!d||!d->name||!d->size_real||d->size_real>cap)return Status::unverified;
        if(d->size_compressed!=d->size_real)return Status::compressed;
        File f;std::uint64_t begin=0;
        if(d->vfs==(std::numeric_limits<std::size_t>::max)()){
            if(!f.open(file_path(d->name))||d->ptr||f.length()!=d->size_real)return Status::unverified;
        }else{
            if(d->vfs>=FS.m_archives.size())return Status::unverified;
            const auto& a=FS.m_archives[d->vfs];
            if(!a.hSrcFile||!f.open(file_path(a.path.c_str()))||!f.same_open_archive(a.hSrcFile)||a.size!=f.length())return Status::unverified;
            begin=d->ptr;if(begin>f.length()||d->size_real>f.length()-begin)return Status::unverified;
        }
        // The private handle never changes the engine archive cursor; a compressed
        // entry never reaches rs_open or the stock decompressor. Seven short reads.
        const auto local=parse(d->size_real,[&](std::uint64_t pos,void* out,std::size_t n){return f.at(begin+pos,out,n);});
        return f.stable()?compare(local,offer):Status::unverified;
    } catch(...) {return Status::unverified;}
}
inline const char* text(Status s,bool ru){
#define OXRMP_GUID_LINE(v,r,e) case Status::v:{static constexpr auto msg=menu_text::russian(u##r);return ru?msg.data():e;}
    switch(s){
    OXRMP_GUID_LINE(matched,"ID спавна и графа в копии клиента совпали с хостом.","Client spawn and graph IDs match the host.")
    OXRMP_GUID_LINE(mismatch,"ID мира различаются. Проверь версии игры и моды.","World IDs differ. Check the game versions and mods.")
    OXRMP_GUID_LINE(compressed,"Локальный all.spawn сжат: ID мира не проверены.","Local all.spawn is compressed: world IDs not verified.")
    OXRMP_GUID_LINE(unverified,"Не удалось проверить ID мира в локальном all.spawn.","Could not verify world IDs in the local all.spawn.")
    }
#undef OXRMP_GUID_LINE
    return "";
}
}
