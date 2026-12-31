#pragma once
#include "bounded_format.hpp"
#include "join_trace.hpp"
// Only Level.cpp includes this implementation. Level_network.cpp sees the API
// declarations, avoiding a second compilation of every engine-specific header.
#include "runtime_api.hpp"
#include "entity_probe_hooks.hpp"
#include "menu_session.hpp"
#include "campaign_world.hpp"
#include "Actor.h"
#include "Inventory.h"
#include "inventory_item.h"
#include "HudItem.h"
#include "Weapon.h"
#include "CustomDetector.h"
#include "Torch.h"
#include "xrServerEntities/inventory_space.h"
#include "Level.h"
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
#include "GamePersistent.h"
#endif
#include "xrEngine/CameraBase.h"
#include "visual_proxy.hpp"
#include "world_binding.hpp"
#include "campaign_native.hpp"
#include "dialogue_runtime.hpp"
#include "journal_runtime.hpp"
#include "handoff_item.hpp"
#include "party_reserve_native.hpp"
#include "native_inventory.hpp"
#include "coop_peer_view.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include "checkpoint_runtime.inc"
#include "ground_loot_native.inc"
#include "environment_native.hpp"
#include "peer_label_native.hpp"
#include "personal_native.hpp"
#include "companion_native.hpp" // compiled stock preflight; intentionally no factory or gameplay hook
#include "stock_quest_native.inc"
#include "resident_actor.hpp"
#include "pending_resident_actor.hpp"
#include "native_guest_host_runtime.hpp"
#include "managed_ai_attention_native.hpp"
#include "managed_alife_proximity.hpp"
#include "managed_stalker_contact_native.hpp"
#include "managed_projectile_native.hpp"
#include "managed_zone_native.hpp"
#include "managed_artifact_native.hpp"
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
#include "remote_checkpoint_host.hpp"
#endif
#include "managed_shelter_native.hpp"
#include "stock_task_party_native.hpp"
#include "stock_story_zone_native.hpp"
#include "stock_finale_zone_native.hpp"
#include "stock_task_grant_native.inc"
#include "native_combat_capture.hpp"
#include "peer_identity_native.hpp"
#include "native_npc_perception_capture.hpp"
#include "pending_inventory_native.inc"
#include "pending_observer_quest_native.inc"
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
#include "typed_stock_native.inc"
#endif
#include "stock_route_autosave_native.inc"
#include "managed_sleep_native.hpp"
#include "host_ruck_transfer_ui.hpp"
namespace oxrmp::host_transfer_ui {
std::vector<Target> targets(CInventoryItem& item)noexcept{
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    try{return native_guest_host_runtime::remote_pending::native_owner().stock_menu_targets(item);}catch(...){return {};}
#else
    (void)item;return {};
#endif
}
bool stage(CInventoryItem& item,const Target& target,std::uint64_t cookie,bool ru)noexcept{
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    try{return native_guest_host_runtime::remote_pending::native_owner().stage_stock_menu_transfer(item,target,cookie,ru);}catch(...){return false;}
#else
    (void)item;(void)target;(void)cookie;(void)ru;return false;
#endif
}
}
namespace oxrmp::runtime {
namespace {
bool local_bound=false, faulted=false;
u16 local_id=u16(-1);
using FrameClock=std::chrono::steady_clock;
FrameClock::time_point last_valid{}, last_frame_report{}, last_visual_error{};
bool background_override=false, background_activity=false;
void set_background_activity(bool enabled) noexcept {
    if(background_activity==enabled)return;
    if(enabled) {
        if(!psDeviceFlags.test(rsAlwaysActive)) {
            psDeviceFlags.set(rsAlwaysActive,true);
            background_override=true;
        }
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        Device.OXRMP_SetCoopBackground(true);
        // No synthetic focus event or seqAppActivate broadcast. The
        // exact stock implementation consumes only its prior focus-owned
        // pause; its bRestorePause preserves a manual stock pause.
        if(auto* persistent=dynamic_cast<CGamePersistent*>(g_pGamePersistent))
            persistent->CGamePersistent::OnAppActivate();
#endif
    }else{
        if(background_override) {
            psDeviceFlags.set(rsAlwaysActive,false);
            background_override=false;
        }
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        Device.OXRMP_SetCoopBackground(false);
#endif
    }
    background_activity=enabled;
}
void update_background_presentation()noexcept{
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    // A real participant may need the host's current stock visual palette
    // even while its own window is minimized. Only a proven empty host
    // uses the lighter hidden/15 Hz presentation path (not owner ticks).
    if(!background_activity||Device.b_is_InFocus)return; // foreground preserves stock presentation
    try{
        const bool required=!native::is_host()||!native::shared_campaign()||
#if defined(OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE)
            !native_guest_host_runtime::runtime().idle()||
#endif
            native_guest_host_runtime::remote_manual_load_required()||!native::sync_members().empty();
        Device.OXRMP_RequireCoopPresentation(required);
    }catch(...){Device.OXRMP_RequireCoopPresentation(true);}
#endif
}
struct LiveHostMenu {std::uint64_t scene{},epoch{};std::uint32_t world{};};
LiveHostMenu live_host_menu; // value-only actual scene and native owner generation

unsigned frames=0;
bool playtest_enabled() {
    const char* mode=menu_session::launch_value("OXRMP_MODE");
    return mode && (std::strcmp(mode,"host")==0 || std::strcmp(mode,"client")==0);
}
void diagnostic(const char* line);
[[maybe_unused]] const bool join_trace_ready=(join_trace::sink=&diagnostic,true);
void diagnostic(const char* line) {
    Msg("%s",line);
    // Independent per-launch file, even if both copies share engine log paths.
    try {
        if(const char* path=std::getenv("OXRMP_DIAGNOSTIC_LOG")) {
            std::ofstream out(path,std::ios::app);
            if(out) out << line << '\n';
        }
    } catch(...) {}
}
void clear_components() {
    managed_alife_proximity::clear();
    host_checkpoint_map::clear();
    native::clear_native_shelter_contacts();
    managed_zone_native::clear();
    managed_projectile_native::clear();
    managed_ai_attention_native::clear();
    managed_stalker_contact_native::clear();
    native_guest_host_runtime::close();
    resident::live().clear();
    resident::pending_residents().clear();native::publish_observer_scene({});
    ground_native::clear();
    environment_native::clear();
    peer_label::clear();
    peer_view::mailbox().publish({});
    journal_runtime::clear();
    clear_dialogue();
    campaign_native::clear();
    world_native::clear();
    visual::clear();
}
}
bool shared_host_pause_disabled() noexcept{
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    // Includes actual pending/retiring native rows; their custody must not
    // be silently detached by a host-local pause while a vote is possible.
    return CallOfPripyatMode&&party_rollback::menu_host_package_requested()&&!dropin_local::opt_in()&&
        native::is_host()&&native::shared_campaign()&&g_pGameLevel&&Level().Server&&
        native_guest_host_runtime::remote_manual_load_required();
#else
    return false;
#endif
}
bool shared_host_menu_begin() noexcept{
    live_host_menu={};
    const auto refuse=[]()noexcept{
        try{native::talk_local(journal_view::tr(dialogue_hud::russian(),
            "Wait for the current cooperative transaction before opening the menu.",
            u8"Дождитесь завершения текущего действия кооператива перед открытием меню."));}catch(...){}
        return false;
    };
    try{
        if(!shared_host_pause_disabled()||Device.Paused()||!g_pGameLevel||!Level().bReady||!g_actor||!g_actor->getReady()||
           g_actor->getDestroy()||!g_actor->g_Alive()||Level().CurrentControlEntity()!=g_actor||!Level().IsServer()||
           !IsGameTypeSingle()||!psNET_direct_connect||native::ordinary_host_pending())return refuse();
        const auto authority=native::companion_authority();const auto history=private_route_native::scene_serial(&Level());
        const auto both=party_rollback::host_live_package_proof();
        if(!authority.open()||!history||!both||(!both->proof.data)||both->package.base.epoch!=authority.session||
           both->package.base.level!=native::campaign_level()||both->proof.data->party.actor!=g_actor->ID())return refuse();
        // Exact actual host's own ordinary stock input, not a guest or
        // fabricated movement/health state. The original dialog holder
        // also releases zoom/fire when its stock Main Menu becomes visible.
        g_actor->StopAnyMove();
        live_host_menu={history,authority.session,authority.world};return true;
    }catch(...){live_host_menu={};return refuse();}
}
bool shared_host_menu_running() noexcept{
    if(!live_host_menu.scene||Device.Paused()||!g_pGameLevel||!Level().bReady||!Level().Server||
       !g_pGamePersistent||!g_pGamePersistent->IsMainMenuActive())return false;
    const auto authority=native::companion_authority();
    // Only the same actual native source opened this live menu. No old
    // scene, endpoint/world generation or local pause can borrow it.
    return private_route_native::scene_serial(&Level())==live_host_menu.scene&&
        authority.open()&&authority.session==live_host_menu.epoch&&authority.world==live_host_menu.world&&
        native::is_host()&&native::shared_campaign()&&!native::ordinary_host_pending();
}
void shared_host_menu_end() noexcept{live_host_menu={};}
bool campaign_actions_blocked() noexcept {
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    if(menu_session::wants_campaign()&&typed_stock_quest::native::poisoned())return true;
    if(menu_session::wants_campaign()&&typed_stock_quest::native::dynamic_reward_faulted())return true;
    if(menu_session::wants_campaign()&&personal_currency::native::checkpoint_blocked())return true;
#endif
    return party_rollback::actions_blocked();
}
int party_restrictor_status(double id) noexcept { return managed_shelter_native::party_restrictor_status(id); }
bool stock_task_party_zone(CGameTask* root,const char* id,const CScriptGameObject* zone) noexcept {return stock_task_party::party_zone(root,id,zone);}
bool stock_story_party_inside(const CScriptGameObject* zone,const CScriptGameObject* actor) noexcept {return stock_story_zone::party_inside(zone,actor);}
bool stock_story_party_exit(const CScriptGameObject* zone,const CScriptGameObject* actor) noexcept {return stock_story_zone::party_inside(zone,actor,true);}
double stock_smart_party_distance(double id) noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    return stock_story_zone::detail::smart_proximity(id);
#else
    (void)id;return -1.;
#endif
}
bool stock_squad_spawn_near(double id,double group,double node,double graph) noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    return stock_story_zone::detail::squad_spawn_near(id,group,node,graph);
#else
    (void)id;(void)group;(void)node;(void)graph;return false;
