#pragma once
#include <cstdint>
#include <string>
class CActor;
class CGameFont;
class CGameObject;
class CGameTask;
class CScriptGameObject;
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
// Actual native host menu only: keep the original Level frame/clock alive
// with current remote owners. Never changes the stock GameID or grants a
// new guest role merely because a menu is visible.
bool shared_host_pause_disabled() noexcept;
bool shared_host_menu_begin() noexcept;
bool shared_host_menu_running() noexcept;
void shared_host_menu_end() noexcept;

// Local host Lua query: -1 unavailable; 0 outside; 1 host+guest both inside.
int party_restrictor_status(double id) noexcept;
// Exact original dynamic CoP task root, its actual Lua zone and current owner frame.
bool stock_task_party_zone(CGameTask*,const char*,const CScriptGameObject*) noexcept;
bool stock_story_party_inside(const CScriptGameObject*,const CScriptGameObject*) noexcept;
bool stock_story_party_exit(const CScriptGameObject*,const CScriptGameObject*) noexcept;
double stock_smart_party_distance(double) noexcept;
bool stock_squad_spawn_near(double,double,double,double) noexcept;
double stock_corpse_party_distance(double) noexcept;
int stock_story_party_finale(const CScriptGameObject*,const CScriptGameObject*) noexcept;
int stock_task_money_due(CGameTask*,const char*,double,bool) noexcept;
// Exact original AtmosFear task-roster compatibility; read-only.
int original_surge_party_active() noexcept;
int cop_loaded_final_ready() noexcept;
void cop_phase_observed(double,bool,bool,bool,bool,bool,bool,bool) noexcept;
int cop_surge_event(const char*,double,double,bool) noexcept;
int original_surge_roster_status(const char* manifest,double nearest) noexcept;
int original_surge_telepatic_pulse(const char* manifest,double serial,double power) noexcept;
bool original_first_wave_birth(double serial,double tick,double origin,double prior,double phase) noexcept;
int original_first_wave_observation(const char* manifest,double wave,double serial,double tick,double z,double power) noexcept;
bool original_first_wave_end(double wave) noexcept;
bool original_final_wave_birth(double serial,double tick,double origin,double prior,double phase) noexcept;
int original_final_wave_observation(const char* manifest,double wave,double tick,double z) noexcept;
bool original_final_wave_end(double wave) noexcept;
// Local authored emission manager only; -2 recovery, -1 unavailable, 0 sheltered, 1 applied.
int scripted_emission_health_pulse(double restrictor,double serial,double loss) noexcept;
// Exact original bundled host sleep UI and its one actual stock clock jump.
const char* sleep_status(double hours,CGameFont* actual_font) noexcept; // original button presentation; empty means untouched Solo
int sleep_request(double hours) noexcept; // 0 wait/refused, 1 Solo, 2 managed accepted
bool sleep_time_begin(double hours) noexcept;
int sleep_clock_prepare(const void*,const void*,std::uint32_t seconds,std::uint32_t ms,std::uint64_t before) noexcept;
bool sleep_clock_applied(const void*,const void*,std::uint32_t seconds,std::uint32_t ms,std::uint64_t before,std::uint64_t after) noexcept;
bool sleep_time_end(double hours) noexcept;
void sleep_finish() noexcept;
void sleep_cancel() noexcept;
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
