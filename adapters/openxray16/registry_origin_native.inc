// Included exactly once in pinned alife_object_registry.cpp (xrGame).
#include "registry_origin_runtime.inc"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "GameObject.h"
#include "Level.h"
namespace oxrmp::origin {
namespace detail {
inline std::optional<registry_origin::Row> describe(CSE_ALifeDynamicObject* o,std::uint32_t i){
    if(!o||o->ID==UINT16_MAX||o->ID_Parent!=UINT16_MAX||o->m_story_id!=UINT32_MAX)return {};
    AgentKind kind;
    if(smart_cast<CSE_ALifeHumanStalker*>(o))kind=AgentKind::stalker;
    else if(smart_cast<CSE_ALifeMonsterBase*>(o))kind=AgentKind::mutant;
    else return {};
    return registry_origin::Row{i,o->ID,o->m_tSpawnID,kind,o->m_tClassID,o->s_name.c_str()?o->s_name.c_str():""};
}
inline void row(const CALifeObjectRegistry* registry,CSE_ALifeDynamicObject* o,std::uint32_t i,Phase p)noexcept{
    if(!local_serial)return;
    append(registry,o?o->ID:UINT16_MAX,i,p,[&]{return describe(o,i);});
}
}
std::optional<Inspection> inspect(const registry_origin::Scope& expected,CGameObject& obj) noexcept {
    if(!detail::watching.load()||!g_pGameLevel||obj.getDestroy()||!obj.getReady()||
       obj.story_id()!=UINT32_MAX||Level().Objects.net_Find(obj.ID())!=&obj)return {};
    try{
        AgentKind kind;
        if(obj.cast_stalker())kind=AgentKind::stalker;
        else if(obj.cast_base_monster())kind=AgentKind::mutant;
        else return {};
        // No main-thread traversal of the potentially parallel ALife registry.
        // The serialized registry lifetime is fenced by its own remove/reset and
        // remove-online hooks; the owner thread resolves only its CURRENT scene.
        if(auto match=detail::scene(expected,obj.ID(),kind,obj.GetClassId(),obj.cNameSect().c_str()))
            return Inspection{std::move(*match),!!obj.Local()};
    }catch(...){}
    return {};
}
}

#include "entity_probe_native.inc"
