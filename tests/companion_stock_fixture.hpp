// Controlled generic objects exercise the SAME adapter and subclass body as the
// stock Level.cpp compile. This fixture is not a real CSE factory or ALife run.
#include <map>
#include <vector>
#include <string>
#include <memory>
#include <cstdint>
#include "oxrmp/companion.hpp"
using u16=std::uint16_t;
namespace ALife {using _SPAWN_ID=u16;}
constexpr auto INVALID_STORY_ID=UINT32_MAX,INVALID_SPAWN_STORY_ID=UINT32_MAX;
enum{M_SPAWN_OBJECT_LOCAL=1,M_SPAWN_OBJECT_ASPLAYER=8,M_SPAWN_OBJECT_PHANTOM=16};
struct Flags{unsigned bits{};void set(unsigned x,bool b){bits=b?bits|x:bits&~x;}bool is(unsigned x)const{return (bits&x)==x;}};
struct xrClientData;
struct CSE_Abstract {
    virtual ~CSE_Abstract()=default;
    u16 ID=UINT16_MAX,ID_Parent=UINT16_MAX,ID_Phantom=UINT16_MAX,RespawnTime=0,m_tSpawnID=UINT16_MAX;
    xrClientData* owner{};std::vector<u16> children;Flags s_flags;bool m_bALifeControl=true;
};
struct CSE_ALifeCreatureActor:CSE_Abstract{
    explicit CSE_ALifeCreatureActor(const char*){m_flags.set(flCanSave,true);}
    enum{flCanSave=1<<9};Flags m_flags;bool m_bDirectControl=true;void* m_alife_simulator{};
    std::uint32_t m_story_id=INVALID_STORY_ID,m_spawn_story_id=INVALID_SPAWN_STORY_ID;
    bool alive=true;bool g_Alive()const{return alive;}
    virtual bool can_save()const{return true;}virtual void spawn_supplies(){}
};
struct xrClientData{int ID=1;CSE_Abstract* owner{};struct{bool bLocal=true,bConnected=true;}flags;};
struct xrServer{
    xrClientData* host{};std::map<u16,CSE_Abstract*> rows;
    auto GetServerClient(){return host;}auto ID_to_client(int id){return host&&host->ID==id?host:nullptr;}
    CSE_Abstract* ID_to_entity(u16 id){auto it=rows.find(id);return it==rows.end()?nullptr:it->second;}
};
struct Sim{
    struct{CSE_ALifeCreatureActor* story{};auto actor(){return story;}}g;
    struct{std::map<u16,CSE_Abstract*> rows;CSE_Abstract* object(u16 i,bool){auto it=rows.find(i);return it==rows.end()?nullptr:it->second;}}reg;
    auto& objects(){return reg;}auto& graph(){return g;}
};
struct Ai{Sim* s{};auto get_alife(){return s;}auto& alife(){return *s;}}fakeAi;
inline Ai& ai(){return fakeAi;}
struct CActor{u16 id{};auto ID(){return id;}bool getReady(){return true;}bool getDestroy(){return false;}}*g_actor{};
struct Scene{xrServer* Server{};CActor* current{};auto CurrentControlEntity(){return current;}
    struct{CActor* actor{};auto net_Find(u16 i){return actor&&actor->id==i?actor:nullptr;}}Objects;
}*g_pGameLevel{};
inline Scene& Level(){return *g_pGameLevel;}
namespace oxrmp::native{inline Endpoint* bound{};inline std::uint64_t generation=1;
inline companion::Authority companion_authority()noexcept{return {bound,generation,bound?bound->ground_generation():0};}
inline bool is_host(){return true;}inline bool shared_campaign(){return true;}}
#include "../adapters/openxray16/companion_native_body.inc"
struct World {
    Sim sim;CSE_ALifeCreatureActor story{"actor"};CActor front;CSE_Abstract item;xrClientData host,wrong;xrServer server;Scene scene;
    World(){
        server.host=&host;host.owner=&story;story.ID=front.id=0;story.owner=&host;story.s_flags.set(M_SPAWN_OBJECT_ASPLAYER,true);
        server.rows[0]=sim.reg.rows[0]=&story;sim.g.story=&story;fakeAi.s=&sim;
        scene.current=scene.Objects.actor=g_actor=&front;scene.Server=&server;g_pGameLevel=&scene;
    }
    std::unique_ptr<oxrmp::companion_native::TransientActor> make(u16 id){
        auto c=std::make_unique<oxrmp::companion_native::TransientActor>();c->ID=id;c->owner=&host;server.rows[id]=c.get();return c;
    }
};
