// Source-linked original patched stock registry plus the native xrServer, CSE
// classes and NET_Packet. Only the game-mode query, editor inspector and
// addressed transport sink are fixture substitutes. No socket or game world.
#include "alife_object_registry.cpp"
#include "xrServer.h"
#include "xrServerEntities/object_factory.h"
#include "xrServerEntities/xrServer_Objects.h"
#include <cstdio>
using namespace oxrmp;
namespace o=oxrmp::origin;
namespace d=oxrmp::origin::detail;
#define CHECK(v) do{if(!(v)){std::fprintf(stderr,"stock origin fixture line %d: %s\n",__LINE__,#v);return 1;}}while(false)

// Headless Linux test executable only, not built into the stock engine.
bool IsGameTypeSingle() noexcept { return true; }
#ifndef MASTER_GOLD
void SFillPropData::load() {} // editor-only property lists refer to retail XML/Lua
#endif
class MemorySink final:public xrServer {
public:
    unsigned sent{};ClientID target;NET_Packet result;
    void SendTo_LL(ClientID id,void* data,u32 size,u32,u32) override{
        target=id;result.construct(data,size);++sent;
    }
};
static int routing(){
    xrClientData host,guest;host.ID.set(1);guest.ID.set(2);
    // Stand-in for a player-shaped server object, not a CActor or ALife actor.
    CSE_Spectator current("view");current.ID=17;current.ID_Parent=u16(-1);
    current.net_Processed=false;current.owner=&host;host.owner=&current;
    current.s_flags.set(M_SPAWN_OBJECT_ASPLAYER,true);
    MemorySink server;NET_Packet outgoing;
    server.Perform_connect_spawn(&current,&guest,outgoing);
    CHECK(server.sent==1&&server.target==guest.ID&&current.owner==&host&&host.owner==&current&&!guest.owner);
    CSE_Spectator remote("view");CHECK(remote.Spawn_Read(server.result));
    CHECK(remote.ID==17&&!remote.s_flags.is(M_SPAWN_OBJECT_LOCAL)&&!remote.s_flags.is(M_SPAWN_OBJECT_ASPLAYER));
    CHECK(current.s_flags.is(M_SPAWN_OBJECT_ASPLAYER));server.Perform_connect_spawn(&current,&guest,outgoing);CHECK(server.sent==1);
    // Demonstrate WHY stock connect-spawn cannot grant some independent client
    // an unowned host NPC. This is intentionally a test observation, no patch.
    CSE_ALifeMonsterBase dog("dog_weak");dog.ID=43;dog.net_Processed=false;dog.client_data.push_back(4);
    CHECK(!dog.owner);server.Perform_connect_spawn(&dog,&guest,outgoing);
    CHECK(server.sent==2&&server.target==guest.ID&&dog.owner==&guest&&dog.client_data.empty());
    CSE_ALifeMonsterBase local_copy("dog_weak");CHECK(local_copy.Spawn_Read(server.result));
    CHECK(local_copy.ID==43&&local_copy.s_flags.is(M_SPAWN_OBJECT_LOCAL)&&!local_copy.s_flags.is(M_SPAWN_OBJECT_ASPLAYER));
    return 0;
}
int main(){
    setenv("OXRMP_LOCAL_DROPIN","1",1);Memory._initialize();
    char cfg[]="[script]\ncurrent_server_entity_version=1\n[view]\nclass=SPECT\n"
      "[monsters_common]\nstay_after_death_time_interval=12\n[dog_weak]\nclass=AI_DOG_B\nvisual=fixture\\dog\n"
      "ef_creature_type=1\ngoing_speed=1\nterrain=255,255,255,255\nMaxHealthValue=1\neye_range=5\n";
    IReader config(cfg,sizeof(cfg)-1);CInifile settings(&config);pSettings=&settings;
    // Register the original C++ server classes, but no retail scripted types.
    CObjectFactory factory;g_object_factory=&factory;
    const party_profile::World world{{11,12},{13,14}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"t"),wire_version};
    // This fixture proves the real object walk, not a full playable save/export.
    const registry_origin::Scope scope{world,{81,82},{23,campaign_level_id(profile.adapter),73,1024,5}};
    auto capture=[&](CALifeObjectRegistry& reg){
        const auto& base=scope.base;o::WriterPass w(true);CMemoryWriter stream;reg.save(stream);
        IReader reader(stream.pointer(),static_cast<int>(stream.size()));
        return reader.find_chunk(OBJECT_CHUNK_DATA)>4&&reader.r_u32()==3&&
               o::writer_verified(world,base.epoch,base.level,base.generation,base.receipt,base.byte_count,3)&&
               o::capture_verified(profile,world,scope.campaign,base);
    };
    auto bind=[&](u16 id){return d::scene(scope,id,AgentKind::mutant,CLSID_AI_DOG_BLACK,"dog_weak");};
    CALifeObjectRegistry::OBJECT_REGISTRY fixture_ownership;
    {
        CALifeObjectRegistry reg(nullptr);
        auto add=[&](u16 id,u32 story){
            auto* dog=xr_new<CSE_ALifeMonsterBase>("dog_weak");dog->ID=id;dog->m_story_id=story;dog->m_tSpawnID=5;
            reg.add(dog);return dog;
        };
        auto* a=add(24,UINT32_MAX);auto* b=add(42,UINT32_MAX);auto* story=add(31,71);
        CHECK(capture(reg));CHECK(bind(24)&&!bind(31)&&bind(42));
        CHECK(bind(24)->origin.ordinal==1&&bind(42)->origin.ordinal==3&&!same_origin(*bind(24),*bind(42)));
        reg.remove(24);xr_delete(a);CHECK(!bind(24)&&bind(42));a=add(24,UINT32_MAX);CHECK(!bind(24));
        reg.remove(24);reg.remove(31);reg.remove(42);xr_delete(a);xr_delete(b);xr_delete(story);
        CMemoryWriter stream;reg.save(stream);IReader reader(stream.pointer(),static_cast<int>(stream.size()));
        CHECK(reader.find_chunk(OBJECT_CHUNK_DATA)==sizeof(u32)&&reader.r_u32()==0);
        reader.seek(0);reg.load(reader);CHECK(!o::current_scope());
        add(24,UINT32_MAX);add(31,71);add(42,UINT32_MAX);CHECK(capture(reg)&&bind(42));
        // This headless fixture has no retail script VM. Transfer ownership of
        // its allocations back before destruction (no scripted on_unregister).
        // Bypass *only* the fixture's map removal so that the original empty
        // registry destructor must independently revoke the still-live lease.
        fixture_ownership.swap(reg.objects());
    }
    for(auto& kv:fixture_ownership)xr_delete(kv.second);
    CHECK(!bind(42)&&!o::current_scope());CHECK(routing()==0);
    g_object_factory=nullptr;pSettings=nullptr;
    std::puts("real pinned CSE mutants: distinct save ordinals, story exclusion, lifetime withdrawal; stock xrServer routed prior owner and exposed unsafe unowned assignment");
}