#endif
}
double stock_corpse_party_distance(double id) noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    return stock_story_zone::detail::corpse_cleanup_distance(id);
#else
    (void)id;return -1.;
#endif
}
int stock_story_party_finale(const CScriptGameObject* zone,const CScriptGameObject* actor) noexcept {return stock_finale_zone::party_inside(zone,actor);}
int stock_task_money_due(CGameTask* root,const char* id,double amount,bool no_items) noexcept {
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    return typed_stock_quest::native::dynamic_reward_due(root,id,amount,no_items);
#else
    (void)root;(void)id;(void)amount;(void)no_items;return 0;
#endif
}
int cop_surge_event(const char* roster,double serial,double phase,bool final) noexcept {return managed_shelter_native::cop_surge_event(roster,serial,phase,final);}
int original_surge_party_active() noexcept { return managed_shelter_native::original_surge_party_active(); }
int cop_loaded_final_ready() noexcept {return managed_shelter_native::cop_loaded_final_ready();}
void cop_phase_observed(double phase,bool active,bool task,bool rumble,bool shock,bool quake,bool final,bool prior_rumble) noexcept {managed_shelter_native::cop_phase_observed(phase,active,task,rumble,shock,quake,final,prior_rumble);}
int original_surge_roster_status(const char* manifest,double nearest) noexcept { return managed_shelter_native::original_surge_roster_status(manifest,nearest); }
int original_surge_telepatic_pulse(const char* manifest,double serial,double power) noexcept { return managed_shelter_native::original_surge_telepatic_pulse(manifest,serial,power); }
bool original_first_wave_birth(double serial,double tick,double origin,double prior,double phase) noexcept{return managed_shelter_native::original_first_wave_birth(serial,tick,origin,prior,phase);}
int original_first_wave_observation(const char* manifest,double wave,double serial,double tick,double z,double power) noexcept{return managed_shelter_native::original_first_wave_observation(manifest,wave,serial,tick,z,power);}
bool original_first_wave_end(double wave) noexcept{return managed_shelter_native::original_first_wave_end(wave);}
bool original_final_wave_birth(double serial,double tick,double origin,double prior,double phase) noexcept{return managed_shelter_native::original_final_wave_birth(serial,tick,origin,prior,phase);}
int original_final_wave_observation(const char* manifest,double wave,double tick,double z) noexcept{return managed_shelter_native::original_final_wave_observation(manifest,wave,tick,z);}
bool original_final_wave_end(double wave) noexcept{return managed_shelter_native::original_final_wave_end(wave);}
int scripted_emission_health_pulse(double restrictor,double serial,double loss) noexcept { return managed_shelter_native::scripted_emission_health_pulse(restrictor,serial,loss); }
const char* sleep_status(double hours,CGameFont* actual_font) noexcept{
    try{
        using V=managed_sleep_native::HostView;
        const auto view=managed_sleep_native::status(hours);
        if(view==V::solo)return ""; // preserve the actual stock button string
        const bool ru=dialogue_hud::russian();
        const char* text=nullptr;
        switch(view){
        case V::request:text=journal_view::tr(ru,"Request",u8"Запросить");break;
        case V::waiting:text=journal_view::tr(ru,"Waiting for all",u8"Ждём всех");break;
        case V::confirm:text=journal_view::tr(ru,"Click again",u8"Подтвердить");break;
        case V::declined:text=journal_view::tr(ru,"Declined",u8"Отказано");break;
        case V::expired:text=journal_view::tr(ru,"Expired",u8"Истекло");break;
        case V::cancelled:text=journal_view::tr(ru,"Cancelled",u8"Отменено");break;
        case V::running:text=journal_view::tr(ru,"Sleeping...",u8"Сон...");break;
        case V::recovery:text=journal_view::tr(ru,"Recovery",u8"Нужен откат");break;
        case V::changed:text=journal_view::tr(ru,"New request",u8"Новый запрос");break;
        default:text=journal_view::tr(ru,"Unavailable",u8"Недоступно");break;
        }
        // Lua copies the returned string in this synchronous original widget
        // call. Match the actual stock font's legacy/UTF encoding, and hold
        // neither the font nor the button across any frame.
        static thread_local std::string converted;
        converted=journal_view::font_bytes(text,actual_font&&actual_font->IsMultibyte(),ru);
        return converted.c_str();
    }catch(...){return "Unavailable";}
}
int sleep_request(double hours) noexcept{return managed_sleep_native::request(hours);}
bool sleep_time_begin(double hours) noexcept{return managed_sleep_native::time_begin(hours);}
int sleep_clock_prepare(const void* scene,const void* server,std::uint32_t seconds,std::uint32_t ms,std::uint64_t before) noexcept{
    return managed_sleep_native::clock_prepare(scene,server,seconds,ms,before);
}
bool sleep_clock_applied(const void* scene,const void* server,std::uint32_t seconds,std::uint32_t ms,std::uint64_t before,std::uint64_t after) noexcept{
    return managed_sleep_native::clock_applied(scene,server,seconds,ms,before,after);
}
bool sleep_time_end(double hours) noexcept{return managed_sleep_native::time_end(hours);}
void sleep_finish() noexcept{managed_sleep_native::finish();}
void sleep_cancel() noexcept{managed_sleep_native::cancel();}
bool host_recovery_key() noexcept { return party_rollback::host_recovery_key(); }
bool campaign_loot_passive_seal() noexcept { return party_rollback::loot_snapshot_only(); }
void campaign_destroyed(std::uint16_t id) noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    managed_sleep_zone::stock_destroyed(id);
#endif
    managed_zone_native::stock_destroyed(); managed_projectile_native::stock_destroyed(); campaign_native::destroyed(id); }
