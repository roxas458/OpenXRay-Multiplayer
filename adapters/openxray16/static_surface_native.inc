// Compiled into Level_start.cpp. No changes to the xrEngine ABI or layout.
#include "static_surface_entry.hpp"
#include "static_surface_layout.hpp"
#include "dropin_menu_probe.hpp"
#include "remote_level_entry_native.hpp"
#include "world_asset_native.hpp"
#include "remote_npc_display.hpp"
#include "ai_space.h"
#include "Actor.h"
#include "xrPhysics/IPHWorld.h"
#include <cstring>
namespace oxrmp::static_surface {
namespace {
constexpr char route[]="oxrmp-static-map-check-v1"; // local literal; never supplied by a peer
struct Pending {std::unique_ptr<Ticket> link;world_asset::Match world;};
std::optional<Pending> pending;
CLevel* loading=nullptr;Outcome outcome=Outcome::none;
bool stock_name(std::string_view n){return n=="zaton"||n=="jupiter"||n=="pripyat";}
bool cold(CLevel& l){
    return !GEnv.isDedicatedServer&&CallOfPripyatMode&&g_pGamePersistent&&g_pGameLevel==&l&&GEnv.Render&&g_pGamePersistent->m_pLoadingScreen&&
        !g_pGamePersistent->IsMainMenuActive()&&
        !l.Server&&!l.game&&!g_actor&&!(g_ai_space&&g_ai_space->get_alife())&&!physics_world()&&!l.bReady&&!l.CurrentEntity()&&
        !l.CurrentControlEntity()&&!l.CurrentViewEntity()&&l.Objects.o_count()==0;
}
// With no matching unmounted archive, the pinned Level_ID(..., false) only
// searches its local Levels vector. Never permit archive mounting/rescans or
// call Level_Set with an index derived directly from a peer.
int mounted_index(const std::string& n){
    if(!stock_name(n)||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_levels$"))return -1;
    auto* list=FS.file_list_open("$game_levels$",FS_ListFolders|FS_RootOnly);if(!list)return -1;
    auto result=remote_entry::mounted(n,*list,[](const std::string& p){return FS.exist("$game_levels$",p.c_str()).Exists;});
    FS.file_list_close(list);if(result!=remote_entry::Assets::present)return -1;
    for(const auto& a:FS.m_archives){if(a.hSrcFile)continue;
        if(!a.header||!a.header->line_exist("header","level_name")||!a.header->line_exist("header","level_ver"))return -1;
        const char* ln=a.header->r_string("header","level_name");if(!ln||!xr_stricmp(ln,n.c_str()))return -1;
    }
    return g_pGamePersistent->Level_ID(n.c_str(),"1.0",false);
}
static_assert(sizeof(hdrCFORM)==36 && CFORM_CURRENT_VERSION==4 && sizeof(Fvector)==12 && sizeof(CDB::TRI)==16,
    "Audit pinned retail collision format");
#include "oxrmp_static_assets.generated.inc"
bool verified(CLevel& level,const Pending& p){
    if(!cold(level)||!p.link||!p.link->current()||!p.world.current(p.link->world(),&level))return false;
    if(!level.pLevel||level.ObjectSpace.GetStaticModel()->get_tris_count()==0||!FS.path_exist("$level$"))return false;
    const char* add=FS.get_path("$level$")->m_Add;if(!add)return false;
    std::string_view folder(add);if(folder.empty()||(folder.back()!='/'&&folder.back()!='\\'))return false;
    folder.remove_suffix(1);return remote_entry::same_component(folder,p.link->level());
}
}
Outcome last() noexcept{return outcome;}
bool queue(std::unique_ptr<Ticket> observed,const world_asset::Match& asset){
    if(!enabled()||!dropin_local::opt_in()||!observed||!stock_name(observed->level())||loading||pending||g_pGameLevel||
       !g_pGamePersistent||!g_pGamePersistent->m_pLoadingScreen||!g_pGamePersistent->IsMainMenuActive()||GEnv.isDedicatedServer||!CallOfPripyatMode||!observed->current()||!asset.current(observed->world(),nullptr)||
       Engine.Event.Peek("KERNEL:start")||Engine.Event.Peek("KERNEL:disconnect")||Engine.Event.Peek("KERNEL:quit"))return false;
    pending.emplace(Pending{std::move(observed),asset});outcome=Outcome::none;
    // Let the application close the title menu, allocate ONE proper CLevel and
    // invoke net_Start. No host paths, peer strings, script or console command.
    Engine.Event.Defer("KERNEL:start",0,u64(xr_strdup(route)));return true;
}
bool start(CLevel& level,const char* server,const char* client){
    if(!client||std::strcmp(client,route)!=0){pending.reset();return false;}
    auto source=std::move(pending);pending.reset();outcome=Outcome::cancelled;
    // No native network stages or standard game cleanup may run on this branch.
    // Even a manually typed sentinel never creates a world or opens a socket.
    loading=&level;
    if(!server&&enabled()&&dropin_local::opt_in()&&source&&cold(level)&&!level.pLevel&&source->link->current()&&
       source->world.current(source->link->world(),&level)){
        const auto id=mounted_index(source->link->level());
        if(id>=0&&acquire_static(level,u32(id))&&verified(level,*source)){
            remote_npc_display::Scene scene;
            const bool exact=source->link->visit([&](const Endpoint& peer,const bootstrap::Offer& offer){
                scene.update(peer,offer);
            });
            scene.clear(); // before app destroys the verified spatial and renderer resources
            if(exact)outcome=Outcome::loaded;
            if(exact)Msg("OXRMP: static surface loaded %s, %u local collision triangles, no stock game or actor",source->link->level().c_str(),
                level.ObjectSpace.GetStaticModel()->get_tris_count());
        }
    }
    if(outcome!=Outcome::loaded)Msg("OXRMP: static surface refused or changed; no Ready");
    if(!Engine.Event.Peek("KERNEL:disconnect"))Engine.Event.Defer("KERNEL:disconnect");
    // The pinned EventAPI drains newly queued events in the same pass, while
    // Peek("KERNEL:start") still sees the just-processed start. Its disconnect
    // can therefore skip main_menu on. Queue stock's same fixed UI command AFTER
    // destruction (never a peer string), without registering any level frames.
    if(!Engine.Event.Peek("KERNEL:quit"))Engine.Event.Defer("KERNEL:console",u64(xr_strdup("main_menu on")));
    return true;
}
bool stop(CLevel* level) noexcept{return level&&loading==level;}
void destroyed(CLevel* level) noexcept{if(level&&level==loading)loading=nullptr;}
}
