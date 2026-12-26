#pragma once
#include "typed_stock_quest.hpp"
#include "xrUICore/XML/xrUIXmlParser.h"

namespace oxrmp::typed_stock_quest::marker {
struct MapSpotRecipe{
    const void* node{};unsigned groups{},visuals{};
    std::array<std::string,12> references{};
    std::array<const void*,12> nodes{};
    std::string hint;bool store{},no_offline{};
};
inline std::optional<MapSpotRecipe> map_spot_recipe(const CUIXml& xml,const std::string& type){
    const auto xml_root=xml.GetRoot();
    if(xml.IsErrored()||!xml_root||(xml.GetLocalRoot()&&xml.GetLocalRoot()!=xml_root)||!id(type)||type.find(':')!=std::string::npos||xml.GetNodesNum(xml_root,type.c_str())!=1)return {};
    const auto node=xml.NavigateToNode(xml_root,type.c_str(),0);if(!node)return {};
    const auto* ttl=xml.ReadAttrib(node,"ttl",nullptr);
    if((ttl&&std::string_view(ttl)!="0")||xml.ReadAttrib(node,"pos_to_actor",nullptr))return {};
    MapSpotRecipe recipe;recipe.node=node;
    const auto* hint=xml.ReadAttrib(node,"hint","no hint");if(!hint)return {};
    recipe.hint=hint;recipe.store=xml.ReadAttrib(node,"store",nullptr)!=nullptr;recipe.no_offline=xml.ReadAttrib(node,"no_offline",nullptr)!=nullptr;
    // These are ALL template paths used by stock CMapLocation::LoadSpot
    // and its stock lazy active/inactive border constructor. Alias types
    // can safely share the same actual layout without replacing their own
    // distinct stock hint, persistence or visibility settings.
    static constexpr std::array<const char*,3> spots{"level_map","mini_map","complex_spot"};
    static constexpr std::array<const char*,3> borders{"level_map_spot_border","mini_map_spot_border","complex_map_spot_border"};
    static constexpr std::array<const char*,4> fields{"spot","pointer","spot_a","spot_na"};
    for(std::size_t n=0;n<spots.size();++n){
        const auto count=xml.GetNodesNum(node,spots[n]);if(count>1)return {};
        if(!count)continue;
        const auto group=xml.NavigateToNode(node,spots[n],0);if(!group)return {};
        recipe.groups|=1u<<n;
        for(std::size_t j=0;j<fields.size();++j){
            const auto* ref=xml.ReadAttrib(group,fields[j],j==2?borders[n]:"");
            if(!ref||!*ref){if(j==2)return {};continue;}
            if(!id(ref))return {};
            const auto actual=xml.NavigateToNode(xml_root,ref,0);if(!actual)return {};
            recipe.references[n*4+j]=ref;recipe.nodes[n*4+j]=actual;
            if(!j)recipe.visuals|=1u<<n;
        }
    }
    return recipe.visuals?std::optional<MapSpotRecipe>(std::move(recipe)):std::nullopt;
}
inline bool same_spot_layout(const MapSpotRecipe& a,const MapSpotRecipe& b){
    return a.groups==b.groups&&a.visuals==b.visuals&&a.references==b.references&&a.nodes==b.nodes;
}
}
