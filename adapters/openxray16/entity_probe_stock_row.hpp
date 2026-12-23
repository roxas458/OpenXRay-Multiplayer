#pragma once
#include "registry_origin.hpp"
#include "host_stalker_projection.hpp"
#include "oxrmp/entity_probe.hpp"
namespace oxrmp::stock_probe {
inline std::optional<entity_probe::Stalker> pack_row(const host_stalker::Record& r,const registry_origin::Bound& b){
    const auto& id=b.origin;
    if(!b.scope.valid()||!registry_origin::valid(id)||id.kind!=AgentKind::stalker||r.entity!=id.server||
       r.source.epoch!=b.scope.base.epoch||r.source.revision!=b.scope.base.generation||
       r.source.graph_guid!=b.scope.world.graph||r.section.back()!=0||id.section!=r.section.data())return {};
    entity_probe::Stalker s;s.ordinal=id.ordinal;s.entity=id.server;s.spawn=id.spawn;s.class_id=id.class_id;
    s.graph=r.graph;s.node=r.node;s.level=r.source.level;s.section=id.section;
    s.values={r.x,r.y,r.z,r.body_yaw,r.look_yaw,r.look_pitch,r.look_roll,r.health};
    return entity_probe::valid(s)?std::optional<entity_probe::Stalker>(std::move(s)):std::nullopt;
}
}
