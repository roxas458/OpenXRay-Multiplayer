// Unit seams only for engine role and independent birth verifier.
// Real implementation is compiled in the separate pinned full-TU check.
#include <cassert>
#include <initializer_list>
#include <cstdint>
#include <cstdio>
#include <thread>
#include <utility>
struct IGameObject{
    bool local=false,dead=false,ready=true;unsigned id=12;
    bool Remote()const{return !local;}bool Local()const{return local;}bool getDestroy()const{return dead;}
    bool getReady()const{return ready;}unsigned ID()const{return id;}
};
enum { eGameIDSingle, CLSID_AI_STALKER=2 };
struct Game {int type=eGameIDSingle;int Type()const{return type;}} game;
struct LevelFixture{
    bool Server=false,demo=false,client=true;Game* game=nullptr;IGameObject* self=nullptr,*view=nullptr;
    struct ObjectsFixture{IGameObject* obj=nullptr;IGameObject* net_Find(unsigned id)const{return obj&&obj->ID()==id?obj:nullptr;}}Objects;
    IGameObject* CurrentEntity()const{return self;}IGameObject* CurrentViewEntity()const{return view;}
    bool IsDemoPlayStarted()const{return demo;}bool IsClient()const{return client;}
}*g_pGameLevel=nullptr,levelFixture;
LevelFixture& Level(){return *g_pGameLevel;}
struct AI {bool alife=false;bool get_alife()const{return alife;}} aiFixture,*g_ai_space=nullptr;
AI& ai(){return *g_ai_space;}
namespace oxrmp{
struct Endpoint{unsigned peer=2;};
enum class AgentKind {stalker,mutant};
namespace registry_origin{struct Bound{struct{AgentKind kind=AgentKind::stalker;unsigned class_id=CLSID_AI_STALKER;}origin;};}
namespace bootstrap{struct Token{unsigned serial=5;};}
namespace remote_scene{struct Evidence{unsigned birth=4;};unsigned expected=4;
bool matches(const Evidence& e,Endpoint& peer,const bootstrap::Token& t,const registry_origin::Bound&,const IGameObject&)noexcept{
    return e.birth==expected&&peer.peer==2&&t.serial==5;
}}
}
/* EXACT NATIVE SCOPE */
int main(){
    using namespace oxrmp;IGameObject target,other;game.type=eGameIDSingle;
    g_pGameLevel=&levelFixture;g_ai_space=&aiFixture;levelFixture.Objects.obj=&target;levelFixture.game=&game;
    Endpoint peer;remote_scene::Evidence proof;registry_origin::Bound origin;bootstrap::Token token;
    assert(!remote_tick::suppress(target));
    {remote_tick::Scope scope(peer,proof,token,origin,target);
        assert(remote_tick::suppress(target)&&!remote_tick::suppress(other));
        bool worker=false;std::thread th([&]{worker=remote_tick::suppress(target);});th.join();assert(!worker);
        {auto wrong=proof;wrong.birth++;remote_tick::Scope nested(peer,wrong,token,origin,target);assert(!remote_tick::suppress(target));}
        assert(remote_tick::suppress(target));
        for(auto* flag:{&levelFixture.Server,&levelFixture.demo,&target.local,&target.dead,&aiFixture.alife}){
            *flag=true;assert(!remote_tick::suppress(target));*flag=false;
        }
        game.type=9;assert(!remote_tick::suppress(target));game.type=eGameIDSingle;
        levelFixture.self=&target;assert(!remote_tick::suppress(target));levelFixture.self=nullptr;
        levelFixture.view=&target;assert(!remote_tick::suppress(target));levelFixture.view=nullptr;
        levelFixture.Objects.obj=&other;assert(!remote_tick::suppress(target));levelFixture.Objects.obj=&target;
        target.ready=false;assert(!remote_tick::suppress(target));target.ready=true;
        peer.peer=7;assert(!remote_tick::suppress(target));peer.peer=2;
        ++remote_scene::expected;assert(!remote_tick::suppress(target));--remote_scene::expected;
    }
    assert(!remote_tick::suppress(target));puts("REMOTE_NATIVE_SCOPE_ROLE_AND_THREAD_OK");
}
