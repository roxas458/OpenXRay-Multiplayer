#pragma once
#include "stock_task_party_script.hpp"
#include "stock_story_zone_script.hpp"
#include "stock_base_alarm_script.hpp"
#include "stock_smart_proximity_script.hpp"
#include "stock_squad_spawn_script.hpp"
#include "stock_corpse_cleanup_script.hpp"
#include "original_surge_task_adapter_native.hpp"

namespace oxrmp::stock_task_party {
// This native loader may run before the user chooses the cooperative menu.
// Install only in memory for the exact mounted files; the native callback
// in xrGame refuses outside a real shared host/task/role frame. Solo source
// semantics remain the original branch because the fallback is always false.
inline std::optional<std::string> installed_source(const char* path,const char* name,const char* bytes,std::size_t size)noexcept{
    try{
        if(path&&name&&bytes&&!std::strcmp(name,"xr_logic")&&size==stock_story_zone::logic.size&&xr_FS&&FS.path_exist("$game_scripts$")&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan)){
            string_path effective{};if(!FS.update_path(effective,"$game_scripts$","xr_logic.script",false)||std::strcmp(path,effective))return {};
            const std::string_view source(bytes,size);
            if(original_surge_task::fingerprint(source)!=stock_story_zone::logic.stamp||
               !original_surge_task::cop_resource("$game_scripts$","sr_idle.script",stock_story_zone::idle)||
               !original_surge_task::cop_resource("$game_scripts$","utils.script",stock_story_zone::utils))return {};
            bool installed=false;for(const auto& r:stock_story_zone::rules)installed|=original_surge_task::cop_resource("$game_config$",r.config,r.pin);
            for(const auto& r:stock_story_zone::relocation_rules)installed|=original_surge_task::cop_resource("$game_config$",r.config,r.pin);
            for(const auto& r:stock_story_zone::anomaly_rules)installed|=original_surge_task::cop_resource("$game_config$",r.config,r.pin);
            for(const auto& r:stock_story_zone::occupancy_rules)installed|=original_surge_task::cop_resource("$game_config$",r.config,r.pin);
            for(const auto& file:stock_story_zone::finale_files)installed|=original_surge_task::cop_resource("$game_config$",file.file,file.pin);
            for(const auto& file:stock_story_zone::monster_files)installed|=original_surge_task::cop_resource("$game_config$",file.config,file.pin);
            for(const auto& file:stock_story_zone::stalker_files)installed|=original_surge_task::cop_resource("$game_config$",file.config,file.pin);
            return stock_story_zone::adapt(source,crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(bytes),static_cast<u32>(size)),installed);
        }
        if(path&&name&&bytes&&!std::strcmp(name,"release_body_manager")&&size==stock_corpse_cleanup::manager.size&&xr_FS&&FS.path_exist("$game_scripts$")&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan)){
            string_path effective{};if(!FS.update_path(effective,"$game_scripts$","release_body_manager.script",false)||std::strcmp(path,effective))return {};
            const std::string_view source(bytes,size);
            return stock_corpse_cleanup::adapt(source,crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(bytes),static_cast<u32>(size)),stock_corpse_cleanup::dependencies(original_surge_task::cop_resource));
        }
        if(path&&name&&bytes&&!std::strcmp(name,"sim_squad_scripted")&&size==stock_story_zone::relocate_squad_script.size&&xr_FS&&FS.path_exist("$game_scripts$")&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan)){
            string_path effective{};if(!FS.update_path(effective,"$game_scripts$","sim_squad_scripted.script",false)||std::strcmp(path,effective))return {};
            const std::string_view source(bytes,size);
            return stock_squad_spawn::adapt(source,crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(bytes),static_cast<u32>(size)),stock_squad_spawn::dependencies(original_surge_task::cop_resource));
        }
        if(path&&name&&bytes&&!std::strcmp(name,"smart_terrain")&&size==original_surge_task::cop::cover_inputs[3].pin.size&&xr_FS&&FS.path_exist("$game_scripts$")&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan)){
            string_path effective{};if(!FS.update_path(effective,"$game_scripts$","smart_terrain.script",false)||std::strcmp(path,effective))return {};
            const std::string_view source(bytes,size);
            return stock_smart_proximity::adapt(source,crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(bytes),static_cast<u32>(size)));
        }
        if(path&&name&&bytes&&!std::strcmp(name,"smart_terrain_control")&&size==original_surge_task::cop::cover_inputs[4].pin.size&&xr_FS&&FS.path_exist("$game_scripts$")&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan)){
            string_path effective{};if(!FS.update_path(effective,"$game_scripts$","smart_terrain_control.script",false)||std::strcmp(path,effective))return {};
            const std::string_view source(bytes,size);
            if(!stock_base_alarm::dependencies_current(original_surge_task::cop_resource))return {};
            bool installed=false;for(const auto& rule:stock_base_alarm::rules)installed|=original_surge_task::cop_resource("$game_config$",rule.config,rule.pin);
            return stock_base_alarm::adapt(source,crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(bytes),static_cast<u32>(size)),installed);
        }
        if(!path||!name||!bytes||std::strcmp(name,"task_objects")||size!=objects_pin.size||!xr_FS||
           !FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
        string_path effective{};if(!FS.update_path(effective,"$game_scripts$","task_objects.script",false)||std::strcmp(path,effective))return {};
        const std::string_view source(bytes,size);
        if(original_surge_task::fingerprint(source)!=objects_pin.stamp)return {};
        for(const auto& dependency:dependencies)if(!original_surge_task::cop_resource(dependency.alias,dependency.path,dependency.pin))return {};
        return adapt(source,crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(bytes),static_cast<u32>(size)),true);
    }catch(...){return {};}
}
}
