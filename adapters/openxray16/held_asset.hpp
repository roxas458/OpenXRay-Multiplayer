#pragma once
#include "held_attachment.hpp"
#include "oxrmp/appearance.hpp"
#include "oxrmp/equipment.hpp"
#include "xrCore/xr_ini.h"
#include <array>
#include <chrono>
#include <map>
#include <optional>
#include <string>
namespace oxrmp::held {
// This index is exclusively an index over local game configs, never an asset path from a packet.
struct Catalog {
    const CInifile* settings=nullptr; std::string actor; std::map<std::uint64_t,std::string> sections;
    std::array<std::string,3> anchors;
    void configure(const CInifile* ini,const char* actor_section) {
        if(ini==settings && actor==(actor_section?actor_section:"")) return;
        *this=Catalog{}; settings=ini; if(!ini || !actor_section || !section_id(actor_section)) return;
        actor=actor_section; if(!ini->section_exist(actor.c_str()) || ini->sections().size()>32768) return;
        for(unsigned i=0;i<3;++i) {
            const auto key="weapon_bone"+std::to_string(i);
            if(ini->line_exist(actor.c_str(),key.c_str())) {
                const auto* name=ini->r_string(actor.c_str(),key.c_str()); if(name && *name) anchors[i]=name;
            }
        }
        for(const auto* local:ini->sections()) {
            if(!local || !local->Name.c_str()) continue;
            const auto* name=local->Name.c_str(); const auto id=section_id(name); if(!id) continue;
            const auto result=sections.emplace(id,name);
            if(!result.second && result.first->second!=name) result.first->second.clear();
        }
    }
};
// Stock CWeapon::UpdateXForm replaces the two-handed support bone with
// its right auxiliary while the actual weapon is reloading.
inline unsigned support_anchor(bool one_hand,bool stock_reload) noexcept{return one_hand||stock_reload?2u:1u;}
struct Asset {std::string mesh; Fmatrix offset{};std::optional<Fmatrix> strap_offset{}; unsigned slot=0; bool one_hand=false; std::array<int,3> addon_status{};};
template<class Installed> inline bool resolve(const Catalog& c,std::uint64_t id,Asset& out,Installed installed) {
    const auto it=c.sections.find(id);
    if(!id || it==c.sections.end() || it->second.empty() || !c.settings) return false;
    const auto* local=it->second.c_str(); const auto& ini=*c.settings;
    for(const char* field:{"class","hud","visual","position","orientation","hand_dependence"})
        if(!ini.line_exist(local,field)) return false;
    const auto* hud=ini.r_string(local,"hud"); if(!hud || !*hud || !ini.section_exist(hud)) return false;
    const auto* mesh=ini.r_string(local,"visual"); out.mesh=normalize_model(mesh?mesh:"");
    if(out.mesh.empty()) return false;
    if(!installed(out.mesh)) return false;
    auto rot=ini.r_fvector3(local,"orientation");const auto pos=ini.r_fvector3(local,"position");
    if(!finite_vector(rot)||!finite_vector(pos)) return false;
    rot.mul(PI/180.f); out.offset.setHPB(rot.x,rot.y,rot.z); out.offset.translate_over(pos);
    out.strap_offset.reset();
    if(ini.line_exist(local,"strap_bone0")&&ini.line_exist(local,"strap_bone1")&&
       ini.line_exist(local,"strap_position")&&ini.line_exist(local,"strap_orientation")){
        const auto* first=ini.r_string(local,"strap_bone0");const auto* second=ini.r_string(local,"strap_bone1");
        auto angles=ini.r_fvector3(local,"strap_orientation");const auto anchor=ini.r_fvector3(local,"strap_position");
        if(first&&*first&&second&&*second&&finite_vector(angles)&&finite_vector(anchor)){
            Fmatrix loaded;angles.mul(PI/180.f);loaded.setHPB(angles.x,angles.y,angles.z);loaded.translate_over(anchor);
            if(finite_matrix(loaded))out.strap_offset=loaded;
        }
    }
    out.one_hand=ini.r_s32(local,"hand_dependence")==1;
    int slot=ini.line_exist(local,"animation_slot")?ini.r_s32(local,"animation_slot"):0;
    out.slot=(slot>0 && slot<=13)?static_cast<unsigned>(slot):0;
    const char* keys[]={"scope_status","silencer_status","grenade_launcher_status"};
    for(unsigned i=0;i<3;++i) out.addon_status[i]=ini.line_exist(local,keys[i])?ini.r_s32(local,keys[i]):0;
    return finite_matrix(out.offset);
}
}
