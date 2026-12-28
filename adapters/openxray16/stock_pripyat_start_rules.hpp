#pragma once
#include <string_view>
// Exact original native NPC-start conversations, not menu actor topics.
// Stock patrol scripts set the current CAI_PhraseDialogManager start ID.
namespace oxrmp::stock_pripyat_start {
inline constexpr char mission[]="pri_a17_military_base_commander_task_dialog", gauss[]="pri_a17_got_gauss";
inline constexpr char mission_done[]="pri_a17_military_base_commander_task_dialog_end";
inline constexpr char recon_done[]="pri_a17_military_recon_squad_ambush_dialog_end";
inline constexpr char got_gauss[]="pri_a17_actor_bring_gauss_rifle";
inline constexpr char told[]="pri_a17_told_about_operation";
inline constexpr char evacuation[]="pri_a17_military_colonel_kovalski_evacuation_start";
inline constexpr char evacuation_ready[]="pri_a17_military_colonel_kovalski_evacuation_ready";
inline constexpr char instructions[]="pri_a28_colonel_instructions_sound_end", ready[]="pri_a28_update_task_tell_kovalski_when_ready";
inline constexpr char supplies[]="pri_a28_supply_done", cover[]="pri_a28_update_task_cover_strelok_dialog";
inline bool topic(std::string_view id)noexcept{return id==mission||id==gauss||id==evacuation;}

}
