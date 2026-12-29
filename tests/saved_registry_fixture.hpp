#pragma once
#include "save_world_witness.hpp"
#include <cstdint>
#include <map>
#include <string>
#include <vector>
// Synthetic canonical registry metadata only. The native source hook uses
// the actual CALifeObjectRegistry map; this fixture never creates engine CSEs.
struct SavedRegistryFixtureRow {
    std::uint16_t ID{},ID_Parent=UINT16_MAX,m_tSpawnID=UINT16_MAX;
    std::string s_name;
    std::vector<std::uint16_t> children;
    bool saveable=true,redundant_root=false;
    mutable unsigned save_calls{},redundant_calls{};
    std::string alias;
    struct Vec {float x{},y{},z{};} o_Position,o_Angle;
    bool creature=false;
    const char* name_replace()const noexcept{return alias.c_str();}
    SavedRegistryFixtureRow* cast_creature_abstract()noexcept{return creature?this:nullptr;}
    bool can_save()const noexcept{++save_calls;return saveable;}
    bool redundant()const noexcept{++redundant_calls;return redundant_root;}
};
using SavedRegistryFixture=std::map<std::uint16_t,SavedRegistryFixtureRow*>;
// Exercise observations of the exact root/child/original call order. The
// native source oracle independently checks these are inserted into the
// pinned real writer, not a second invocation of its Lua virtuals.
inline void visit_stock_fixture(oxrmp::save_world_witness::Writer& w,const void* owner,SavedRegistryFixtureRow& row,
                                const SavedRegistryFixture& registry){
    const auto instance=reinterpret_cast<std::uintptr_t>(&row);
    w.object_enter(owner,row.ID,instance);
    for(const auto id:row.children){
        const auto child=registry.find(id);
        if(child==registry.end()){w.child_save(owner,row.ID,instance,id,0,false);continue;}
        const bool save=child->second->can_save();
        w.child_save(owner,row.ID,instance,id,reinterpret_cast<std::uintptr_t>(child->second),save);
        if(save)visit_stock_fixture(w,owner,*child->second,registry);
    }
}
inline void observe_stock_fixture(oxrmp::save_world_witness::Writer& w,const void* owner,const SavedRegistryFixture& registry){
    for(const auto& item:registry){
        auto& row=*item.second;
        const auto instance=reinterpret_cast<std::uintptr_t>(&row);
        const bool save=row.can_save();w.root_save(owner,row.ID,instance,save);if(!save)continue;
        const bool redundant=row.redundant();w.root_redundant(owner,row.ID,instance,redundant);
        if(!redundant&&row.ID_Parent==UINT16_MAX)visit_stock_fixture(w,owner,row,registry);
    }
}
