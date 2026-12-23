// Detached real CSE objects, in-memory INI only. No live xrServer/Level, Lua,
// frontend, AV/retail assets, game session or writes to any game save.
#include "StdAfx.h"
#include "companion_native.hpp"
#include "object_factory.h"
#include <cstdio>
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
// Intentionally no live endpoint. In this detached executable the constructor
// has no eligible birth authority and can never obtain a playable lease.
namespace oxrmp::native {companion::Authority companion_authority() noexcept{return {};}}
namespace {
// In this isolated process ONLY, register a fixed test catalog item. This
// exercises F_entity_Create and CSE init, never xrServer::Process_spawn.
constexpr auto fixture_class=xray::make_clsid("OX_CFST ");
struct FactoryEntry final:CObjectItemAbstract {
    FactoryEntry():CObjectItemAbstract(fixture_class,"ox_fixture_companion"){}
    ObjectFactory::ClientObjectBaseClass* client_object()const override{return nullptr;}
    CSE_Abstract* server_object(LPCSTR section)const override{
        if(!section||xr_strcmp(section,"oxrmp_companion"))return nullptr;
        return xr_new<oxrmp::companion_native::TransientActor>()->init();
    }
};
struct FixtureCatalog final:CObjectFactory {void enable_fixture(){add(xr_new<FactoryEntry>());}};
struct StoryGraph final : CALifeGraphRegistry {explicit StoryGraph(CSE_ALifeCreatureActor* story){m_actor=story;}};
bool inspect_spawn(CSE_ALifeCreatureActor& actor,bool local){
    NET_Packet p;actor.Spawn_Write(p,local?TRUE:FALSE);
    u16 type=0;p.r_begin(type);if(type!=M_SPAWN)return false;
    string64 section{},replacement{};p.r_stringZ(section);p.r_stringZ(replacement);p.r_u8();p.r_u8();
    Fvector ignored;p.r_vec3(ignored);p.r_vec3(ignored);
    const auto respawn=p.r_u16(),id=p.r_u16(),parent=p.r_u16(),phantom=p.r_u16(),flags=p.r_u16();
    return !xr_strcmp(section,"oxrmp_companion")&&!respawn&&id==23&&parent==u16(-1)&&phantom==u16(-1)&&
       (flags&M_SPAWN_VERSION)&&!(flags&(M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM))&&
       !!(flags&M_SPAWN_OBJECT_LOCAL)==local;
}
}
int main(){
    Memory._initialize();
    static char params[]="";Core.Params=params;GEnv.isDedicatedServer=true;
    int rc=0;
    {
        static char config[]="[oxrmp_companion]\nclass = OX_CFST\nmax_item_mass = 35\nef_creature_type = 1\n"
            "[story_fixture]\nclass = O_ACTOR\nmax_item_mass = 30\nef_creature_type = 1\n"
            "[script]\ncurrent_server_entity_version = 1\n";
        IReader reader(config,sizeof(config)-1);CInifile cfg(&reader);pSettings=&cfg;
        auto* catalog=xr_new<FixtureCatalog>();g_object_factory=catalog;
        if(F_entity_Create("oxrmp_companion",true))rc=6; // impossible in unmodified stock catalog
        catalog->enable_fixture();
#ifndef MASTER_GOLD
        ++fp_data.counter; // fixture has no editor property asset tree
#endif
        {
            CSE_ALifeCreatureActor story("story_fixture");story.ID=0;
            story.s_flags.set(M_SPAWN_OBJECT_ASPLAYER,true);
            CSE_Abstract* detached=F_entity_Create("oxrmp_companion",true);
            auto* typed=dynamic_cast<oxrmp::companion_native::TransientActor*>(detached);
            if(!typed)std::abort();
            auto& c=*typed;c.ID=23;
            StoryGraph graph(&story);graph.update(&c); // actual pinned singleton path
            if(graph.actor()!=&story||!story.can_save()||c.can_save()||c.m_bALifeControl||
               c.m_bDirectControl||c.m_alife_simulator||c.ID_Parent!=u16(-1)||!c.children.empty())rc=1;
            if(!inspect_spawn(c,false)||!inspect_spawn(c,true))rc=2;
            if(c.s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||c.s_flags.is(M_SPAWN_OBJECT_LOCAL)||
               !oxrmp::companion_native::blocks_ownership(&c,&story)||
               oxrmp::companion_native::blocks_ownership(&story,nullptr))rc=3;
            // Deliberately put the transient CSE into an isolated synthetic
            // object map: the actual stock save loop must emit *zero* records.
            CALifeObjectRegistry reg(nullptr);reg.objects().emplace(c.ID,&c);
            CMemoryWriter bytes;reg.save(bytes);reg.objects().erase(c.ID); // no unregister/destructor ownership of stack c
            IReader saved(bytes.pointer(),bytes.size());
            if(saved.find_chunk(OBJECT_CHUNK_DATA)!=sizeof(u32)||saved.r_u32()!=0)rc=4;
            if(g_actor||g_pGameLevel||c.owner||story.owner||graph.actor()!=&story)rc=5;
            xr_delete(detached);
        }
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);pSettings=nullptr;
    }
    Memory._destroy();
    if(!rc)std::puts("native test-only factory + transient CSE: stock graph preserves story actor, stock save skips CSE, local/remote spawn flags checked");
    return rc;
}
