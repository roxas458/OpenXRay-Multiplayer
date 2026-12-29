#pragma once
// Local diagnostic only. Candidate names are not evidence of stock sleep:
// their mounted bytes must be examined before a shared sleep callback exists.
#include "surge_source_export_native.hpp"

namespace oxrmp::sleep_source_export {
using namespace oxrmp::surge_source_export;
// Different CoP installations/mods may expose different names. Do not fetch
// assets or execute any of these scripts. Never accept a path from the console.
constexpr std::array<Resource,12> candidates{{
    {"$game_scripts$","sleep_manager.script","sleep_manager.script"},
    {"$game_scripts$","ui_sleep_dialog.script","ui_sleep_dialog.script"},
    {"$game_scripts$","ui_sleep.script","ui_sleep.script"},
    {"$game_scripts$","sleep.script","sleep.script"},
    {"$game_scripts$","xr_sleeper.script","xr_sleeper.script"},
    // Candidate found by name in a supplied configuration only; not a
    // claim of a clean original script or authority to execute it.
    {"$game_scripts$","xr_effects.script","xr_effects.script"},
    {"$game_config$","misc\\sleep_manager.ltx","sleep_manager.ltx"},
    {"$game_config$","misc\\sleep.ltx","sleep.ltx"},
    {"$game_config$","ui\\game_tutorials.xml","game_tutorials.xml"},
    {"$game_config$","scripts\\sr_sleep.ltx","sr_sleep.ltx"},
    {"$game_config$","scripts\\pripyat\\pri_a16_sr_sleep.ltx","pri_a16_sr_sleep.ltx"},
    {"$game_config$","ui\\ui_sleep_dialog.xml","ui_sleep_dialog.xml"}
}};
constexpr std::size_t max_total=8u*1024u*1024u;

inline void run() noexcept {
    try {
        if(g_pGameLevel||GEnv.isDedicatedServer||!CallOfPripyatMode||!xr_FS||
           !FS.m_Flags.test(CLocatorAPI::flReady)||
           FS.m_Flags.test(CLocatorAPI::flBuildCopy)||
           FS.m_Flags.test(CLocatorAPI::flNeedRescan)){
            Msg("! OXRMP sleep diagnostic: use the cold local CoP main menu with a ready VFS.");return;
        }
        // Resolve only fixed candidates via the same bounded archive reader
        // as the surge diagnostic. Missing files are expected in some versions.
        std::vector<std::pair<const Resource*,surge_source_export::Bytes>> contents;
        std::size_t total=0;
        for(const auto& candidate:candidates){
            auto value=read_resource(candidate);
            if(!value)continue;
            if(value->size()>max_total-total){
                Msg("! OXRMP sleep diagnostic: candidate size limit, nothing exported.");return;
            }
            total+=value->size();
            contents.emplace_back(&candidate,std::move(*value));
        }
        if(contents.empty()){
            Msg("! OXRMP sleep diagnostic: none of the fixed mounted sleep candidates were found/readable; no output created.");
            return;
        }
        string_path output{};
        if(!FS.path_exist("$app_data_root$")||!FS.update_path(output,"$app_data_root$","oxrmp-sleep-source",false)){
            Msg("! OXRMP sleep diagnostic: no local app-data directory.");return;
        }
        std::string spelling=output;
#if !defined(_WIN32)
        std::replace(spelling.begin(),spelling.end(),'\\','/');
#endif
        const auto directory=fs::absolute(fs::path(spelling)).lexically_normal();
        if(!fs::create_directory(directory)){
            Msg("! OXRMP sleep diagnostic: existing directory, will not overwrite: %s",directory.string().c_str());return;
        }
        for(const auto& [candidate,bytes]:contents){
            const auto destination=directory/candidate->leaf;
            if(!write_new(destination,bytes)||!verify_exact(destination,bytes)){
                Msg("! OXRMP sleep diagnostic: incomplete output, do not use; rename %s before retry.",directory.string().c_str());return;
            }
        }
        Msg("OXRMP sleep diagnostic: %u mounted candidates saved locally in %s",
            static_cast<unsigned>(contents.size()),directory.string().c_str());
        for(const auto& [candidate,bytes]:contents)
            Msg("OXRMP sleep diagnostic: %s %s (%u bytes)",candidate->alias,candidate->source,static_cast<unsigned>(bytes.size()));
        Msg("OXRMP sleep diagnostic: candidates only, not a confirmed sleep routine; private diagnostics, no upload.");
    } catch(...) {
        Msg("! OXRMP sleep diagnostic: failed. No complete source export confirmed; check for an incomplete local output folder.");
    }
}
}

class CCC_OXRMPExportSleepSource final : public IConsole_Command {
public:
    explicit CCC_OXRMPExportSleepSource(pcstr name):IConsole_Command(name){bEmptyArgsHandled=true;}
    void Execute(pcstr args) override {
        if(args&&*args){InvalidSyntax();return;}
        oxrmp::sleep_source_export::run();
    }
    void Save(IWriter*) override {}
};
