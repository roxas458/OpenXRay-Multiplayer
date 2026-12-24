#pragma once
namespace oxrmp::item_script_policy {
// No calls into Lua. Pinned stock UIActorMenuInventory.cpp looks up both sets
// of use1..4 keys; a section can have a script action without a live binder.
// custom_data can supply spawn INI through CSE_Abstract before net_Spawn.
// Read the effective local section, including inherited LTX keys. Unknown
// settings/section never establishes an ordinary item.
template<class Settings> bool protected_section(const Settings* cfg,const char* section){
    if(!cfg||!section||!*section||!cfg->section_exist(section))return true;
    static constexpr const char* keys[]={"script_binding","custom_data",
        "use1_functor","use2_functor","use3_functor","use4_functor",
        "use1_action_functor","use2_action_functor","use3_action_functor","use4_action_functor"};
    for(auto key:keys)if(cfg->line_exist(section,key))return true;
    return false;
}
}