bool host_name(CGameObject* object,CGameFont* font,std::string& display) { return host_field::name(object,font,display); }
void pick_peer_target(float distance){peer_label::choose(distance);ground_target_native::choose(distance);}
bool draw_peer_target(CGameFont* f,std::uint32_t color){return peer_label::draw(f,color)||ground_target_native::draw(f,color);}
void draw_campaign() { host_field::draw(); campaign_native::draw(); }
void draw_journal(IUIShader& shader) { journal_view_native::draw(shader); dialogue_hud::draw(shader,host_watch().joined()); draw_host_watch(shader); }
bool journal_key(int key,bool alt){return journal_runtime::key(key,alt);}
bool open_party_task_list(){
    if(!native::shared_campaign()||native::is_host()||!CurrentGameUI()||
       !smart_cast<CUIPdaWnd*>(CurrentGameUI()->TopInputReceiver()))return false;
    if(!journal_view_native::visible())journal_view_native::key(SDL_SCANCODE_J,true);
    return journal_view_native::visible();
}
bool journal_open(){return journal_view_native::visible();}
bool journal_hold(int key){const auto& h=journal_runtime::state().swallowed;return journal_open()||(key>=0&&std::size_t(key)<h.size()&&h[key]);}
bool journal_release(int key){auto& h=journal_runtime::state().swallowed;if(key<0||std::size_t(key)>=h.size()||!h[key])return false;h[key]=false;return true;}
void journal_blur(){journal_runtime::state().swallowed.fill(false);}
void route_level_birth(const void* scene) noexcept{
    private_route_native::scene_birth(scene);
    party_rollback::manual_cross_scene_birth(private_route_native::scene_serial(scene));
}
void shutdown(const void* scene,bool retiring) noexcept {
    if(retiring||!scene)shared_host_menu_end(); // actual scene/runtime lifetime, not a menu animation
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    remote_join_menu::host_transfer().scene_lost();
#endif
    party_rollback::manual_cross_scene_teardown(private_route_native::scene_serial(scene),retiring);
    native::clear_native_shelter_contacts();
    managed_zone_native::clear();
    managed_projectile_native::clear();
    managed_ai_attention_native::clear();
    managed_stalker_contact_native::clear();
    native_guest_host_runtime::close();
    pending_inventory::native_shutdown();
    stock_quest::owner_frame=false;
    origin::invalidate();
    if(local_bound) diagnostic("OXRMP: level runtime shutdown");
    clear_components();
    checkpoints::disconnected(scene?scene:(g_pGameLevel?static_cast<const void*>(&Level()):nullptr),retiring);
    native::stop();
    party_rollback::release_menu_host_epoch(); // only after exact bridge/native owner retirement
    set_background_activity(false);
    local_bound=false; faulted=false;
    local_id=u16(-1); last_valid={}; last_frame_report={}; last_visual_error={}; frames=0;
}
void frame(CActor* actor,const char* level) {
    managed_alife_proximity::OwnerFrame proximity_frame; // retain last valid cohort until this actual frame resolves
    host_checkpoint_map::clear(); // before every possible early return or changed world
    managed_zone_native::begin_owner_frame();
    managed_projectile_native::clear();
    managed_ai_attention_native::clear();
    managed_stalker_contact_native::clear();
    if(!playtest_enabled()){set_background_activity(false);native::clear_native_shelter_contacts();managed_zone_native::clear();managed_ai_attention_native::clear();native_guest_host_runtime::close();return;}
    stock_quest::owner_frame=true;
    stock_task_grant::guest_receipts_tick();
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    typed_stock_quest::native::dynamic_reward_tick();
#endif
    const auto now=FrameClock::now();
    if(faulted){set_background_activity(false);native::clear_native_shelter_contacts();managed_zone_native::clear();managed_ai_attention_native::clear();native_guest_host_runtime::close();return;}
    if(!level || !*level) { shutdown(); return; }
    // Stock callbacks may have committed between owner frames. Invalidate the
    // publication witness BEFORE the transport poll, not its last HUD book.
    if(native::is_host()&&native::shared_campaign()&&
       (stock_quest::events::owner().pending()||!actor||actor!=g_actor||actor->ID()!=0||
        !actor->getReady()||actor->getDestroy()||!actor->g_Alive()||campaign_actions_blocked()||native::ordinary_host_pending()))
        {native::invalidate_journal_observation();native::clear_native_shelter_contacts();}
    // The source is revalidated by the registry owner before presenting each
    // detached observation. Never walk Level().Server's entity map here.
    if(native::is_host()&&native::shared_campaign())native::submit_stock_probe(stock_probe::current());
    if(!actor || !actor->getReady() || actor->getDestroy()) {
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        Device.OXRMP_RequireCoopPresentation(true); // stock loading/respawn, not an empty live scene
#endif
        native::clear_native_shelter_contacts();managed_zone_native::clear();
        if(now-last_frame_report>=std::chrono::seconds(2)) {
            diagnostic("OXRMP: frame waiting for ready local actor");
            last_frame_report=now;
        }
        native_guest_host_runtime::close();
        resident::live().clear();
        resident::pending_residents().clear();native::publish_observer_scene({});
        ground_native::suspend();
        journal_runtime::clear(); // never render prior campaign progress over stock reload
        // Do not tear down the transport for a single transient invalid frame.
        peer_view::mailbox().publish({});
        peer_label::clear();
        if(local_bound && now-last_valid>=std::chrono::seconds(3) && !party_rollback::awaiting_actor()) shutdown();
        else if(local_bound) {
            const auto epoch=native::connection_epoch();
            native::tick(diagnostic,level,nullptr,nullptr,0.f,0.f,Motion::idle,Direction::forward,false,nullptr,Equipment{},0.f);
            // Stock QuickLoad can take several seconds to respawn the local CActor.
            // Pump receipts/timeouts without inventing health/pose or stopping the transport.
            if(native::shared_campaign()){party_rollback::tick();native::talk_barrier(campaign_actions_blocked(),campaign_loot_passive_seal());}
            managed_sleep_native::tick();
            align_dialogue_hud();
            if(!native::session_ready() || epoch!=native::connection_epoch()) clear_components();
        }
        return;
    }
    if(local_bound && local_id!=actor->ID() && !native::ordinary_host_pending()) shutdown();
    if(!local_bound)
        diagnostic("OXRMP: level runtime bound to local actor");
    set_background_activity(true);
    local_bound=true; local_id=actor->ID(); last_valid=now; ++frames;
    if(now-last_frame_report>=std::chrono::seconds(2)) {
        char status[256];
        bounded_format(status,"OXRMP: frame heartbeat level=%s frames=%u focused=%d active=%d paused=%d always_active=%d",
            level,frames,int(Device.b_is_InFocus),int(Device.b_is_Active),int(Device.Paused()),int(psDeviceFlags.test(rsAlwaysActive)));
        diagnostic(status); frames=0; last_frame_report=now;
    }
    try {
        const auto pos = actor->Position();
        // CActor::g_cl_Orientate deliberately ignores the orbit camera during free look.
        // Match ActorAnimation's torso yaw and negative pitch, not the spectator's view.
        const auto orientation=actor->Orientation();
        const auto dir=gaze::actor_direction(orientation.yaw,orientation.pitch,actor->XFORM().k);
        const float p[] = {pos.x, pos.y, pos.z};
        const float d[] = {dir.x, dir.y, dir.z};
        const auto body = actor->XFORM().k;
        const auto state = actor->MovingState();
        const bool moving = (state & mcAnyMove) != 0;
        auto motion = oxrmp::Motion::idle;
        if (state & mcClimb) motion = oxrmp::Motion::climb;
        else if (state & (mcLanding | mcLanding2)) motion = oxrmp::Motion::landing;
        else if (state & mcFall) motion = oxrmp::Motion::fall;
        else if (state & mcJump) motion = oxrmp::Motion::jump;
        else if (state & mcCrouch) motion = moving ? oxrmp::Motion::crouch_walk : oxrmp::Motion::crouch_idle;
        else if (moving) {
            if (state & mcSprint) motion = oxrmp::Motion::sprint;
            else motion = isActorAccelerated(state, actor->IsZoomAimingMode()) ? oxrmp::Motion::run : oxrmp::Motion::walk;
        }
        auto direction = oxrmp::Direction::forward;
        if (state & mcBack) direction = oxrmp::Direction::backward;
        else if (!(state & mcFwd) && (state & mcLStrafe)) direction = oxrmp::Direction::left;
        else if (!(state & mcFwd) && (state & mcRStrafe)) direction = oxrmp::Direction::right;
        oxrmp::Equipment equipment{}; oxrmp::LoadoutDetail detail{};
        const u16 slots[] = {OUTFIT_SLOT, HELMET_SLOT, BACKPACK_SLOT};
        for (unsigned index = 0; index < sizeof(slots)/sizeof(slots[0]); ++index) {
            if (auto* item = actor->inventory().ItemFromSlot(slots[index])) {
                const char* section = item->object().cNameSect().c_str();
                if (section) equipment[index] = oxrmp::section_id(section);
            }
        }
        const auto* outfit=actor->inventory().ItemFromSlot(OUTFIT_SLOT);
        detail.outfit=!outfit?OutfitState::unequipped:(equipment[0]?OutfitState::equipped:OutfitState::unknown);
        if(actor->g_Alive()){
            if(auto* item=actor->inventory().ItemFromSlot(DETECTOR_SLOT)){
                auto* det=smart_cast<CCustomDetector*>(item);
                if(det && !det->getDestroy() && det->H_Parent()==actor){
                    const auto* section=det->cNameSect().c_str();detail.detector=section?section_id(section):0;
                    detail.detector_active=detail.detector && det->IsWorking() && !det->IsHidden() && !det->IsHiding();
                }
            }
            if(auto* item=actor->inventory().ItemFromSlot(TORCH_SLOT)){
                auto* torch=smart_cast<CTorch*>(item);
                if(torch && !torch->getDestroy() && torch->H_Parent()==actor){
                    const auto* section=torch->cNameSect().c_str();detail.torch=section?section_id(section):0;
                    detail.torch_on=detail.torch && torch->torch_active();
                }
            }
        }
        // Use the actually active third-person prop, never whatever happens to occupy a slot.
        if(actor->g_Alive()) if(auto* active=actor->inventory().ActiveItem()) {
            auto* hud=active->cast_hud_item();
            if(active->cast_weapon() && hud && !hud->IsHidden() && !hud->IsHiding() &&
                !active->object().getDestroy() && active->object().H_Parent()==actor) {
                const auto* name=active->object().cNameSect().c_str();
                if(name) equipment[static_cast<unsigned>(oxrmp::EquipmentSlot::held)]=oxrmp::section_id(name);
                if(equipment[static_cast<unsigned>(EquipmentSlot::held)]){
                    const auto* w=active->cast_weapon();detail.addons_known=true;
                    detail.addons=loadout::addon_mask(w->IsScopeAttached(),w->IsSilencerAttached(),w->IsGrenadeLauncherAttached());
                }
            }
        }
        const auto initial_model=actor->GetDefaultVisualOutfit();
        const auto* transmitted=detail.outfit==OutfitState::unequipped?initial_model.c_str():actor->cNameVisual().c_str();
        const auto native_world=menu_session::wants_campaign()?campaign_world::capture():party_profile::World{};
        if(!party_rollback::prepare_menu_host_epoch(native_world,level)){
            if(native::connection_present()){clear_components();native::stop();}
            return; // no old or unreserved host scope is published
        }
        oxrmp::native::tick(diagnostic, level, p, d, body.x, body.z, motion, direction, moving, transmitted, equipment, actor->GetfHealth(),detail,native_world);
        checkpoints::update();
        environment_native::update();
        resident::live().update(actor,campaign_actions_blocked()&&!campaign_loot_passive_seal(),campaign_actions_blocked()||Device.Paused(),diagnostic);
        resident::pending_residents().update(actor,campaign_actions_blocked(),Device.Paused(),diagnostic);
        native_guest_host_runtime::update();
        managed_sleep_native::tick();
        managed_shelter_native::refresh_owner_frame();
        // A stock zone callback can precede this Level owner tick. Do
        // not discard its same-frame source before the actual attached
        // remote body's new solve is published below.
        if(!native_guest_host_runtime::remote_manual_load_required())managed_zone_native::refresh_owner_frame();
        // The owner supplies actual applied, live native Body poses from this
        // exact engine frame, not input or a peer's predicted coordinates.
        // Match the companion model already chosen for native host display.
        if(native::is_host()&&native::shared_campaign()){
            try{
                std::vector<observer_scene::Observation> rows;
                const auto base=actor->GetDefaultVisualOutfit();
                const auto name=npc_scene::host_model(base.c_str()?base.c_str():"");
                string_path path;const auto asset=name+".ogf";
                if(FS.path_exist("$game_meshes$")&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan)){
                    const auto fallback=!name.empty()&&FS.exist(path,"$game_meshes$",asset.c_str())?model_id(name):0;
                    for(const auto& r:resident::pending_residents().body_presentations()){
                        const auto exact=r.actual&&FS.exist(path,"$game_meshes$",(r.actual->model+".ogf").c_str())?r.actual->bones.model:0;
                        const auto model=r.actual?exact:fallback;
                        if(model)rows.push_back({r.lease,r.pose,model,r.moving,r.direction});
                    }
                }
                native::publish_observer_scene(rows);
            }catch(...){native::publish_observer_scene({});}
        }
        native_combat_capture::update(); // actual managed source, after same-frame companion body publication
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        remote_join_menu::host_transfer().tick();
#if defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
        // The menu owns consent/immutable source, but pending host bodies
        // are created ONLY here on the actual unpaused native owner frame.
        const bool prepared=!Device.Paused()&&g_pGamePersistent&&(!g_pGamePersistent->IsMainMenuActive()||shared_host_menu_running())&&
            remote_join_menu::host_transfer().visit_native_owner([&](Endpoint& endpoint,const lifetime::Mark& listener,
                const lifetime::Mark& writer,const remote_native_owner_startup::Bank& bank,const checkpoint_transfer::Digest& content){
                    const bool local=resident::pending_residents().prepare_authenticated(endpoint,listener,writer,bank,content,actor,
                        campaign_actions_blocked(),true);
#if defined(OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
                    const bool owned=local&&native_guest_host_runtime::remote_pending::native_owner().update(endpoint,listener,writer,bank,content);
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
                    if(owned)managed_zone_native::refresh_owner_frame(); // exact actual remote solve, before any presentation
#endif
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
                    // The actual Registry owner frame has unwound; only its
                    // verified same-frame, current private owner rows may
                    // populate the optional authenticated other-player view.
                    if(owned)native_combat_capture::publish_remote_party(endpoint,*actor,identity_native::desired());
#endif
                    return owned;
#else
                    return local;
#endif
                });
        stock_route_autosave::tick_remote(); // original guide selection escaped the Registry visitor before save retirement
        party_rollback::try_deferred_stock_save(); // actual owner/bridge visitor has fully unwound
        if(prepared)party_rollback::try_remote_late_enrollment(); // actual owner/bridge visitor has fully unwound
        if(!prepared){
            if(remote_join_menu::host_transfer().authenticated_readers())
                join_trace::note(Device.Paused()?"host: game is paused, the guest character is not prepared":
                    g_pGamePersistent&&g_pGamePersistent->IsMainMenuActive()&&!shared_host_menu_running()?
                    "host: a menu is open, the guest character is not prepared":"host: guest character is not ready this frame");
#if defined(OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
            if(native_guest_host_runtime::remote_manual_load_required())managed_zone_native::clear();
            if(!native_guest_host_runtime::remote_pending::native_owner().close())std::abort();
#endif
            resident::pending_residents().clear_authenticated_pending();
        }
#endif
#endif
        // Actual authenticated native owner has solved this frame now.
        // Never sample the previous attached owner's pose against today's
        // NPC sense, physics contact census, or stock projectile callback.
        managed_ai_attention_native::refresh_owner_frame();
        managed_stalker_contact_native::refresh_owner_frame();
        managed_projectile_native::refresh_owner_frame();
        update_background_presentation(); // after actual native owner and transport updates, before engine DoRender
        if(!native::session_ready()) { clear_components(); return; }
        auto views=native::visible();
        resident::live().presentation(views);
        peer_view::mailbox().publish(peer_view::capture(native::connection_epoch(),level,{p[0],p[1],p[2]},views,now));
        // Presentation failure must not stop transport or discard session state.
        try {
            const auto base_outfit=actor->GetDefaultVisualOutfit();
            oxrmp::visual::update(actor->cNameVisual().c_str(), base_outfit.c_str(), pos, motion, equipment, actor->cNameSect().c_str(),std::move(views));
        } catch(...) {
            if(now-last_visual_error>=std::chrono::seconds(2)) {
                diagnostic("OXRMP: visual update exception; transport retained");
                last_visual_error=now;
            }
            visual::clear();
        }
        try {
            std::vector<peer_label::ManagedLabel> managed_labels;
            resident::pending_residents().visit_managed_labels([&](const auto& lease,const auto& role,const auto step,const auto& bounds){
                managed_labels.push_back({lease,role,bounds,native::native_managed_player_name(lease),npc_community_native::party_community(lease,role,step)});
            });
            resident::pending_residents().visit_authenticated_labels([&](const auto& lease,const auto& role,const auto step,const auto& bounds,const std::string& nickname){
                managed_labels.push_back({lease,role,bounds,nickname,npc_community_native::party_community(lease,role,step)});
            });
            peer_label::capture(*actor,managed_labels);
        }catch(...){ peer_label::clear(); }
        try { campaign_native::update(*actor); }
        catch(...) {
            // A Shared Campaign must never permanently stop its authoritative
            // census because the original scene was between native lifetimes.
            // Retain already-issued incarnation IDs, withdraw completeness
            // and presentation, and retry read-only on a bounded cadence.
            auto& census=campaign_native::state();census.local_scan_complete=false;
            host_field::clear();campaign_native::display().store({});
            if(native::is_host()&&native::shared_campaign()){
                const auto failed=campaign_native::Clock::now();census.next=failed+std::chrono::milliseconds(250);
                census.corpse_settled.clear();
                try{native::publish_agent_scan(false,{});native::publish_checkpoint_native_scene(false,{},{});native::publish_npc_models({});
                    native::publish_visual_overlay({});native::publish_corpse_scene({});}catch(...){}
                if(failed-census.last_error>=std::chrono::seconds(2)){
                    census.last_error=failed;diagnostic("OXRMP: canonical campaign census deferred; exact previous incarnations retained");
                }
            }else{
                census.enabled=false;
                diagnostic("OXRMP: campaign observer disabled for this session; player transport retained");
            }
        }
        native_npc_perception_capture::update(*actor); // actual host AI observation after the campaign census
        // A broken optional campaign observer must not prevent speech rendering.
        try { update_dialogue(); } catch(...) { clear_dialogue(); }
        try { journal_runtime::update(); }
        catch(...) {
            journal_runtime::clear();
            if(now-last_visual_error>=std::chrono::seconds(2)) {
                diagnostic("OXRMP: journal capture/display error; player transport retained");
                last_visual_error=now;
            }
        }
        oxrmp::world_native::update(level, actor->inventory());
        reserve_native::update();
        if(native::handoff_enabled()){ native::handoff_locale(dialogue_hud::russian()); handoff_item::update(); }
        oxrmp::inventory_native::update(*actor, level);
        personal_native::diagnostic(actor,diagnostic);
        try { ground_native::update(pos); } catch(...) { ground_native::clear(); }
    } catch(...) {
        diagnostic("OXRMP: native frame stopped after C++ exception; reload level to retry");
        clear_components();
        native::stop();
        party_rollback::release_menu_host_epoch();
        set_background_activity(false);
        faulted=true;
    }
}
}
