// Compiled into Level_start.cpp. No changes to the xrEngine ABI or layout.
#include "static_surface_entry.hpp"
#include "oxrmp/cop_campaign_maps.hpp"
#include "static_surface_layout.hpp"
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
#include "persistent_guest_frontend.hpp"
#include "native_atmosphere_display.hpp"
#include "cop_surge_av.hpp"
#include "cop_ambient_display.hpp"
#include "native_idle_particles_display.hpp"
#include "guest_level_modifiers.hpp"
#include "managed_dialogue_display.hpp"
#include "dialogue_watch_display.hpp"
#include "managed_action_display.hpp"
#include "remote_private_bag_display.hpp"
#include "remote_native_optic.hpp"
#include "remote_native_scope_mask.hpp"
#include "remote_native_vital_hud.hpp"
#include "remote_native_quick_hud.hpp"
#include "remote_native_minimap.hpp"
#include "remote_held_pm_display.hpp"
#include "managed_party_radar_display.hpp"
#include "managed_view_input.hpp"
#include "Actor_Flags.h"
#include "actor_defs.h"
#include "xrEngine/xr_level_controller.h"
#include "peer_identity_native.hpp"
#endif
#include "dropin_menu_probe.hpp"
#include "menu_session.hpp"
#include "remote_level_entry_native.hpp"
#include "join_trace.hpp"
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
#include "remote_checkpoint_scene_native.hpp"
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_HANDOFF_PRESENT)
#define OXRMP_REMOTE_STATIC_SCENE 1
#include "remote_join_probe.hpp"
#endif
#endif
#include "world_asset_native.hpp"
#include "remote_npc_display.hpp"
#include "spectator_renderer.hpp"
#include "observer_view_input.hpp"
#include "observer_journal_display.hpp"
#include "observer_action_display.hpp"
#if defined(OXRMP_PREPARED_GUEST_ACTOR)
#include "prepared_guest_actor.hpp"
#include "prepared_guest_binding.hpp"
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
#include "prepared_guest_game_context.hpp"
#include "prepared_guest_game_binding.hpp"
#endif
#endif
#include "xrEngine/Environment.h"
#include "xrEngine/IInputReceiver.h"
#include "xrEngine/xr_input.h"
#include "ai_space.h"
#include "Actor.h"
#include "xrPhysics/IPHWorld.h"
#if defined(OXRMP_PREPARED_GUEST_WORLD)
#include "prepared_guest_world_owner.hpp"
#endif
#include <cstring>
#include <cstdlib>
#include <cmath>
// The existing stock render guard also used by RenderableBase's destructor.
extern ENGINE_API bool g_bRendering;
namespace oxrmp::static_surface {
namespace {
constexpr char route[]="oxrmp-static-map-check-v1"; // local literal; never supplied by a peer
struct Pending {
    std::unique_ptr<Ticket> link;world_asset::Match world;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    guest_frontend::Reservation frontend;
#endif
};
std::optional<Pending> pending;
CLevel* loading=nullptr;Outcome outcome=Outcome::none;
bool stock_name(std::string_view n){return cop_campaign_maps::has_name(n);}
bool cold(CLevel& l){
    return !GEnv.isDedicatedServer&&CallOfPripyatMode&&g_pGamePersistent&&g_pGameLevel==&l&&GEnv.Render&&g_pGamePersistent->m_pLoadingScreen&&
        !g_pGamePersistent->IsMainMenuActive()&&
        !l.Server&&!l.game&&!g_actor&&!(g_ai_space&&g_ai_space->get_alife())&&!physics_world()&&!l.bReady&&!l.CurrentEntity()&&
        !l.CurrentControlEntity()&&!l.CurrentViewEntity()&&l.Objects.o_count()==0;
}
// With no matching unmounted archive, the pinned Level_ID(..., false) only
// searches its local Levels vector. Never permit archive mounting/rescans or
// call Level_Set with an index derived directly from a peer.
int mounted_index(const std::string& n){
    if(!stock_name(n)||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_levels$"))return -1;
    auto* list=FS.file_list_open("$game_levels$",FS_ListFolders|FS_RootOnly);if(!list)return -1;
    auto result=remote_entry::mounted(n,*list,[](const std::string& p){return FS.exist("$game_levels$",p.c_str()).Exists;});
    FS.file_list_close(list);if(result!=remote_entry::Assets::present)return -1;
    for(const auto& a:FS.m_archives){if(a.hSrcFile)continue;
        if(!a.header||!a.header->line_exist("header","level_name")||!a.header->line_exist("header","level_ver"))return -1;
        const char* ln=a.header->r_string("header","level_name");if(!ln||!xr_stricmp(ln,n.c_str()))return -1;
    }
    return g_pGamePersistent->Level_ID(n.c_str(),"1.0",false);
}
static_assert(sizeof(hdrCFORM)==36 && CFORM_CURRENT_VERSION==4 && sizeof(Fvector)==12 && sizeof(CDB::TRI)==16,
    "Audit pinned retail collision format");
#include "oxrmp_static_assets.generated.inc"
bool map_matches(CLevel& level,const Pending& p){
    if(!p.link||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
    if(!level.pLevel||level.ObjectSpace.GetStaticModel()->get_tris_count()==0||!FS.path_exist("$level$"))return false;
    const char* add=FS.get_path("$level$")->m_Add;if(!add)return false;
    std::string_view folder(add);if(folder.empty()||(folder.back()!='/'&&folder.back()!='\\'))return false;
    folder.remove_suffix(1);return remote_entry::same_component(folder,p.link->level());
}
bool level_matches(CLevel& level,const Pending& p){
    return (cold(level)
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        ||guest_frontend::native_context(&level)
#endif
    )&&map_matches(level,p);
}
bool verified(CLevel& level,const Pending& p){
    return level_matches(level,p)&&p.link->current()&&p.world.current(p.link->world(),&level);
}
using Clock=std::chrono::steady_clock;
bool disconnect_requested=false;
void request_disconnect(bool same_event_batch=false) {
    if(disconnect_requested)return;
    disconnect_requested=true;
    if(!Engine.Event.Peek("KERNEL:disconnect"))Engine.Event.Defer("KERNEL:disconnect");
    // EventAPI::Peek still sees the just-processed KERNEL:start if we
    // are loading and immediately declining. Stock disconnect then won't
    // reopen the menu. A deferred console command restores the stock title.
    if(same_event_batch&&!Engine.Event.Peek("KERNEL:quit"))
        Engine.Event.Defer("KERNEL:console",u64(xr_strdup("main_menu on")));
}
#if defined(OXRMP_PREPARED_GUEST_ACTOR)
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
#include "prepared_guest_game_owner.inc"
#endif
// This owner belongs to ONE actual static-surface Viewer, not a local
// CObjectList or gameplay controller. Its resource remains invalid-ID and
// unregistered even after the host's distinct native actor receipt arrives.
class PreparedGuestBinding final {
    using Scope=guest_actor::binding::Scope;
    lifetime::Owner scene_;
    guest_actor::binding::Fence fence_;
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    const bool game_requested_=native_game_requested();
    PreparedGameBinding game_;
#endif
    std::unique_ptr<guest_actor::Prepared> resource_;
    Clock::time_point wait_{};
    std::uint32_t last_sequence_{};
    std::optional<Scope> receipt(CLevel& level,Pending& p,std::uint64_t grant){
        std::optional<Scope> out;
        if(!p.link->visit_native_actor(grant,[&](const bootstrap::Offer& offer,const party_profile::World& world,
            const std::string& name,const personal::Binding& member,const lifetime::Mark& link,
            const native_guest_actor::View& host){
            out=Scope{offer,world,name,member,link,scene_.mark(),&level,grant,host};
        }))return {};
        return out&&guest_actor::binding::valid(*out)?out:std::nullopt;
    }
    bool reject()noexcept{retire();return false;}
public:
    bool frame(CLevel& level,Pending& p,std::uint64_t grant,PairingPhase phase,Clock::time_point now){
        try{
            if(!native_actor_requested()||!p.link->native_actor_capable()||!grant||fence_.retired()||
               phase==PairingPhase::revoked||phase==PairingPhase::disabled||!level_matches(level,p))return reject();
            // No candidate before the confirmed pairing (manual or explicit
            // managed Join); no title/diagnostic-based allocation.
            if(phase!=PairingPhase::paired){if(!resource_&&wait_==Clock::time_point{})return true;return reject();}
            if(wait_==Clock::time_point{})wait_=now+std::chrono::seconds(5);
            const auto checked=receipt(level,p,grant);
            if(!checked){if(!resource_&&now<wait_)return true;return reject();}
            // Exact locally mounted geometry and mounted world asset match.
            // Recheck the file owner on each new descriptor; existing Viewer
            // additionally rechecks the asset at its regular one-second tick.
            if(!level_matches(level,p)||((!resource_||last_sequence_!=checked->host.sequence)&&
               !p.world.current(checked->world,&level)))return reject();
            if(!resource_){
                auto candidate=guest_actor::Prepared::allocate();
                if(!candidate)return reject();
                const auto birth=candidate->witness();
                // Allocation is not a network acknowledgement. Read the
                // exact paired grant/descriptor again before retaining it.
                const auto fresh=receipt(level,p,grant);
                if(!birth||!fresh||!level_matches(level,p)||!p.world.current(fresh->world,&level)||
                   !candidate->matches(*birth)||!fence_.begin(*checked,*birth)||
                   !fence_.refresh(*fresh,*birth))return reject();
                resource_=std::move(candidate);last_sequence_=fresh->host.sequence;
                Msg("OXRMP: exact paired native owner with unregistered local CActor resource; no player or Ready");
            }else{
                const auto birth=resource_->witness();
                if(!birth||!fence_.refresh(*checked,*birth))return reject();
                last_sequence_=checked->host.sequence;
            }
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
            if(game_requested_!=native_game_requested()||(game_requested_&&!game_.frame(level,p,*checked,*resource_,now)))return reject();
#endif
            return true;
        }catch(...){return reject();}
    }
    const char* text()const noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        if(game_requested_&&resource_&&!fence_.retired())return game_.text();
#endif
        return resource_&&!fence_.retired()?"OXRMP: NATIVE RESOURCE PREPARED (NOT PLAYER)":
            "OXRMP: WAITING FOR PAIRED NATIVE OWNER (TEST)";
    }
    // close() may be called inside Device::DoRender. Revoke the local
    // evidence immediately, but release the C++ resource only in clear()
    // after the owner has left the renderer frame and drained its tasks.
    void retire()noexcept{
        fence_.retire();scene_.retire();
        if(resource_)resource_->invalidate();
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        game_.retire();
#endif
    }
    void clear()noexcept{retire();resource_.reset();
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        game_.clear(); // actor resources before their Game owner
#endif
    }
};
#endif
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
#include "persistent_guest_owner.inc"
void arm_auto_rejoin(managed_rejoin::Origin);
#endif
#if defined(OXRMP_REMOTE_STATIC_SCENE)
void arm_remote_rejoin(remote_join_menu::ResumeOrigin);
void cancel_remote_rejoin()noexcept;
#include "remote_checkpoint_scene_owner.inc"
#endif

class Viewer final:public pureFrame,public pureRender,public IInputReceiver {
    CLevel& level_;Pending source_;RendererLease renderer_;
    remote_npc_display::Scene scene_;
    observer_journal_display::View journal_;
    const bool control_=control_requested();
    ObserverInput input_;
    ActionPanel actions_;
#if defined(OXRMP_PREPARED_GUEST_ACTOR)
    const bool native_preparation_=native_actor_requested();
    PreparedGuestBinding prepared_;
#endif
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    const bool persistent_mode_=native_persistent_requested();
    PersistentFrontend persistent_;
    environment_native::Atmosphere atmosphere_;
    environment_native::IdleParticles idle_particles_;
    environment_native::BurstParticles burst_particles_;
    guest_level_modifiers::Owner level_modifiers_;
    managed_dialogue_panel::Panel dialogue_;
    ManagedViewInput managed_input_;
    ManagedActionPanel managed_actions_;
    std::optional<native_party_sleep::State> sleep_state_;
    Clock::time_point sleep_changed_{};
    bool sleep_yes_held_=false,sleep_no_held_=false,sleep_answered_=false;
    bool sleep_active()const{return sleep_state_&&native_party_sleep::active(sleep_state_->vote);}
    std::optional<std::uint16_t> managed_health_;
    std::optional<std::uint32_t> managed_psy_;
    managed_party_radar::Rows party_radar_;
    std::optional<managed_rejoin::Origin> rejoin_origin_;
    bool automatic_pair_attempted_=false;
#endif
    std::uint64_t grant_=0;
    Clock::time_point next_assets_{}, wait_until_{}, next_input_{};
    bool renderer_acquired_=false,registered_=false,captured_=false,presented_=false,closing_=false,grab_saved_=false,old_grab_=false;
    u32 render_frame_=u32(-1),waiting_frame_=u32(-1);
    enum class Receipt {waiting, accepted, rejected, authority_lost};
    // Main-thread exact receipt only. Never read desired ObserverInput while
    // building the view; this is a host-body camera, not a local freecam.
    Receipt receive() {
        Receipt receipt=Receipt::rejected;
        if(!source_.link->visit([&](const Endpoint& peer,const bootstrap::Offer& offer){
            if(control_){
                const auto actual=peer.observer_control_view(offer);
                if(!actual){receipt=grant_?Receipt::authority_lost:Receipt::waiting;return;}
                // The verified host has replaced the old grant. This is
                // authority loss, not an ordinary local input/camera failure.
                // Never acknowledge the new grant into the old owner/input.
                if(grant_&&grant_!=actual->grant_serial){receipt=Receipt::authority_lost;return;}
                if(!input_.acknowledge(*actual))return;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
                if(!persistent_.active()&&!scene_.apply_observer_camera(peer,offer))return;
#else
                if(!scene_.apply_observer_camera(peer,offer))return;
#endif
                grant_=actual->grant_serial;
            }else if(!scene_.apply_camera(peer,offer))return;
#if defined(OXRMP_PREPARED_GUEST_WORLD)
            // World proof needs a quiescent scene: don't create registered
            // spectator models in this explicit one-shot mode. The verified
            // host camera and canonical read-only journal remain unchanged.
            if(!native_world_requested())scene_.update(peer,offer);
#else
            scene_.update(peer,offer);
#endif
            journal_.update(peer,offer);
            receipt=Receipt::accepted;
        }))return Receipt::authority_lost;
        return receipt;
    }
    // The full journal is local UI only. It never switches the host's
    // selected quest or sends an engine action. Clear held gameplay edges on
    // both boundaries; resume only from freshly pressed keys and native receipts.
    void journal_focus(bool shown){
        if(control_){input_.focus(!shown);actions_.lose_focus();}
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        managed_input_.focus(control_&&!shown);managed_actions_.focus(control_&&!shown);dialogue_.blur();
#endif
    }
    bool journal_press(int key){
        const bool was=journal_.visible();
        if(!was&&!observer_journal_display::open_key(key))return false;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        if(!was&&persistent_mode_&&(dialogue_.active()||sleep_active()))return true; // do not hide an exact offered choice
#endif
        (void)journal_.key(key); // while visible all nonjournal gameplay keys are trapped
        if(was!=journal_.visible())journal_focus(journal_.visible());
        return true;
    }
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    bool sleep_key(int key,bool down){
        if(!persistent_mode_||(key!=SDL_SCANCODE_F8&&key!=SDL_SCANCODE_F9))return false;
        auto& held=key==SDL_SCANCODE_F8?sleep_yes_held_:sleep_no_held_;
        const bool edge=down&&!held;held=down;
        if(!edge||!control_||!sleep_state_||sleep_state_->vote!=native_party_sleep::Vote::pending||sleep_answered_||!source_.link)return true;
        const auto owner=persistent_.dialogue_source();
        if(owner&&persistent_.motion_receipt()&&source_.link->answer_native_party_sleep(grant_,*owner,sleep_state_->ticket,key==SDL_SCANCODE_F8))sleep_answered_=true;
        return true;
    }
#endif
    void keyboard(int key,bool down){
        if(!control_)return;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        if(sleep_key(key,down))return;
        if(persistent_mode_&&key==SDL_SCANCODE_APOSTROPHE){
            if(down&&(!persistent_.motion_receipt()||dialogue_.active()||sleep_active()))managed_actions_.update({},false);
            managed_actions_.jacket_active_key(down);return;
        }
        if(persistent_mode_&&key==SDL_SCANCODE_BACKSLASH){
            if(down&&(!persistent_.motion_receipt()||dialogue_.active()||sleep_active()))managed_actions_.update({},false);
            managed_actions_.echo_active_key(down);return;
        }
        if(persistent_mode_&&key==SDL_SCANCODE_SEMICOLON){
            // One distinct physical edge even through dialogue/sleep;
            // a held key cannot become a pickup after those views close.
            if(down&&(!persistent_.motion_receipt()||dialogue_.active()||sleep_active()))managed_actions_.update({},false);
            managed_actions_.medusa_key(down);return;
        }
        if(sleep_active()&&down)return;
        if(persistent_mode_&&key==SDL_SCANCODE_0){
            if(down&&(!persistent_.motion_receipt()||dialogue_.active()))managed_actions_.update({},false);
            managed_actions_.jacket_key(down);return;
        }
        if(persistent_mode_&&key==SDL_SCANCODE_9){
            if(down&&(!persistent_.motion_receipt()||dialogue_.active()))managed_actions_.update({},false);
            managed_actions_.jacket_drop_key(down);return;
        }
        if(persistent_mode_&&key==SDL_SCANCODE_RIGHTBRACKET){
            // Dedicated physical ] edge; dialogue choices 1..8 remain
            // entirely independent. Do not retain an action during dialogue.
            if(down&&(!persistent_.motion_receipt()||dialogue_.active()))managed_actions_.update({},false);
            managed_actions_.echo_key(down);return;
        }
        if(persistent_mode_&&key==SDL_SCANCODE_LEFTBRACKET){
            if(down&&(!persistent_.motion_receipt()||dialogue_.active()))managed_actions_.update({},false);
            managed_actions_.echo_drop_key(down);return;
        }
        if(persistent_mode_&&(key==SDL_SCANCODE_C||key==SDL_SCANCODE_Z||key==SDL_SCANCODE_L||key==SDL_SCANCODE_O||key==SDL_SCANCODE_Q)){
            if(down&&(!persistent_.motion_receipt()||dialogue_.active()))managed_actions_.update({},false);
            if(key==SDL_SCANCODE_C)managed_actions_.cycle_extended(down);
            else if(key==SDL_SCANCODE_O)managed_actions_.consume_key(down);
            else if(key==SDL_SCANCODE_Q)managed_actions_.expanded_box_key(down);
            else managed_actions_.extended_key(key==SDL_SCANCODE_Z,down);
            return;
        }
        if(persistent_mode_&&(key==SDL_SCANCODE_H||key==SDL_SCANCODE_G||key==SDL_SCANCODE_F||key==SDL_SCANCODE_B||key==SDL_SCANCODE_N||key==SDL_SCANCODE_V||key==SDL_SCANCODE_M||key==SDL_SCANCODE_R||key==SDL_SCANCODE_T||key==SDL_SCANCODE_Y||key==SDL_SCANCODE_U||key==SDL_SCANCODE_K)){
            const auto verb=key==SDL_SCANCODE_H?native_guest_action::Verb::use_medkit:
                key==SDL_SCANCODE_K?native_guest_action::Verb::use_bandage:
                key==SDL_SCANCODE_G?native_guest_action::Verb::drop_medkit:
                key==SDL_SCANCODE_F?native_guest_action::Verb::pickup_medkit:
                key==SDL_SCANCODE_B?native_guest_action::Verb::drop_bandage:
                key==SDL_SCANCODE_N?native_guest_action::Verb::pickup_bandage:
                key==SDL_SCANCODE_V?native_guest_action::Verb::take_box_medkit:
                key==SDL_SCANCODE_M?native_guest_action::Verb::take_box_bandage:
                key==SDL_SCANCODE_R?native_guest_action::Verb::reload_pm:
                key==SDL_SCANCODE_T?native_guest_action::Verb::equip_pm:
                key==SDL_SCANCODE_Y?native_guest_action::Verb::holster_pm:native_guest_action::Verb::refresh_weapon;
            if(down&&(!persistent_.motion_receipt()||dialogue_.active()))managed_actions_.update({},false);
            managed_actions_.key(verb,down);return;
        }
        if(persistent_mode_&&persistent_.managed()){
            if((key==SDL_SCANCODE_UP||key==SDL_SCANCODE_DOWN)&&(!down||dialogue_.opening())){
                dialogue_.key(key==SDL_SCANCODE_UP?managed_dialogue_panel::Panel::previous_opening_key:managed_dialogue_panel::Panel::next_opening_key,
                    down,managed_dialogue_display::input_frame());if(dialogue_.opening())return;
            }
            if((key==SDL_SCANCODE_PAGEUP||key==SDL_SCANCODE_PAGEDOWN)&&(!down||dialogue_.active())){
                dialogue_.key(key==SDL_SCANCODE_PAGEUP?managed_dialogue_panel::Panel::previous_page_key:managed_dialogue_panel::Panel::next_page_key,
                    down,managed_dialogue_display::input_frame());if(dialogue_.active())return;
            }
            if(key==SDL_SCANCODE_E){dialogue_.key(0,down,managed_dialogue_display::input_frame());return;}
            if(key>=SDL_SCANCODE_1&&key<=SDL_SCANCODE_8){dialogue_.key(static_cast<unsigned>(key-SDL_SCANCODE_1+1),down,managed_dialogue_display::input_frame());return;}
            if(key==SDL_SCANCODE_ESCAPE){dialogue_.key(9,down,managed_dialogue_display::input_frame());return;}
        }
        if(persistent_mode_&&persistent_.solved()){
            switch(key){
            case SDL_SCANCODE_W:managed_input_.key(ManagedViewInput::forward,down);return;
            case SDL_SCANCODE_S:managed_input_.key(ManagedViewInput::back,down);return;
            case SDL_SCANCODE_A:managed_input_.key(ManagedViewInput::left,down);return;
            case SDL_SCANCODE_D:managed_input_.key(ManagedViewInput::right,down);return;
            case SDL_SCANCODE_LSHIFT:managed_input_.key(ManagedViewInput::run_left,down);return;
            case SDL_SCANCODE_RSHIFT:managed_input_.key(ManagedViewInput::run_right,down);return;
            case SDL_SCANCODE_X:managed_input_.key(ManagedViewInput::sprint,down);return;
            case SDL_SCANCODE_LCTRL:managed_input_.key(ManagedViewInput::crouch_left,down);return;
            case SDL_SCANCODE_RCTRL:managed_input_.key(ManagedViewInput::crouch_right,down);return;
            case SDL_SCANCODE_SPACE:managed_input_.key(ManagedViewInput::jump,down);return;
            }
        }
#endif
        switch(key){
        case SDL_SCANCODE_W:input_.key(ObserverInput::forward,down);break;
        case SDL_SCANCODE_S:input_.key(ObserverInput::back,down);break;
        case SDL_SCANCODE_A:input_.key(ObserverInput::left,down);break;
        case SDL_SCANCODE_D:input_.key(ObserverInput::right,down);break;
        case SDL_SCANCODE_P:actions_.key(ActionPanel::pair,down,grant_);break;
        case SDL_SCANCODE_E:actions_.key(ActionPanel::nearby,down,grant_);break;
        case SDL_SCANCODE_I:actions_.key(ActionPanel::inventory,down,grant_);break;
        case SDL_SCANCODE_G:actions_.key(ActionPanel::drop,down,grant_);break;
        case SDL_SCANCODE_F:actions_.key(ActionPanel::pickup,down,grant_);break;
        }
    }
    PairingPhase pump_actions(Clock::time_point now){
        if(!control_||!actions_requested()){actions_.clear();return PairingPhase::disabled;}
        auto current=source_.link->action_view(grant_);
        const auto phase=current.phase;actions_.update(std::move(current),now);
        if(journal_.visible())return phase; // no gameplay or pairing requests behind the local page
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        if(sleep_active())return phase;
#endif
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        // Initial checked Join and fresh rejoin both carry explicit local
        // pairing intent. Only the actual verified renderer/control receipt
        // in this owner frame may submit one automatic pairing attempt.
        // If it cannot send, a new deliberate P is still the fallback.
        if(persistent_mode_&&native_managed_requested()&&source_.link->automatic_pairing()&&!automatic_pair_attempted_&&grant_&&actions_.can_pair()){
            automatic_pair_attempted_=true;actions_.pairing_attempt(source_.link->request_observer_pairing(grant_));
            (void)actions_.take(grant_);return phase; // no duplicate P or an old queued action in this frame
        }
#endif
        const auto key=actions_.take(grant_);if(!key)return phase;
        // Exact fresh body/offer were validated in receive() just above. Input
        // is never queued for auto replay after pairing or grant changes.
        if(*key==ActionPanel::pair){
            if(actions_.can_pair())actions_.pairing_attempt(source_.link->request_observer_pairing(grant_));
        }
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        else if(persistent_mode_&&(*key!=ActionPanel::inventory||!persistent_.managed()||!persistent_.motion_receipt())){
            return phase; // actual managed read only; no legacy item or story mutation
        }
#endif
        else if(actions_.can_submit()){
            using Kind=observer_action::Kind;
            const auto kind=*key==ActionPanel::nearby?Kind::use_nearby:*key==ActionPanel::drop?Kind::drop_medkit:
                *key==ActionPanel::pickup?Kind::pickup_medkit:Kind::inspect;
            if(!actions_.inventory_allows(kind)){actions_.inventory_unavailable();return phase;}
            actions_.action_attempt(kind,source_.link->send_observer_action(kind,grant_),now);
        }
        return phase;
    }
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    void native_party_sleep_frame(Clock::time_point now){
        const auto owner=persistent_.dialogue_source();
        if(!owner||!source_.link)return; // keep same retained gate during a short ACK gap
        (void)source_.link->subscribe_native_party_sleep(grant_,*owner);
        const auto next=source_.link->native_party_sleep_view(grant_,*owner);
        if(!next)return;
        const bool was=sleep_active();
        if(!sleep_state_||!(*sleep_state_==*next)){sleep_state_=next;sleep_changed_=now;}
        sleep_answered_=source_.link->native_party_sleep_answered();
        if(sleep_active()){
            if(journal_.visible()){(void)journal_.key(SDL_SCANCODE_J);journal_focus(false);}
            managed_input_.suspend(true);managed_actions_.update({},false);dialogue_.blur();
            if(!was)actions_.lose_focus();
        }
    }
    void managed_action_frame(){
        const auto owner=persistent_.dialogue_source();const auto installed=persistent_.motion_receipt();
        if(!owner||!installed||!source_.link||dialogue_.active()||journal_.visible()||sleep_active()){
            managed_actions_.update({},false);return;
        }
        (void)source_.link->subscribe_managed_action(grant_,*owner);
        managed_actions_.update(source_.link->managed_action_view(grant_,*owner),true);
        if(const auto verb=managed_actions_.take())
            if(source_.link->send_managed_action(grant_,*owner,installed->role,*verb))managed_actions_.sent(*verb);
    }
    void quest_marker_frame(){
        const auto owner=persistent_.dialogue_source();
        const auto installed=persistent_.motion_receipt();
        if(!owner||!installed||!source_.link){journal_.update_markers({});return;}
        (void)source_.link->subscribe_native_quest_markers(grant_,*owner);
        (void)source_.link->subscribe_native_player_names(grant_,*owner,identity_native::desired());
        journal_.update_markers(source_.link->native_quest_marker_view(grant_,*owner),installed->host,installed->role);
    }
    void dialogue_frame(Clock::time_point now){
        const auto owner=persistent_.dialogue_source();
        const auto installed=persistent_.motion_receipt();
        if(!owner||!installed||!source_.link){dialogue_.clear();return;}
        (void)source_.link->subscribe_native_dialogue(grant_,*owner);
        dialogue_.update(*owner,installed->role,source_.link->native_dialogue_view(grant_,*owner),source_.link->native_dialogue_events(grant_,*owner),
            native_guest_motion::millis(now));
        // A genuine response to a dialogue begun just before J takes
        // precedence. Do not lose or send a queued choice behind the journal.
        if(journal_.visible()&&dialogue_.active()){(void)journal_.key(SDL_SCANCODE_J);journal_focus(false);}
        if(!journal_.visible()&&!sleep_active())if(const auto action=dialogue_.take())(void)source_.link->send_native_dialogue(grant_,*owner,action->verb,action->token,action->row);
    }
#endif
    bool environment_valid(){
        auto& e=g_pGamePersistent->Environment();
        return e.CurrentWeather&&e.CurrentWeather->size()>=2&&e.eff_Rain&&e.eff_LensFlare&&e.eff_Thunderbolt;
    }
public:
    Viewer(CLevel& level,Pending&& p):level_(level),source_(std::move(p))
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        ,persistent_(level)
#endif
        {}
    Viewer(const Viewer&)=delete;
    ~Viewer(){clear();}
    bool open(){
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        if(source_.frontend.requested()!=persistent_mode_||persistent_mode_!=level_.OXRMP_PreparedGuestFrontend())return false;
#endif
        if(!pInput||!Device.b_is_Ready||Device.dwPrecacheFrame||load_screen_renderer.IsActive()||!renderer_.acquire())return false;
        renderer_acquired_=true;
        if(!verified(level_,source_)||!environment_valid()||
           source_.link->native_actor_capable()!=native_actor_requested()||
           (control_?!source_.link->control_capable():receive()!=Receipt::accepted))return false;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        if(persistent_mode_&&!level_modifiers_.capture())Msg("OXRMP: local level environment modifiers unavailable; no stale map modifiers");
#endif
        // Exact stock texture finalization, but no Game().Load/HUD.Load/actor,
        // PreCache (aiming an unowned story camera), or native network stage.
        GEnv.Render->DeferredLoad(FALSE);
        GEnv.Render->ResourcesDeferredUpload();
        // The guest requests a pending private host body only after this real
        // map/asset load, never while checking the title or on read-only sockets.
        if(control_&&(!renderer_.camera_ready(false)||!source_.link->request_observer_control()))return false;
        const auto now=Clock::now();
        next_assets_=now+std::chrono::seconds(1);wait_until_=now+std::chrono::seconds(6);next_input_=now;
        Device.seqFrame.Add(this,REG_PRIORITY_NORMAL+1);
        Device.seqRender.Add(this,REG_PRIORITY_NORMAL);
        registered_=true;
        IR_Capture();captured_=true;
        if(control_){old_grab_=pInput->InputIsGrabbed();grab_saved_=true;pInput->GrabInput(true);}
        g_pGamePersistent->ShowLoadingScreen(false);
        Msg(control_?"OXRMP: private observer awaiting checked host body; no Ready":"OXRMP: read-only host-camera viewer opened; no Ready or local player");
        return true;
    }
    void close(bool authority_lost=false){
        if(closing_)return;
        closing_=true;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        if(authority_lost&&rejoin_origin_&&native_auto_rejoin_requested()){
            try{arm_auto_rejoin(std::move(*rejoin_origin_));}catch(...){}
        }
        rejoin_origin_.reset();
#else
        (void)authority_lost;
#endif
        if(control_){input_.focus(false);auto neutral=input_.sample();
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
            managed_input_.focus(false);if(persistent_mode_&&persistent_.solved())neutral=persistent_.neutral_observer_wish();
#endif
            if(grant_)source_.link->send_observer_control(neutral,grant_);
            renderer_.camera_ready(false);}
        renderer_.finish_render();
        // close can run inside Device::DoRender (for example failed task
        // drain). closing_ blocks every further Viewer frame/render, but
        // stock RenderableBase::~RenderableBase requires !g_bRendering.
        // Revoke evidence now and keep native meshes/spatial rows until
        // the stock deferred disconnect calls the outer owner's clear().
#if defined(OXRMP_PREPARED_GUEST_ACTOR)
        prepared_.retire();
#endif
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        sleep_state_.reset();sleep_answered_=false;sleep_yes_held_=sleep_no_held_=false;dialogue_.clear();managed_input_.clear();managed_actions_.clear();persistent_.release_managed(source_);persistent_.retire();
#endif
        journal_.clear();actions_.clear();
        request_disconnect();
    }
    void IR_OnActivate()override{if(control_)input_.focus(!journal_.visible());
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        managed_input_.focus(control_&&!journal_.visible());managed_actions_.focus(control_&&!journal_.visible());
#endif
    }
    void IR_OnDeactivate()override{if(control_){input_.focus(false);actions_.lose_focus();}
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        dialogue_.blur();managed_input_.focus(false);managed_actions_.focus(false);
#endif
        IInputReceiver::IR_OnDeactivate();}
    void IR_OnKeyboardPress(int key)override{
        if(closing_)return;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        if(sleep_key(key,true))return;
#endif
        if(journal_press(key))return;
        if(key==SDL_SCANCODE_ESCAPE){
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
            if(persistent_mode_&&persistent_.managed()&&dialogue_.active()){dialogue_.key(9,true,managed_dialogue_display::input_frame());return;}
#endif
            close();return;
        }
        keyboard(key,true);
    }
    // A local journal blocks every gameplay press, but an observed release
    // must clear the old physical latch even while that page has focus.
    // keyboard(false) never queues a native action or changes selection.
    void IR_OnKeyboardRelease(int key)override{if(!closing_)keyboard(key,false);}
    void IR_OnMouseMove(int x,int y)override{if(!control_||closing_||journal_.visible())return;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        if(persistent_mode_&&persistent_.solved()){if(!sleep_active())managed_input_.mouse(x,y);return;}
#endif
        input_.mouse(x,y);
    }
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    void IR_OnMousePress(int key)override{
        if(persistent_mode_&&key==MOUSE_1){
            if(closing_||journal_.visible()||!control_||!persistent_.motion_receipt()||dialogue_.active()||sleep_active())managed_actions_.update({},false);
            managed_actions_.trigger(true);return;
        }
        if(!closing_&&!journal_.visible()&&persistent_mode_&&persistent_.solved()&&key==MOUSE_2)managed_input_.key(ManagedViewInput::precision,true);
    }
    void IR_OnMouseRelease(int key)override{
        if(persistent_mode_&&key==MOUSE_1){managed_actions_.trigger(false);return;}
        if(persistent_mode_&&key==MOUSE_2)managed_input_.key(ManagedViewInput::precision,false);
    }
#endif
    void IR_OnControllerPress(int key,const ControllerAxisState&)override{
        if(GetBindedAction(key)==kQUIT){if(!journal_.visible())close();else (void)journal_press(SDL_SCANCODE_ESCAPE);}
    }
    void OnFrame()override{
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        managed_health_.reset(); // no previous frame's stale HP
        managed_psy_.reset(); // only a current admitted native V6 psyche
        party_radar_.clear(); // no previous frame's stale party position
#endif
        if(closing_)return;
        if(!renderer_.live()||!level_matches(level_,source_)||!pInput||pInput->CurrentIR()!=this||
           !Device.b_is_Ready||Device.dwPrecacheFrame||!environment_valid()||
           Engine.Event.Peek("KERNEL:disconnect")||Engine.Event.Peek("KERNEL:quit")){close();return;}
        const auto now=Clock::now();
        if(now>=next_assets_){next_assets_=now+std::chrono::seconds(1);
            if(!source_.world.current(source_.link->world(),&level_)){close();return;}}
        const auto receipt=receive();
        if(receipt==Receipt::waiting&&control_&&now<wait_until_){
            waiting_frame_=Device.dwFrame;return;
        }
        if(receipt!=Receipt::accepted){close(receipt==Receipt::authority_lost);return;}
        if(control_&&!renderer_.camera_ready(true)){close();return;}
        const auto phase=pump_actions(now);
#if defined(OXRMP_PREPARED_GUEST_ACTOR)
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        if(persistent_mode_){
            if(!persistent_.frame(source_,grant_,phase,now)){
                // A former acknowledged owner may vanish before the old
                // offer is withdrawn. Retry only a freshly verified newer
                // world image; do not loop on this failed local context.
                close(true);return;
            }
            journal_.update_markers({});
            if(persistent_.active()){
                const auto frame=persistent_.camera();
                bool applied=false,authority_lost=false;
                try{
                    // This visit polls independently of receive(). A save,
                    // transition or disconnect can revoke the exact checked
                    // offer between them. Only a false visit proves lost
                    // authority; a callback failure/throw is still local.
                    if(frame)authority_lost=!source_.link->visit([&](const Endpoint& peer,const bootstrap::Offer& offer){
                        if(!scene_.apply_prepared_camera(peer,offer,*frame)||!persistent_.begin_scene_rows())return;
                        scene_.update(peer,offer);
                        // Every detached renderer-only particle must be
                        // made/retired inside this same exact scene seam.
                        const auto weather=peer.native_atmosphere_view(offer);
                        try{idle_particles_.frame(g_pGamePersistent->Environment(),weather);}catch(...){idle_particles_.clear();}
                        try{burst_particles_.frame(g_pGamePersistent->Environment(),weather);}catch(...){burst_particles_.discard_visuals();}
                        auto rows=scene_.registered_rows(peer,offer);
                        const auto particles=idle_particles_.registered_rows();const auto bursts=burst_particles_.registered_rows();
                        if(!rows||!particles||!bursts)return;
                        rows->insert(rows->end(),particles->begin(),particles->end());
                        rows->insert(rows->end(),bursts->begin(),bursts->end());
                        applied=guest_actor::scene_rows::normalize(*rows)&&persistent_.publish_scene_rows(*rows);
                    });
                }catch(...){applied=false;}
                if(!applied){close(authority_lost);return;}
                if(!persistent_.managed_frame(source_,grant_)){close(true);return;}
                native_party_sleep_frame(now);
                dialogue_frame(now);
                quest_marker_frame();
                managed_action_frame();
            }
        }else
#endif
        if(native_preparation_&&!prepared_.frame(level_,source_,grant_,phase,now)){close();return;}
#else
        (void)phase;
#endif
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        const auto managed_receipt=persistent_mode_?persistent_.motion_receipt():std::nullopt;
        if(managed_receipt){
            managed_health_=persistent_.verified_health(now);
            managed_psy_=persistent_.verified_psy(now);
            if(!dialogue_.active()&&!journal_.visible())try{
                if(!source_.link->visit([&](const Endpoint& peer,const bootstrap::Offer& offer){
                    party_radar_=managed_party_radar::capture(peer,offer,managed_receipt->host,managed_receipt->role,level_.ObjectSpace.GetBoundingVolume());
                }))party_radar_.clear();
            }catch(...){party_radar_.clear();}
        }
        if(managed_receipt&&!rejoin_origin_&&native_managed_requested()){
            try{
                rejoin_origin_=source_.link->rejoin_origin(managed_receipt->role);
                // Remember only the actual acknowledged prior role, even
                // with automatic retry disabled. A later explicit title
                // Join can prove a fresh host incarnation independently.
                if(rejoin_origin_)managed_rejoin::explicit_history().remember(*rejoin_origin_);
            }catch(...){}
        }
        if(managed_receipt&&!dialogue_.active()&&!journal_.visible()&&!sleep_active()){
            if(!managed_input_.activate(*managed_receipt)){close();return;}
        }else managed_input_.suspend(dialogue_.active()||journal_.visible()||sleep_active());
#endif
        if(control_&&now>=next_input_){
            next_input_=now+std::chrono::milliseconds(33);
            auto wish=input_.sample();
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
            if(persistent_mode_&&persistent_.solved()){
                // Once the actual solver owns this body, OC is neutral
                // heartbeat only, including look. The uniquely acknowledged
                // typed managed channel is the ONLY movement intent source.
                wish=persistent_.neutral_observer_wish();
                if(managed_receipt){
                    auto intended=managed_input_.sample();
                    if(!intended)intended=persistent_.stationary_managed_wish(now);
                    if(intended)(void)persistent_.send_motion(source_,grant_,*intended);
                }
            }
#endif
            source_.link->send_observer_control(wish,grant_);
        }
        // No CGamePersistent::OnFrame (would be SP scripts/scheduler). This
        // uses only sky renderer assets and physical bounds loaded locally.
        g_pGamePersistent->SpatialSpace.update();
        g_pGamePersistent->SpatialSpacePhysic.update();
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        if(persistent_mode_&&persistent_.active()){
            try{
                std::optional<native_atmosphere::Presentation> weather;
                if(!source_.link->visit([&](const Endpoint& peer,const bootstrap::Offer& offer){weather=peer.native_atmosphere_view(offer);}))weather.reset();
                guest_level_modifiers::Scope modifiers(g_pGamePersistent->Environment(),level_modifiers_);
                atmosphere_.frame(g_pGamePersistent->Environment(),weather);
            }catch(...){close();return;}
        }else
#endif
        {
            g_pGamePersistent->Environment().OnFrame();
        }
        render_frame_=Device.dwFrame;
    }
    void OnRender()override{
        if(closing_||!renderer_.live())return;
        if(control_&&!grant_&&waiting_frame_==Device.dwFrame){
            const bool clear_before=psDeviceFlags.test(rsClearBB);
            psDeviceFlags.set(rsClearBB,true);Device.Clear();psDeviceFlags.set(rsClearBB,clear_before);
            if(auto* font=UI().Font().pFontLetterica18Russian){
                font->SetColor(0xffe6d9ba);font->Out(20,25,"OXRMP: WAITING FOR HOST BODY  |  ESC: MENU");
                UI().RenderFont();
            }
            return;
        }
        if(render_frame_!=Device.dwFrame)return;
        // Device::DoRender owns RenderBegin/End/Present. We never issue those
        // calls ourselves, never invoke CLevel::OnRender or game/actor HUD.
        GEnv.Render->BeforeWorldRender();
        GEnv.Render->Calculate();
        GEnv.Render->Render();
        GEnv.Render->AfterWorldRender();
        if(!renderer_.finish_render()){close();return;}
        if(!presented_)Msg(control_?"OXRMP: checked host body observer render callbacks completed (GPU present not certified)":
            "OXRMP: read-only spectator native render callbacks completed (GPU present not certified)");
        presented_=true;
        auto* font=UI().Font().pFontLetterica18Russian;
        if(font){
            if(journal_.visible()){journal_.draw();UI().RenderFont();return;}
            font->SetColor(0xffe6d9ba);font->Out(20,25,control_?"OXRMP: PRIVATE HOST BODY  |  WASD + MOUSE  |  X: SPRINT  |  ESC: MENU":"OXRMP: READ-ONLY HOST CAMERA  |  ESC: MENU");
#if defined(OXRMP_PREPARED_GUEST_ACTOR)
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
            if(persistent_mode_)font->Out(20,50,"%s",persistent_.text());
            else
#endif
            if(native_preparation_)font->Out(20,50,"%s",prepared_.text());
#endif
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
            const auto journal_bottom=journal_.draw(persistent_mode_?140.f:54.f,persistent_mode_&&persistent_.managed()?1u:UINT32_MAX);
            if(persistent_mode_){
                if(persistent_.managed()){
                    managed_dialogue_display::draw(dialogue_);managed_action_display::draw(managed_actions_,font,journal_bottom);
                    if(sleep_state_&&sleep_state_->vote!=native_party_sleep::Vote::idle&&
                       (sleep_active()||Clock::now()-sleep_changed_<std::chrono::seconds(5))){
                        using Vote=native_party_sleep::Vote;
                        const auto v=sleep_state_->vote;const auto ru=observer_action_display::russian();
                        const auto message=v==Vote::pending?(sleep_answered_?journal_view::tr(ru,"Vote sent; waiting for host",u8"Голос отправлен; ждём хоста"):journal_view::tr(ru,"Host requests sleep: F8 accept / F9 decline",u8"Хост предлагает сон: F8 согласие / F9 отказ")):
                            v==Vote::consented?journal_view::tr(ru,"You accepted; waiting for party / host",u8"Вы согласились; ждём всех игроков и хоста"):
                            v==Vote::executing?journal_view::tr(ru,"Host is executing shared sleep",u8"Хост выполняет общий сон"):
                            v==Vote::committed?journal_view::tr(ru,"Shared sleep confirmed by host",u8"Общий сон подтверждён хостом"):
                            v==Vote::declined?journal_view::tr(ru,"Sleep declined",u8"Сон отклонён"):journal_view::tr(ru,"Sleep cancelled",u8"Сон отменён");
                        const auto old=font->GetColor();font->SetColor(0xffe6d9ba);
                        const auto bytes=journal_view::font_bytes(message,font->IsMultibyte(),ru);
                        font->Out(20.f,100.f,"%s (%u h)",bytes.c_str(),unsigned(sleep_state_->hours));font->SetColor(old);
                    }
                    if(!dialogue_.active())managed_party_radar::draw(font,party_radar_);
                    // Pure presentation from this owner frame's exact solved
                    // health, not the story actor, cached meter or local prediction.
                    if(managed_health_&&Device.dwWidth>=320&&Device.dwHeight>=240){
                        const auto old=font->GetColor();const auto hp=unsigned(*managed_health_);
                        font->SetColor(hp<=250?0xffef6666:0xffe6d9ba);
                        font->Out(float(Device.dwWidth)-155.f,float(Device.dwHeight)-45.f,"HP %u.%u%%",hp/10,hp%10);
                        font->SetColor(old);
                    }
                    if(managed_psy_&&Device.dwWidth>=320&&Device.dwHeight>=240){
                        const auto old=font->GetColor();const auto psi=unsigned(std::lround(managed_wound::value(*managed_psy_)*1000.f));
                        font->SetColor(psi<=250?0xffef6666:0xffb5caff);
                        font->Out(float(Device.dwWidth)-155.f,float(Device.dwHeight)-65.f,"PSY %u.%u%%",psi/10,psi%10);
                        font->SetColor(old);
                    }
                }
                observer_action_display::draw(actions_,true,dialogue_.active()?0.f:managed_party_radar::reserve_right(party_radar_));
            }
            else
#else
            journal_.draw();
#endif
            observer_action_display::draw(actions_);
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
            if(persistent_mode_&&persistent_.active()){
                scene_.draw_npc_name(font);
                scene_.draw_census_status(font);
                font->Out(20,75,"%s%s",atmosphere_.status().data(),level_modifiers_.available()?"":" | LEVEL MODIFIERS UNAVAILABLE");
                if(!atmosphere_.shelter().empty())font->Out(20,95,"%s",atmosphere_.shelter().c_str());
            }
#endif
            UI().RenderFont();
        }
    }
    void clear()noexcept{
        // Only the stock owner inverse may destroy models. A teardown inside
        // RenderBegin/End or without our exact drained renderer is invalid.
        if(g_bRendering)std::abort();
        if(registered_){
            Device.seqFrame.Remove(this);Device.seqRender.Remove(this);registered_=false;
        }
        if(captured_){if(pInput)IR_Release();captured_=false;}
        if(grab_saved_){if(pInput)pInput->GrabInput(old_grab_);grab_saved_=false;}
        if(renderer_acquired_&&!renderer_.finish_render())std::abort();
        scene_.clear();journal_.clear();actions_.clear(); // renderer + native spatial space still live
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        burst_particles_.clear();idle_particles_.clear(); // renderer-only particle visuals; no stock scheduler or game object
        atmosphere_.clear(); // native renderer descriptor refs after exact drain, before environment/renderer teardown
        sleep_state_.reset();sleep_answered_=false;sleep_yes_held_=sleep_no_held_=false;dialogue_.clear();managed_input_.clear();managed_actions_.clear();persistent_.release_managed(source_);persistent_.clear(); // exact actual actor/view/row/body/Game then solver
#endif
#if defined(OXRMP_PREPARED_GUEST_ACTOR)
        prepared_.clear(); // owner's event teardown, never inside render callback
#endif
        renderer_.clear();renderer_acquired_=false; // every spectator camera task completed synchronously
        if(g_pGamePersistent==nullptr)return;
        g_pGamePersistent->ShowLoadingScreen(false);
        outcome=control_?(presented_?Outcome::control_closed:Outcome::control_unavailable):
            (presented_?Outcome::spectator_closed:Outcome::spectator_unavailable);
    }
};
std::unique_ptr<Viewer> viewer;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
// All UI/engine work remains on the title owner thread. Existing asynchronous
// jobs verify immutable file bytes and world GUIDs; no stock save is opened
// for writing or loaded by a client. A later scene uses a completely new
// Ticket, no retained local CActor/Game/body/role or input state.
class RejoinRunner final{
    managed_rejoin::Retry retry_;
    dropin_menu::Probe probe_;
    dropin_menu::Flow<dropin_menu::Probe> flow_{probe_};
    std::optional<dropin_local::Manifest> candidate_;
    std::uint64_t check_at_{},asset_job_{};
    bool configured(const managed_rejoin::Origin& origin)const{
        const auto cfg=menu_session::effective();
        return native_auto_rejoin_requested()&&dropin_local::opt_in()&&cfg.role==menu_session::Role::client&&cfg.shared_campaign&&
            std::string_view(cfg.address)=="127.0.0.1"&&cfg.port==origin.port&&dropin_local::configured()==origin.transfer;
    }
    void reset_attempt(){
        flow_.cancel();probe_.forget_surface();probe_.clear_requirement();candidate_.reset();asset_job_=0;
    }
    void fail(){
        cancel();Msg("OXRMP: automatic rejoin ended; the cooperative menu can verify a new host snapshot manually");
    }
public:
    void arm(managed_rejoin::Origin origin){
        if(!configured(origin))return;
        cancel();
        if(retry_.arm(std::move(origin),dropin_menu::time_ms()))
            Msg("OXRMP: waiting for a current verified host snapshot; a title key or click cancels automatic rejoin");
    }
    void cancel(){reset_attempt();retry_.clear();check_at_=0;}
    void tick(){
        const auto* old=retry_.source();if(!old)return;
        const auto now=dropin_menu::time_ms();
        if(!retry_.live(now)||!configured(*old)||Engine.Event.Peek("KERNEL:quit")){fail();return;}
        if(loading||disconnect_requested)return; // actual native inverse still running
        if(g_pGameLevel||pending||Engine.Event.Peek("KERNEL:start")){cancel();return;}
        if(!g_pGamePersistent||!g_pGamePersistent->IsMainMenuActive()||
           Engine.Event.Peek("KERNEL:disconnect")||!Device.b_is_Ready)return;
        if(flow_.busy()){flow_.tick(now);if(flow_.busy())return;}
        if(candidate_){
            if(flow_.result()!=dropin_menu::Result::verified_locked||!probe_.surface_current()){
                reset_attempt();if(retry_.global_exhausted())fail();return;
            }
            if(!asset_job_){
                if(remote_entry::inspect_mounted(probe_.observed_level())!=remote_entry::Assets::present){fail();return;}
                asset_job_=world_asset::archive_job().start(probe_.observed_world());
                // Another archive scan may still own the asynchronous job.
                // Keep this exact verified Probe while it finishes.
                return;
            }
            std::optional<world_asset::Match> asset;
            const auto checked=world_asset::archive_job().result(asset_job_,&asset);
            if(!checked)return;
            asset_job_=0;
            const auto actual=dropin_local::discover(old->transfer);
            if(!asset||!actual||!dropin_local::same(*actual,*candidate_)){
                reset_attempt();if(!asset||retry_.global_exhausted())fail();return;
            }
            auto ticket=probe_.take_surface();
            if(!ticket||!RendererLease::available()||!asset->current(ticket->world(),nullptr)||
               !ticket->authorize_rejoin(retry_,*candidate_,now)){
                // A verified offer can expire while the host is loading, or
                // the profile store can still be locked by its native writer.
                // Discard the whole ticket; repeat only a fresh Probe within
                // the bounded candidate/session retry, never reuse the token.
                reset_attempt();return;
            }
            // This exact Probe attempt is reserved, but the stock surface
            // queue independently rechecks authority and committed manifest.
            // Its clean false path precedes pending.emplace and KERNEL:start:
            // the host may have saved/changed map during this last check.
            // Burn the old Ticket, not the whole bounded rejoin opportunity.
            // Once a queue was actually accepted (or threw), never retry an
            // uncertain native load; the ordinary teardown owns that path.
            const bool queued=queue(std::move(ticket),*asset);
            if(!retry_.queue_result(queued)){fail();return;}
            if(queued){
                cancel();
                Msg("OXRMP: current host snapshot verified; reopening the guest frontend with a new pairing");
            }else{
                reset_attempt();if(retry_.global_exhausted())fail();
            }
            return;
        }
        if(now<check_at_)return;
        check_at_=now+managed_rejoin::retry_ms;
        if(retry_.global_exhausted()){fail();return;}
        const auto actual=dropin_local::discover(old->transfer);if(!actual)return;
        const auto binding=dropin_local::configured()==old->transfer?dropin_member::configured_binding(actual->target,actual->campaign):std::nullopt;
        if(!binding||!managed_rejoin::compatible(*old,*actual,*binding,old->transfer,old->port)){fail();return;}
        if(!managed_rejoin::candidate(*old,*actual,*binding,old->transfer,old->port))return; // still needs fresh live Probe proof
        if(!retry_.nominate(*actual)||retry_.candidate_exhausted())return; // await a newer committed destination
        const auto group=managed_rejoin::returning_status(*old,*actual);
        if(group==managed_rejoin::GroupRead::retry)return; // same local store lock, no probe spent
        if(group!=managed_rejoin::GroupRead::verified){retry_.reject_candidate(*actual);return;} // no starter or unknown group
        if(!retry_.attempt(*actual,now))return;
        candidate_=*actual;probe_.require_candidate(*candidate_);
        flow_.start({true,true,true,true,"127.0.0.1",old->port},now);
    }
};
RejoinRunner& auto_rejoin(){static RejoinRunner runner;return runner;}
void arm_auto_rejoin(managed_rejoin::Origin one){auto_rejoin().arm(std::move(one));}
#endif
#if defined(OXRMP_REMOTE_STATIC_SCENE)
// Title owner uses the very same authenticated preflight, actual mounted
// content jobs, private import and bounded native loading challenge as an
// explicit Join. Only a value-only exact admitted member origin survives;
// each retry constructs a fresh Endpoint and native installation lifetime.
class RemoteRejoinRunner final{
    std::optional<remote_join_menu::ResumeOrigin> origin_;
    remote_join_menu::Probe probe_;
    remote_join_menu::Flow<remote_join_menu::Probe> flow_{probe_};
    remote_join_menu::InviteEntry empty_;
    using Clock=std::chrono::steady_clock;
    Clock::time_point next_{};
    bool reserving_{};
    void reset_attempt()noexcept{reserving_=false;flow_.cancel();probe_.stop();empty_.clear();}
    void finish()noexcept{cancel();Msg("OXRMP: automatic authenticated reconnect ended; use the cooperative menu for another join");}
public:
    void arm(remote_join_menu::ResumeOrigin origin){
        cancel();
        const auto now=Clock::now();
        // A retired VPN adapter is precisely why this previously admitted
        // origin may need a retry. Syntax and the exact durable member are
        // enough to arm the existing finite timer, NEVER to open a socket.
        // Re-check the actual route/interface before each genuine probe.
        // A previously admitted durable member may be temporarily unreadable
        // while the protected local vault is busy. Arm the bounded timer;
        // every actual probe independently requires its exact fresh lookup.
        if(!origin.valid()||!checkpoint_ipv4_candidate(origin.host.c_str())||!origin.begin_retry(now))return;
        origin_.emplace(std::move(origin));next_=now;
        Msg("OXRMP: reconnecting the same saved cooperative member after authoritative link loss; any title action cancels");
    }
    void cancel()noexcept{reset_attempt();origin_.reset();next_={};}
    void tick(){
        if(!origin_)return;
        const auto now=Clock::now();
        if(!origin_->retry_live(now)||Engine.Event.Peek("KERNEL:quit")){finish();return;}
        if(loading||disconnect_requested)return; // actual old actor/Game/input/render inverse still owns the Level
        if(g_pGameLevel||pending||remote_pending||Engine.Event.Peek("KERNEL:start")){cancel();return;}
        if(!g_pGamePersistent||!g_pGamePersistent->IsMainMenuActive()||Engine.Event.Peek("KERNEL:disconnect")||!Device.b_is_Ready)return;
        if(reserving_){
            const auto outcome=probe_.poll_verified_scene(&*origin_);
            if(outcome==remote_join_menu::SceneQueueStatus::waiting)return;
            if(outcome==remote_join_menu::SceneQueueStatus::queued){
                // The exact fresh candidate owns the native map lifecycle
                // and carries ONLY the old admitted value retry budget.
                // Local resource failure is still non-retryable.
                cancel();Msg("OXRMP: reconnect candidate verified; reopening native cooperative scene");return;
            }
            reset_attempt();next_=now+std::chrono::milliseconds(managed_rejoin_timing::probe_retry_ms);return;
        }
        if(flow_.busy()||flow_.verified_only()){
            flow_.tick(dropin_menu::time_ms());
            if(flow_.busy())return;
            if(flow_.verified_only()){
                if(!remote_map_available()){finish();return;}
                reserving_=probe_.reserve_verified_scene(true);
                if(reserving_)return;
            }
            // Authentication or exact mounted-content mismatch is not
            // cured by waiting. A closed source/offline/transient transfer
            // is allowed only a new bounded fresh probe of the same identity.
            if(flow_.result()==remote_join_menu::Result::auth_failed||flow_.result()==remote_join_menu::Result::content_mismatch){finish();return;}
            reset_attempt();next_=now+std::chrono::milliseconds(managed_rejoin_timing::probe_retry_ms);return;
        }
        if(now<next_||origin_->waiting_probe_slot(now))return;
        if(origin_->retry_attempts>=managed_rejoin_timing::total_attempts){finish();return;}
        // Missing/revoked/temporarily unreadable saved member or VPN route
        // is not a connection. Fail closed and wait within the ORIGINAL
        // deadline without consuming attempts. Neither check creates an
        // actor, a key, or a socket; the actual Probe independently repeats
        // both checks before opening the exact authenticated connection.
        const bool member_available=origin_->durable();
        const bool route_available=member_available&&probe_.valid_endpoint(origin_->host);
        if(!member_available||!route_available){
            next_=now+std::chrono::milliseconds(managed_rejoin_timing::probe_retry_ms);return;
        }
        if(!origin_->next_attempt(now,member_available,route_available)){finish();return;}
        probe_.require_resume(*origin_);
        flow_.start({true,true,true,origin_->host,origin_->port,true},empty_,dropin_menu::time_ms());
        if(!flow_.busy()){reset_attempt();next_=now+std::chrono::milliseconds(managed_rejoin_timing::probe_retry_ms);}
    }
};
RemoteRejoinRunner& remote_auto_rejoin(){static RemoteRejoinRunner runner;return runner;}
void arm_remote_rejoin(remote_join_menu::ResumeOrigin origin){remote_auto_rejoin().arm(std::move(origin));}
void cancel_remote_rejoin()noexcept{try{remote_auto_rejoin().cancel();}catch(...){}}
#endif
}
void rejoin_tick() noexcept{
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    try{auto_rejoin().tick();}catch(...){auto_rejoin().cancel();}
#endif
#if defined(OXRMP_REMOTE_STATIC_SCENE)
    try{remote_auto_rejoin().tick();}catch(...){cancel_remote_rejoin();}
#endif
}
void cancel_rejoin() noexcept{
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    try{auto_rejoin().cancel();}catch(...){}
#endif
#if defined(OXRMP_REMOTE_STATIC_SCENE)
    cancel_remote_rejoin();
#endif
}
Outcome last() noexcept{return outcome;}
#if defined(_WIN32)&&defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
bool remote_map_available()noexcept{
#if defined(OXRMP_REMOTE_STATIC_SCENE)
    return CallOfPripyatMode&&!GEnv.isDedicatedServer&&RendererLease::remote_available();
#else
    return false;
#endif
}
#endif
#if defined(OXRMP_REMOTE_STATIC_SCENE)
bool queue_remote(std::unique_ptr<Endpoint> socket,remote_checkpoint::VerifiedImport imported,mounted_content::Match mounted,
    checkpoint_transfer::LoadReservation reservation,lifetime::Owner reservation_owner,bool explicit_intent,
    std::optional<remote_join_menu::ResumeOrigin> resume,std::optional<remote_join_menu::ResumeOrigin> prior_retry) noexcept{
    const char* stage="title-route";
    const auto refuse=[&](){Msg("! OXRMP: remote native route refused at %s",stage);return false;};
    try{
        // A stock renderer_r2 setting may be a mode of xrRender_R4.dll.
        // Query the actual active renderer capability, never its UI label.
        if(!explicit_intent)return refuse();
        if(!remote_map_available()){stage="active-renderer-capability";return refuse();}
        if(!socket||loading||pending||remote_pending||g_pGameLevel||
           !g_pGamePersistent||!g_pGamePersistent->m_pLoadingScreen||!g_pGamePersistent->IsMainMenuActive()||
           Engine.Event.Peek("KERNEL:start")||Engine.Event.Peek("KERNEL:disconnect")||Engine.Event.Peek("KERNEL:quit"))return refuse();
        stage="resume-origin";
        if(resume&&!resume->matches(imported.offer(),imported.manifest().world,imported.member()))return refuse();
        if(prior_retry&&(!resume||!prior_retry->observed_candidate(imported.offer(),imported.manifest().world,imported.member(),
               remote_join_menu::ResumeOrigin::Clock::now())))return refuse();
        RemotePending source(std::move(socket),std::move(imported),std::move(mounted),std::move(reservation),std::move(reservation_owner),std::move(resume),std::move(prior_retry));
        stage="load-reservation";if(!source.reservation_current())return refuse();
        stage="private-save-isolation";if(!source.imported.isolated_from(RemotePending::saves()))return refuse();
        stage="fresh-completed-receipt";const auto fresh=source.current();
        if(!fresh||!source.imported.receipt_bytes_current(*fresh)||!source.reservation_current())return refuse();
        stage="signed-load-start";if(!source.socket->begin_checkpoint_native_load(source.reservation,true))return refuse();
        // Begin invalidated the short receipt now; old queued pulses can
        // never be used to renew it after the engine thread returns. Keep
        // the potentially slow exact disk and mounted source pass inside
        // the bounded, no-gameplay hold, BEFORE deferring native creation.
        stage="held-reservation";if(!source.reservation_current())return refuse();
        stage="mounted-content-readback";if(!source.mounted.current())return refuse();
        stage="private-image-readback";if(!source.reserved_disk())return refuse();
        stage="local-map-files";if(remote_entry::inspect_mounted(source.level())!=remote_entry::Assets::present||!source.reservation_current())return refuse();
        stage="queue-native-event";remote_pending.emplace(std::move(source));outcome=Outcome::none;
        Engine.Event.Defer("KERNEL:start",0,u64(xr_strdup(remote_route)));
        Msg("OXRMP: remote native map event queued (private image, no stock Ready)");return true;
    }catch(...){remote_pending.reset();return refuse();}
}
#endif
bool queue(std::unique_ptr<Ticket> observed,const world_asset::Match& asset){
#if defined(OXRMP_REMOTE_STATIC_SCENE)
    if(remote_pending)return false;
#endif
    if(!enabled()||!dropin_local::opt_in()||!observed||!stock_name(observed->level())||loading||pending||g_pGameLevel||
       !g_pGamePersistent||!g_pGamePersistent->m_pLoadingScreen||!g_pGamePersistent->IsMainMenuActive()||GEnv.isDedicatedServer||!CallOfPripyatMode||!observed->managed_pairing_authorized()||!observed->current()||!observed->rejoin_still_current()||!observed->initial_pairing_still_current()||!asset.current(observed->world(),nullptr)||
       Engine.Event.Peek("KERNEL:start")||Engine.Event.Peek("KERNEL:disconnect")||Engine.Event.Peek("KERNEL:quit"))return false;
    if(observed->native_actor_capable()!=native_actor_requested())return false;
    if(spectator_requested()){
        if(!RendererLease::available())return false;
        if(control_requested()){
            if(!observed->control_capable())return false; // no request before verified native scene
        }else{
            bool camera=false;
            if(!observed->visit([&](const Endpoint& peer,const bootstrap::Offer& offer){
                camera=peer.npc_camera_view(offer).has_value();
            })||!camera)return false;
        }
    }
    pending.emplace(Pending{std::move(observed),asset
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        ,guest_frontend::Reservation(native_persistent_requested())
#endif
    });outcome=Outcome::none;
    // Let the application close the title menu, allocate ONE proper CLevel and
    // invoke net_Start. No host paths, peer strings, script or console command.
    Engine.Event.Defer("KERNEL:start",0,u64(xr_strdup(route)));return true;
}
bool start(CLevel& level,const char* server,const char* client){
#if defined(OXRMP_REMOTE_STATIC_SCENE)
    const bool remote=client&&std::strcmp(client,remote_route)==0;
    if(remote||remote_pending){
        // A forged/manual sentinel, missing reservation or conflicting
        // stock route may not fall through to ordinary SP/Ready.
        auto source=std::move(remote_pending);remote_pending.reset();pending.reset();
        loading=&level;outcome=Outcome::cancelled;disconnect_requested=false;
        const char* stage="cold-level-claim";
        try{
            if(!server&&remote&&source&&source->owner()&&remote_map_available()&&cold(level)&&!level.pLevel&&
               source->frontend.start(&level,true,true)==guest_frontend::Start::restricted&&level.OXRMP_PreparedGuestFrontend()){
                stage="reserved-image";
                // No Endpoint poll or generic Completed during the blocking
                // load. The bounded single-use reservation grants only local
                // static acquisition, not restored transport authority.
                if(!source->reserved_disk()){
                    // A host may retire this exact reservation while the
                    // genuine replacement is starting. Retry only after
                    // independently proving local private bytes/resources;
                    // a corrupted or missing local file is not link loss.
                    if(!source->reservation_current()&&source->imported.private_source_current(RemotePending::saves())&&
                       source->mounted.current_serverless(&level))(void)source->retry_prior_load();
                }else if((stage="serverless-content-before-load",source->mounted.current_serverless(&level))){
                    stage="mounted-level-index";const auto id=mounted_index(source->level());
                    if(id>=0){
                        stage="held-reservation-before-map";
                        if(!source->reservation_current())(void)source->retry_prior_load();
                        else if((stage="stock-static-geometry",acquire_static(level,u32(id)))&&
                                (stage="native-geometry-readback",source->map_current(level))&&
                                (stage="prepared-level-name",level.OXRMP_SetPreparedLevelName(source->level().c_str()))&&
                                (stage="serverless-content-after-load",source->mounted.current_serverless(&level))){
                            // Reached the actual expected map and local
                            // resources. A lost wire reservation here is
                            // distinct from a failed stock map acquisition.
                            stage="held-reservation-after-map";
                            if(!source->reservation_current())(void)source->retry_prior_load();
                            else{
                                stage="remote-scene-open";
                                remote_scene=std::make_unique<RemoteScene>(level,std::move(*source));
                                if(remote_scene->open()){outcome=Outcome::loaded;return true;}
                                remote_scene.reset();
                            }
                        }
                    }
                }
            }
        }catch(...){remote_scene.reset();}
        Msg("! OXRMP: remote static map admission refused at %s; no Ready",stage);
        request_disconnect(true);return true;
    }
#endif
    const bool private_route=client&&std::strcmp(client,route)==0;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    const auto frontend=pending?pending->frontend.start(&level,private_route,native_persistent_requested()):guest_frontend::Start::ordinary;
    if(frontend==guest_frontend::Start::refused||
       (level.OXRMP_PreparedGuestFrontend()&&frontend!=guest_frontend::Start::restricted)){
        // A Level whose immutable native manager was restricted must never
        // fall through to ordinary SP even if queued source/route changed.
        pending.reset();loading=&level;outcome=Outcome::cancelled;disconnect_requested=false;
        request_disconnect(true);return true;
    }
#endif
    if(!private_route){pending.reset();return false;}
    auto source=std::move(pending);pending.reset();outcome=Outcome::cancelled;
    // No native network stages or standard game cleanup may run on this branch.
    // Even a manually typed sentinel never creates a world or opens a socket.
    loading=&level;disconnect_requested=false;
    if(!server&&enabled()&&dropin_local::opt_in()&&source&&cold(level)&&!level.pLevel&&source->link->managed_pairing_authorized()&&
       source->link->current()&&source->link->rejoin_still_current()&&source->link->initial_pairing_still_current()&&
       source->world.current(source->link->world(),&level)){
        const auto id=mounted_index(source->link->level());
        if(id>=0&&acquire_static(level,u32(id))&&verified(level,*source)){
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
            if(frontend==guest_frontend::Start::restricted&&
                (!level.OXRMP_PreparedGuestFrontend()||!level.OXRMP_SetPreparedLevelName(source->link->level().c_str()))){
                request_disconnect(true);return true;
            }
#endif
            if(spectator_requested()){
                viewer=std::make_unique<Viewer>(level,std::move(*source));
                if(viewer->open())return true; // stock LoadEnd runs before the first frame
                viewer.reset();
                outcome=control_requested()?Outcome::control_unavailable:Outcome::spectator_unavailable;
            }else{
            remote_npc_display::Scene scene;
            const bool exact=source->link->visit([&](const Endpoint& peer,const bootstrap::Offer& offer){
                scene.update(peer,offer);
            });
            scene.clear(); // before app destroys the verified spatial and renderer resources
            if(exact)outcome=Outcome::loaded;
            if(exact)Msg("OXRMP: static surface loaded %s, %u local collision triangles, no stock game or actor",source->link->level().c_str(),
                level.ObjectSpace.GetStaticModel()->get_tris_count());
            }
        }
    }
    if(outcome!=Outcome::loaded)Msg("OXRMP: static surface refused or changed; no Ready");
    request_disconnect(true);
    return true;
}
bool stop(CLevel* level) noexcept{return level&&loading==level;}
bool owned(const IGame_Level* level) noexcept {return level&&loading&&level==loading;}
void leave(){
#if defined(OXRMP_REMOTE_STATIC_SCENE)
    if(remote_scene){remote_scene->leave();return;}
#endif
    if(viewer)viewer->close();else if(loading)request_disconnect();
}
void cleanup(CLevel* level) noexcept{if(stop(level)){
#if defined(OXRMP_REMOTE_STATIC_SCENE)
    remote_scene.reset();
#endif
    viewer.reset();
}}
void destroyed(CLevel* level) noexcept {
    if(stop(level)){cleanup(level);loading=nullptr;disconnect_requested=false;}
}
}

#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
namespace oxrmp::guest_frontend {
Claim claim_level(CLevel* level)noexcept{
#if defined(OXRMP_REMOTE_STATIC_SCENE)
    if(static_surface::remote_pending)return static_surface::remote_pending->frontend.claim(level);
#endif
    if(!static_surface::pending)return Claim::ordinary;
    return static_surface::pending->frontend.claim(level);
}
bool native_context(const CLevel* level)noexcept{return static_surface::persistent_frontend_owner&&static_surface::persistent_frontend_owner->context(level);}
}
#endif
