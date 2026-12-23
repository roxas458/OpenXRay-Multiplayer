// Real CObjectList and CGameObject's ID/Ready/Local/Remote implementations.
// A headless, synthetic scene object supplies a private spatial DB instead of
// the game persistent/renderer; it is NOT CAI_Stalker or proof of a retail spawn.
#include "StdAfx.h"
#include "GameObject.h"
#include "xrEngine/xr_object_list.h"
#include "xrCore/Threading/TaskManager.hpp"
#include "remote_scene_book.hpp"
#include <cstdio>
namespace { ISpatial_DB& space(){static ISpatial_DB db("test scene");return db;} }
// Executable only. No level is allocated; no model, script VM or scheduler
// registration. Explicitly initialize the subset this synthetic object uses.
CGameObject::CGameObject():SpatialBase(space()),scriptBinder(this){
    Props.storage=0;Parent=nullptr;init();m_ai_obstacle=nullptr;m_callbacks=nullptr;m_ai_location=nullptr;
    m_anim_mov_ctrl=nullptr;m_story_id=UINT32_MAX;
}
CGameObject::~CGameObject()=default;
RenderableBase::~RenderableBase()=default;
using namespace oxrmp;
#define CHECK(v) do{if(!(v)){std::fprintf(stderr,"native registry line %d: %s\n",__LINE__,#v);return 1;}}while(false)
int run(){
    TaskScheduler=xr_make_unique<TaskManager>();
    namespace d=remote_scene::detail;
    CObjectList list;
    CGameObject fixture,other;
    fixture.setID(24);fixture.setLocal(false);fixture.setReady(true);
    other.setID(24);other.setLocal(true);other.setReady(true);
    IGameObject* tracked=&fixture;IGameObject* unrelated=&other;
    CHECK(tracked->Remote()&&!tracked->Local()&&tracked->getReady());
    CHECK(unrelated->Local()&&!unrelated->Remote()&&unrelated->getReady());
    int level{},channel{},source{};
    lifetime::Owner link,source_owner;
    registry_origin::Scope base{{{1,2},{3,4}},{8,9},{103,87,97,1024,3}};
    registry_origin::Bound key{base,{4,24,17,AgentKind::stalker,111,"fixture_stalker"}};
    const d::Scope scope{{81,103,2,14},key,&channel,&level,&list,24,0,1,link.mark()};
    d::Book b;
    // A real preexisting object is never replaced or deleted by the observer.
    list.net_Register(unrelated);
    CHECK(!b.expect(scope,&source,list.net_Find(24),source_owner.mark())&&list.net_Find(24)==unrelated);
    list.net_Unregister(unrelated);CHECK(!list.net_Find(24));
    CHECK(b.expect(scope,&source,list.net_Find(24),source_owner.mark()));
    b.created(&list,&source,tracked,list.net_Find(24));b.before(&list,24,&source,tracked,list.net_Find(24));
    list.net_Register(tracked);b.after(&list,24,tracked,list.net_Find(24));CHECK(!b.evidence());
    b.completed(&list,&source,tracked,list.net_Find(24),tracked->Remote()&&tracked->getReady());
    auto e=b.evidence();CHECK(e&&b.matches(*e,scope,tracked,list.net_Find(24),true));
    CHECK(!b.matches(*e,scope,unrelated,list.net_Find(24),true));
    auto other_scope=scope;other_scope.origin.scope.base.receipt++;CHECK(!b.matches(*e,other_scope,tracked,list.net_Find(24),true));
    CHECK(list.net_Find(24)==tracked);b.unregistering(&list,24,tracked);list.net_Unregister(tracked);CHECK(!list.net_Find(24));
    list.net_Register(unrelated);CHECK(!b.matches(*e,scope,unrelated,list.net_Find(24),true));
    CHECK(!b.expect(scope,&source,list.net_Find(24),source_owner.mark())&&list.net_Find(24)==unrelated);
    list.net_Unregister(unrelated);
    // Even the SAME pointer re-registered in the SAME slot has a new life.
    list.net_Register(tracked);CHECK(!b.matches(*e,scope,tracked,list.net_Find(24),true));
    list.net_Unregister(tracked);b.level_gone(&level);
    CHECK(!b.evidence()&&b.expect(scope,&source,list.net_Find(24),source_owner.mark()));
    b.created(&list,&source,tracked,nullptr);b.before(&list,24,&source,tracked,nullptr);
    list.net_Register(tracked);b.after(&list,24,tracked,list.net_Find(24));source_owner.retire();
    b.completed(&list,&source,tracked,list.net_Find(24),true);CHECK(!b.evidence());list.net_Unregister(tracked);
    std::puts("native CObjectList: stock register/find/unregister, preoccupied slot untouched, same-pointer/ID reuse rejected; no retail CAI or spawn");
    return 0;
}
int main(){Memory._initialize();const int rc=run();TaskScheduler.reset();Memory._destroy();return rc;}
