#pragma once
#include <cstdint>
#include <string>
class CActor;
class CGameFont;
class CGameObject;
class IUIShader;
namespace oxrmp::runtime {
// Implemented in the patched Level.cpp translation unit only.
void frame(CActor*,const char*);
void campaign_destroyed(std::uint16_t id) noexcept;
void draw_campaign();
void pick_peer_target(float stock_range);
bool draw_peer_target(CGameFont*,std::uint32_t color);
bool host_name(CGameObject* object,CGameFont* font,std::string& display);
void draw_journal(IUIShader&);
bool journal_key(int scancode,bool left_alt);
bool journal_open();
bool journal_hold(int key);
bool journal_release(int key);
void journal_blur();
void talk_scene_seen() noexcept;
std::uint64_t talk_agent(std::uint16_t local) noexcept;
bool talk_shortcut(unsigned row);
void talk_input_blur() noexcept;
bool campaign_actions_blocked() noexcept;
// Local host Lua query: -1 unavailable; 0 outside; 1 host+guest both inside.
int party_restrictor_status(std::uint32_t id) noexcept;
// Local authored emission manager only; -2 recovery, -1 unavailable, 0 sheltered, 1 applied.
int scripted_emission_health_pulse(double restrictor,double serial,double loss) noexcept;
bool campaign_loot_passive_seal() noexcept;
bool campaign_guest() noexcept;
bool campaign_guest_use(CActor*);
bool campaign_talk_access(std::uint16_t local,bool unique=true);
bool open_party_task_list();
bool guest_invite_talk(CActor*);
bool host_accept_talk();
bool host_recovery_key() noexcept;
void route_level_birth(const void* scene) noexcept;
void shutdown(const void* scene=nullptr,bool retiring=false) noexcept;
}
