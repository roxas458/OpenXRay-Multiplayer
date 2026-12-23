// Actual e973013 CMemoryWriter, IReader, CALifeSpawnHeader and CHeader + CLocatorAPI.
// Synthetic, non-playable level; there are no retail data, quest scripts or ready packets.
#include "StdAfx.h"
#include "alife_spawn_registry_header.h"
#include "xrAICore/Navigation/game_graph.h"
#include "xrEngine/IGame_Level.h"
#include "xrEngine/defines.h"
#include "world_asset_native.hpp"
#include <iostream>
using namespace oxrmp;
int main(){
    Memory._initialize();static char params[]="";Core.Params=params;
    int code=0;
    {
        CMemoryWriter w;
        const xrGUID spawn{{0xfedcba9876543210ULL,0x123456789abccdefULL}},graph{{0x105,0x709}};
        w.open_chunk(0);w.w_u32(XRAI_VERSION_CS_COP);w.w(&spawn,sizeof(spawn));w.w(&graph,sizeof(graph));w.w_u32(43);w.w_u32(1);w.close_chunk();
        for(unsigned i=1;i<=3;++i){w.open_chunk(i);w.w_u32(i);w.close_chunk();}
        w.open_chunk(4);w.w_u8(XRAI_VERSION_CS_COP);w.w_u16(8);w.w_u32(11);w.w_u32(0);w.w(&graph,sizeof(graph));w.w_u8(1);
        Fvector pos{};pos.set(0,0,0);w.w_stringZ("zaton");w.w_fvector3(pos);w.w_u8(4);w.w_stringZ("zaton");w.w(&spawn,sizeof(spawn));w.close_chunk();
        IReader source(w.pointer(),w.size());IReader* s=source.open_chunk(0);IReader* g=source.open_chunk(4);
        if(!s||!g)return 1;
        CALifeSpawnHeader sh;sh.load(*s);GameGraph::CHeader gh;gh.load(g);s->close();g->close();
        if(sh.version()!=10||sh.graph_guid()!=gh.guid()||gh.levels().size()!=1)return 2;
        const party_profile::World expected{{sh.guid().g[0],sh.guid().g[1]},{gh.guid().g[0],gh.guid().g[1]}};
        const auto dir=std::filesystem::current_path()/"spawns";std::filesystem::create_directory(dir);
        const auto path=dir/"all.spawn";std::ofstream f(path,std::ios::binary);
        f.write(reinterpret_cast<const char*>(w.pointer()),static_cast<std::streamsize>(w.size()));f.close();
        // Just the real local asset registry; no game engine startup or archive mounting.
        xr_FS=xr_make_unique<CLocatorAPI>();FS.append_path("$game_spawn$",dir.string().c_str(),nullptr,true);
        CallOfPripyatMode=true;setenv("OXRMP_LOCAL_DROPIN","1",1);setenv("OXRMP_ADDRESS","127.0.0.1",1);
        if(world_asset::inspect(expected)!=world_asset::Status::matched)code=3;
        // Do not accept a replacement archive path as the registered archive handle.
        world_asset::File pinned;int actual=::open(path.c_str(),O_RDONLY|O_CLOEXEC);
        const auto other=dir/"different.data";{std::ofstream o(other);o<<"other";}
        int distinct=::open(other.c_str(),O_RDONLY|O_CLOEXEC);
        if(actual<0||distinct<0||!pinned.open(path)||!pinned.same_open_archive(actual)||pinned.same_open_archive(distinct))code=7;
        if(actual>=0)::close(actual);
        if(distinct>=0)::close(distinct);
        auto wrong=expected;wrong.graph[0]++;
        if(world_asset::inspect(wrong)!=world_asset::Status::mismatch)code=4;
        setenv("OXRMP_ADDRESS","localhost",1);if(world_asset::inspect(expected)!=world_asset::Status::unverified)code=5;
        setenv("OXRMP_ADDRESS","127.0.0.1",1);
        std::filesystem::remove(path);if(world_asset::inspect(expected)!=world_asset::Status::unverified)code=6;
        FS._destroy();xr_FS=nullptr;CallOfPripyatMode=false;
    }
    Memory._destroy();
    if(!code)std::cout<<"NATIVE_XRCORE_STOCK_VFS_AND_TWO_NATIVE_COP_HEADER_READERS_AGREE_MENU_FAILS_CLOSED_OK\n";
    else std::cerr<<"native GUID fixture failed: "<<code<<"\n";
    return code;
}
