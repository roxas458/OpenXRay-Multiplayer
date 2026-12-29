#pragma once
// Native CoP dialog; assets are looked up in the player's existing installation.
#include "menu_session.hpp"
#include "menu_preferences.hpp"
#include "menu_entry.hpp"
#include "dropin_menu_probe.hpp"
#include "dropin_menu_text.hpp"
#include "remote_level_entry_native.hpp"
#include "world_asset_native.hpp"
#include "static_surface_entry.hpp"
#include "spectator_renderer.hpp"
#include "checkpoint_options.hpp"
#include "menu_text.hpp"
#include "peer_name_edit.hpp"
#include "coop_menu_widgets.hpp"
#include "peer_identity_native.hpp"
#include "runtime_api.hpp"
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
#include "remote_join_probe.hpp"
#include "remote_join_menu_text.hpp"
#include "remote_ip_approval_menu.hpp"
#define OXRMP_MENU_REMOTE_PREFLIGHT 1
#define OXRMP_MENU_EXPLICIT_ADMISSION_CONTROLS 1
#endif
#include "ui/UIDialogWnd.h"
#include "xrUICore/Buttons/UI3tButton.h"
#include "xrUICore/EditBox/UIEditBox.h"
#include <string>
#include <chrono>
#include <array>
#include <vector>
#include <optional>
namespace oxrmp::coop_menu {
using menu_session::Role;
inline void restore_root();
class Dialog;
inline void finish_host_route(Dialog&,Entry);
inline std::filesystem::path preference_file(){
    string_path filename;FS.update_path(filename,"$app_data_root$","oxrmp_menu_preferences.txt");
    convert_path_separators(filename);return std::filesystem::path(filename);
}
inline std::optional<menu_session::Settings>& preference(){
    static auto value=[](){try{return menu_preferences::read(preference_file());}catch(...){return std::optional<menu_session::Settings>{};}}();
    return value;
}
inline bool russian() { auto lang=StringTable().GetCurrentLanguage(); return lang.c_str() && !xr_strcmp(lang.c_str(),"rus"); }
class Dialog final: public CUIDialogWnd {
    using Link=menu_session::Link;
    bool ru_=russian(), error_=false, campaign_=false;
    Entry entry_=Entry::settings;
    CUIEditBox *ip_,*port_,*nick_;
    CUI3tButton *host_,*join_,*solo_,*back_,*shared_,*apply_,*mode_;
    CUIStatic *status_,*latency_,*help_,*map_assets_,*world_assets_,*title_,*keys_;
    CUIStatic *frame_,*subtitle_,*ip_label_,*port_label_,*nick_label_,*nick_hint_;
    CUI3tButton* lab_button_=nullptr; // optional explicit legacy probe surface
    bool probe_controls_=false,map_present_=false;
    std::uint64_t guid_job_=0;
    CUI3tButton* surface_=nullptr;
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
    CUI3tButton *remote_button_=nullptr,*invite_button_=nullptr,*local_surface_button_=nullptr,*saved_member_button_=nullptr;
    std::array<CUI3tButton*,bootstrap::max_managed_guests> saved_choice_buttons_{};
    std::vector<personal::Guid> displayed_saved_members_;
    CUI3tButton *admission_accept_=nullptr,*admission_reject_=nullptr,*admission_mode_=nullptr;
    CUIStatic* admission_label_=nullptr;
    std::optional<remote_ip_menu::Presented> displayed_ip_request_;
    bool remote_ip_approval_{},invalid_pasted_invite_{};
    bool displayed_auto_approval_{},displayed_auto_armed_{};
    lifetime::Mark auto_listener_;
    std::chrono::steady_clock::time_point auto_until_{};
    std::chrono::steady_clock::time_point next_room_stats_{};
    lifetime::Mark counted_room_;
    unsigned room_guests_{},room_readers_{},room_waiting_{};
    bool auto_armed(const lifetime::Mark& mark)const noexcept{
        return auto_listener_.same(mark)&&std::chrono::steady_clock::now()<auto_until_;
    }
    void clear_auto_request()noexcept{auto_listener_={};auto_until_={};displayed_auto_armed_=false;}

    remote_join_menu::Probe remote_probe_;
    remote_join_menu::Flow<remote_join_menu::Probe> remote_flow_{remote_probe_};
    remote_join_menu::InviteEntry remote_invite_;
    bool remote_load_wait_{};
    unsigned remote_panel_{}; // 1 cold guest, 2 currently verified native host
    enum class GuestAction { join,cancel,open_map };
    GuestAction displayed_guest_action_=GuestAction::join;
    remote_join_menu::HostState displayed_host_state_=remote_join_menu::HostState::off;
    lifetime::Mark displayed_listener_,close_listener_;
    std::chrono::steady_clock::time_point close_until_{};
    bool displayed_close_{};
    bool close_armed(const lifetime::Mark& mark)const noexcept{
        return close_listener_.same(mark)&&std::chrono::steady_clock::now()<close_until_;
    }
    void clear_close_request()noexcept{close_listener_={};close_until_={};displayed_close_=false;}
    std::string remote_address_;
    std::uint16_t remote_port_{};
    remote_join_menu::Result remote_shown_=remote_join_menu::Result::off;
    remote_join_menu::HostState host_shown_=remote_join_menu::HostState::off;
#endif
    std::optional<world_asset::Match> asset_;
    std::chrono::steady_clock::time_point surface_until_{};
    dropin_menu::Probe probe_;
    dropin_menu::Flow<dropin_menu::Probe> check_{probe_};
    dropin_menu::Result shown_=dropin_menu::Result::off;
    std::chrono::steady_clock::time_point next_stats_{};
    std::optional<std::array<unsigned,15>> layout_stamp_;
    CUIStatic* label(float x,float y,float w,float h,const char* text,u32 color,bool title=false) {
        auto* s=xr_new<MenuLabel>(title);
        s->SetAutoDelete(true); AttachChild(s);
        s->SetWndPos({x,y}); s->SetWndSize({w,h}); s->TextureOff();
        s->SetFont(title?UI().Font().pFontGraffiti32Russian:UI().Font().pFontLetterica18Russian);
        s->SetTextComplexMode(true); s->TextItemControl()->SetColoringMode(false);
        s->SetTextColor(color); s->SetVTextAlignment(valCenter); s->SetText(text); s->Enable(false);
        return s;
    }
    CUIEditBox* edit(float x,float y,float w,bool name=false) {
        CUIEditBox* e=name?static_cast<CUIEditBox*>(xr_new<MenuEdit<NameEdit>>()):static_cast<CUIEditBox*>(xr_new<MenuEdit<CUIEditBox>>()); e->SetAutoDelete(true); AttachChild(e);
        // Allow extra input so invalid suffixes are rejected, not silently truncated to a valid endpoint.
        e->Init(64); e->InitCustomEdit({x,y},{w,25});
        e->InitTexture("ui_inGame2_edit_box_1",false);
        e->SetTextOffset(6,0); e->SetFont(UI().Font().pFontLetterica18Russian); e->SetTextColor(0xffeee6ce);e->SetVTextAlignment(valCenter);
        return e;
    }
    CUI3tButton* button(float x,float y,float w,const char* text) {
        auto* b=xr_new<MenuButton>(); b->SetAutoDelete(true); AttachChild(b);
        b->InitButton({x,y},{w,28}); b->InitTexture("ui_inGame2_Mp_bigbuttone",false);
        b->SetFont(UI().Font().pFontLetterica18Russian); b->SetTextAlignment(CGameFont::alCenter);
        b->SetTextComplexMode(true); b->TextItemControl()->SetColoringMode(false);
        b->SetVTextAlignment(valCenter); b->SetText(text); b->SetTextColor(0xffe6ddc8);
        b->SetStateTextColor(0xffffd990,S_Highlighted); return b;
    }
    static void place(CUIWindow* w,layout::Rect r){if(w&&r.w){w->SetWndPos({r.x,r.y});w->SetWndSize({r.w,r.h});}}
    static void place(CUI3tButton* w,layout::Rect r){if(w&&r.w){w->SetWndPos({r.x,r.y});w->SetWidth(r.w);w->SetHeight(r.h);}}
    static void place(CUIEditBox* w,layout::Rect r){if(w&&r.w)w->InitCustomEdit({r.x,r.y},{r.w,r.h});}
    void layout_controls(){
        bool remote=false,admission=false,show_policy=false,show_invite=false,show_saved=false;
        unsigned choice_count=0;
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
        remote=remote_panel_==1||remote_panel_==2;
        // Admission controls may be provided by the optional explicit host
        // approval lane. Their own provider still owns visibility and input.
#if defined(OXRMP_MENU_EXPLICIT_ADMISSION_CONTROLS)
        admission=remote_panel_==2&&admission_label_&&admission_label_->IsShown();
#endif
        show_invite=remote&&invite_button_->IsShown();show_saved=remote&&saved_member_button_->IsShown();
        choice_count=static_cast<unsigned>(displayed_saved_members_.size());
        const bool show_join=!remote&&(entry_==Entry::join||entry_==Entry::continue_campaign);
        join_->Show(show_join);join_->Enable(show_join);
        const bool show_host=remote_panel_!=2&&(entry_==Entry::continue_campaign||entry_==Entry::create);
        host_->Show(show_host);host_->Enable(show_host);
#endif
        const bool auxiliary=remote||(lab_button_&&lab_button_->IsShown());
#if defined(OXRMP_MENU_EXPLICIT_ADMISSION_CONTROLS)
        show_policy=remote_panel_==2&&admission_mode_&&admission_mode_->IsShown();
        map_assets_->Show(!show_policy);map_assets_->Enable(false);
#endif
        // The stock InitCustomEdit resizes the edit frame and window;
        // never perform that work on every frame of a stationary menu.
        const std::array<unsigned,15> stamp{{Device.dwWidth,Device.dwHeight,static_cast<unsigned>(entry_),
            remote,admission,auxiliary,show_policy,show_invite,show_saved,choice_count,
            host_->IsShown(),join_->IsShown(),solo_->IsShown(),shared_->IsShown(),mode_->IsShown()}};
        if(layout_stamp_&&*layout_stamp_==stamp)return;
        layout_stamp_=stamp;
        const auto g=layout::geometry(float(Device.dwWidth),float(Device.dwHeight),entry_==Entry::settings,auxiliary,admission);
        place(frame_,g.panel);place(title_,g.title);place(subtitle_,g.subtitle);place(shared_,g.shared);place(mode_,g.mode);
        if(shared_->IsShown()&&!mode_->IsShown())place(shared_,{g.shared.x,g.shared.y,g.shared.w+g.gap+g.mode.w,g.shared.h});
        place(ip_label_,g.ip_label);place(port_label_,g.port_label);place(ip_,g.ip);place(port_,g.port);
        place(nick_label_,g.nick_label);place(nick_,g.nick);place(apply_,g.apply);place(nick_hint_,g.nick_hint);
        place(world_assets_,g.world);place(map_assets_,g.map);place(help_,g.help);place(status_,g.status);
#if defined(OXRMP_MENU_EXPLICIT_ADMISSION_CONTROLS)
        // Transfer-progress labels belong to the cold guest. The live host
        // has this distinct whole row for the optional connection policy.
        if(show_policy)place(admission_mode_,g.map);
#endif
        if(lab_button_&&lab_button_->IsShown()&&!remote)place(lab_button_,g.aux);
        std::array<CUI3tButton*,3> primary{};unsigned actions=0;
        for(auto* b:{host_,join_,solo_})if(b->IsShown())primary[actions++]=b;
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
        if(remote){
            primary[actions++]=remote_button_;
            if(!displayed_saved_members_.empty()){
                const auto n=static_cast<unsigned>(displayed_saved_members_.size());
                for(unsigned i=0;i<n&&i<saved_choice_buttons_.size();++i)place(saved_choice_buttons_[i],g.split(g.aux,i,n));
            }else if(invite_button_->IsShown()&&saved_member_button_->IsShown()){
                place(saved_member_button_,g.split(g.aux,0,2));place(invite_button_,g.split(g.aux,1,2));
            }else if(invite_button_->IsShown())place(invite_button_,g.aux);
            else if(saved_member_button_->IsShown())place(saved_member_button_,g.aux);
#if defined(OXRMP_MENU_EXPLICIT_ADMISSION_CONTROLS)
            if(admission){place(admission_label_,g.admission);place(admission_accept_,g.split(g.admission_buttons,0,2));place(admission_reject_,g.split(g.admission_buttons,1,2));}
#endif
        }
#endif
        primary[actions++]=back_;
        for(unsigned n=0;n<actions;++n)place(primary[n],g.split(g.actions,n,actions));
        place(latency_,g.latency);place(keys_,g.keys);
    }
    void release_edit() {
        if(auto* e=GetKeyboardCapturer()) {
            if(e==ip_||e==port_||e==nick_) { static_cast<CUIEditBox*>(e)->CaptureFocus(false); SetKeyboardCapture(e,false); }
        }
    }
    bool save_name(bool notify){
        auto name=peer_nick::normalize(peer_nick::from_edit(nick_->GetText()));
        if(!name||(*name!=identity_native::desired()&&!identity_native::persist(*name))){
            error_=true;status_->SetTextColor(0xffffa281);
            status_->SetText(name?menu_text::nick_failed(ru_):menu_text::nick_bad(ru_));return false;
        }
        nick_->SetText(peer_nick::edit_bytes(*name).c_str());
        if(notify){release_edit();error_=true;status_->SetTextColor(0xffe9cf95);status_->SetText(menu_text::nick_saved(ru_));}
        return true;
    }
    void save_settings(){
        menu_session::Settings candidate;
        // This preference is just a draft; Create/Join revalidates the
        // actual local/remote adapter for its chosen role.
        const auto result=campaign_?menu_session::parse_checkpoint_draft(Role::client,ip_->GetText(),port_->GetText(),candidate):
            menu_session::parse(Role::client,ip_->GetText(),port_->GetText(),candidate);
        if(result!=menu_session::Input::ok){
            error_=true;status_->SetTextColor(0xffffa281);
            status_->SetText(result==menu_session::Input::bad_address?menu_text::bad_ip(ru_):menu_text::bad_port(ru_));return;
        }
        if(!save_name(false))return;
        candidate.shared_campaign=campaign_;
        bool saved=false;
        try{saved=menu_preferences::save(preference_file(),candidate);}catch(...){}
        if(!saved){error_=true;status_->SetTextColor(0xffffa281);status_->SetText(menu_text::settings_failed(ru_));return;}
        candidate.role=Role::solo;
        preference()=candidate; // local UI preference only, never restart an active world
        release_edit();error_=true;status_->SetTextColor(0xffe9cf95);status_->SetText(menu_text::settings_saved(ru_));
    }
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
    void stop_remote_guest(){
        remote_load_wait_=false;remote_flow_.cancel();remote_invite_.clear();remote_address_.clear();remote_port_=0;
        remote_ip_approval_=invalid_pasted_invite_=false;
        displayed_saved_members_.clear();
        for(auto* row:saved_choice_buttons_)if(row){row->Show(false);row->Enable(false);}
        // The cancellation status is written by its caller. Do not have the
        // next idle tick overwrite it or leave old transfer progress visible.
        remote_shown_=remote_flow_.result();
        if(remote_panel_==1){
            world_assets_->SetText(remote_ip_menu::optional_invite(ru_));
            map_assets_->SetText("");
        }
    }
    void remote_status(const char* line){status_->SetTextColor(0xffe9cf95);status_->SetText(line);}
    bool remote_endpoint(menu_session::Settings& cfg) const {
        // Draft check runs every frame. No GetAdaptersAddresses or route
        // enumeration here; explicit Start and the socket prove the path.
        return menu_session::parse_checkpoint_draft(Role::client,ip_->GetText(),port_->GetText(),cfg)==menu_session::Input::ok;
    }
    void init_admission_controls(){
        admission_label_=label(0,0,1,1,"",0xffe9cf95);admission_label_->SetTextComplexMode(true);admission_label_->Show(false);
        admission_accept_=button(0,0,1,remote_ip_menu::accept(ru_));
        admission_reject_=button(0,0,1,remote_ip_menu::decline(ru_));
        admission_mode_=button(0,0,1,remote_ip_menu::confirm_on(ru_));
        admission_mode_->Show(false);admission_mode_->Enable(false);
        admission_accept_->Show(false);admission_accept_->Enable(false);
        admission_reject_->Show(false);admission_reject_->Enable(false);
    }
    void update_admission_controls(unsigned panel){
        auto previous=displayed_ip_request_;displayed_ip_request_.reset();
        const bool listener=panel==2&&displayed_host_state_==remote_join_menu::HostState::offering&&displayed_listener_.alive();
        const auto& transfer=remote_join_menu::host_transfer();
        displayed_auto_approval_=listener&&transfer.ip_auto_approval();
        displayed_auto_armed_=listener&&!displayed_auto_approval_&&!displayed_close_&&auto_armed(displayed_listener_);
        if(!displayed_auto_armed_)clear_auto_request();
        admission_mode_->Show(listener);admission_mode_->Enable(listener&&!displayed_close_);
        admission_mode_->SetText(displayed_auto_approval_?remote_ip_menu::confirm_off(ru_):
            displayed_auto_armed_?remote_ip_menu::arm_auto(ru_):remote_ip_menu::confirm_on(ru_));
        if(listener&&!displayed_auto_approval_){
            const auto pending=transfer.pending_ip_joins();
            // Preserve the currently displayed request while it is still
            // present. A newly queued guest cannot replace an already
            // painted button's target. Both IP and fingerprint must be safe.
            for(const auto& item:pending){
                remote_ip_menu::Presented row{item.id,item.address,item.code};if(!row.valid())continue;
                if(!displayed_ip_request_)displayed_ip_request_=row;
                if(previous&&*previous==row){displayed_ip_request_=row;break;}
            }
            if(displayed_ip_request_)admission_label_->SetText(remote_ip_menu::host_line(ru_,*displayed_ip_request_,static_cast<unsigned>(pending.size())).c_str());
        }
        const bool showing=bool(displayed_ip_request_),actionable=showing&&!displayed_close_&&!displayed_auto_armed_;
        admission_label_->Show(showing);
        if(!showing)admission_label_->SetText("");
        admission_accept_->Show(showing);admission_accept_->Enable(actionable);
        admission_reject_->Show(showing);admission_reject_->Enable(actionable);
    }
    void resolve_admission(const std::optional<remote_ip_menu::Presented>& shown,const lifetime::Mark& listener,bool accept){
        // Refresh happened before this call. Compare the exact prior row,
        // listener lifetime and current host view to reject stale clicks.
        if(remote_panel_!=2||displayed_host_state_!=remote_join_menu::HostState::offering||displayed_close_||displayed_auto_approval_||displayed_auto_armed_||
           !shown||!displayed_ip_request_||!(*shown==*displayed_ip_request_)||!listener.alive()||!listener.same(displayed_listener_)){
            remote_status(remote_ip_menu::stale(ru_));return;
        }
        auto& host=remote_join_menu::host_transfer();
        const bool ok=accept?host.approve_ip_join(shown->id,true):host.decline_ip_join(shown->id,true);
        remote_status(!ok?remote_ip_menu::approval_failed(ru_):accept?remote_ip_menu::approved(ru_):remote_ip_menu::declined(ru_));
        remote_controls();
    }
    void change_auto_approval(bool shown_auto,bool shown_armed,const lifetime::Mark& listener){
        // Changing approval policy is a separate explicit host action and
        // never inherits consent from opening a listener, dismissing the
        // menu, reconnecting, or clicking on a previously shown request.
        if(remote_panel_!=2||displayed_host_state_!=remote_join_menu::HostState::offering||displayed_close_||
           !listener.alive()||!listener.same(displayed_listener_)||shown_auto!=displayed_auto_approval_||shown_armed!=displayed_auto_armed_){
            remote_status(remote_ip_menu::stale(ru_));return;
        }
        if(!shown_auto&&!shown_armed){
            auto_listener_=listener;auto_until_=std::chrono::steady_clock::now()+std::chrono::seconds(8);
            remote_status(remote_ip_menu::auto_warning(ru_));remote_controls();return;
        }
        clear_auto_request();
        const bool enabled=!shown_auto;
        auto& host=remote_join_menu::host_transfer();
        const bool ok=host.set_ip_auto_approval(enabled,true)&&host.ip_auto_approval()==enabled;
        remote_status(ok?(enabled?remote_ip_menu::auto_on(ru_):remote_ip_menu::auto_off(ru_)):remote_ip_menu::auto_failed(ru_));
        remote_controls();
    }
    const char* fresh_guest_label()const noexcept{
        return remote_invite_.complete()?remote_ip_menu::connect_invite(ru_):remote_ip_menu::connect_ip(ru_);
    }
    void remote_controls(){
        unsigned panel=0;menu_session::Settings cfg;
        if(campaign_&&entry_!=Entry::settings){
            const bool cold_guest=!g_pGameLevel&&(entry_==Entry::join||entry_==Entry::continue_campaign);
            // A normal native campaign Join remains on the authenticated
            // preflight screen while the user is still editing their IP or
            // port (including the default loopback). Only the explicit
            // legacy playtest may switch into the old local probe.
            const bool legacy_local_probe=probe_controls_&&(!remote_endpoint(cfg)||std::string_view(cfg.address)=="127.0.0.1");
            if(cold_guest&&!legacy_local_probe)panel=1;
            else if(g_pGameLevel&&(entry_==Entry::create||entry_==Entry::continue_campaign)&&native::is_host()&&party_rollback::host_package_requested())panel=2;
        }
        if(panel!=remote_panel_){
            stop_remote_guest();clear_close_request();clear_auto_request();
            if(panel)stop_probe();
            remote_panel_=panel;
            host_shown_=remote_join_menu::HostState::off;
            if(local_surface_button_)local_surface_button_->Show(panel==0);
            join_->Enable(panel!=2);
            join_->SetText(panel==1?fresh_guest_label():
                probe_controls_?dropin_menu::probe_label(ru_):menu_text::client(ru_));
            latency_->Show(!probe_controls_&&!panel);
            if(!panel&&!probe_controls_){world_assets_->SetText(menu_text::localhost(ru_));map_assets_->SetText(menu_text::lan(ru_));help_->SetText(menu_text::world(ru_));}
            else if(panel==1){
                world_assets_->SetText(remote_ip_menu::optional_invite(ru_));map_assets_->SetText("");help_->SetText(remote_join_menu::guest_hint(ru_));
                remote_status(remote_ip_menu::optional_invite(ru_));
            }
            else if(panel==2){world_assets_->SetText(remote_join_menu::host_hint(ru_));map_assets_->SetText("");help_->SetText(remote_ip_menu::host_hint(ru_));}
        }
        // The live host endpoint is no longer an editable draft. Re-enable
        // the editors after an explicit close or a return to the title.
        const bool host_active=panel==2&&(remote_join_menu::host_transfer().state()==remote_join_menu::HostState::checking||
            remote_join_menu::host_transfer().state()==remote_join_menu::HostState::offering||
            remote_join_menu::host_transfer().state()==remote_join_menu::HostState::waiting_resume);
        if(host_active&&(GetKeyboardCapturer()==ip_||GetKeyboardCapturer()==port_))release_edit();
        if(ip_->IsEnabled()==host_active)ip_->Enable(!host_active);
        if(port_->IsEnabled()==host_active)port_->Enable(!host_active);
        remote_button_->Show(panel!=0);remote_button_->Enable(panel!=0);
        invite_button_->Show(panel!=0);invite_button_->Enable(panel!=0);
        const bool previously_choosing=!displayed_saved_members_.empty();
        displayed_saved_members_=panel==1&&!remote_load_wait_?remote_probe_.saved_choices():std::vector<personal::Guid>{};
        const bool choosing=!displayed_saved_members_.empty();
        for(unsigned n=0;n<saved_choice_buttons_.size();++n){
            auto* row=saved_choice_buttons_[n];const bool shown=n<displayed_saved_members_.size();
            row->Show(shown);row->Enable(shown);
            if(shown)row->SetText((std::to_string(n+1)+"  "+remote_join_menu::profile_display_code(displayed_saved_members_[n])).c_str());
        }
        const bool saved_available=panel==1&&!remote_load_wait_&&!remote_flow_.busy()&&!remote_flow_.verified_only();
        saved_member_button_->Show(saved_available);saved_member_button_->Enable(saved_available);
        if(panel==1){
            saved_member_button_->SetText(remote_join_menu::saved_label(ru_));
            if(saved_available)map_assets_->SetText("");
            const bool verified=remote_flow_.verified_only();
            const bool cancelling=remote_load_wait_||remote_flow_.busy();
            displayed_guest_action_=cancelling?GuestAction::cancel:verified?GuestAction::open_map:GuestAction::join;
            remote_button_->SetText(cancelling?remote_join_menu::cancel_join_label(ru_):
                verified?remote_join_menu::open_map_label(ru_):fresh_guest_label());
            join_->SetText(cancelling?remote_join_menu::cancel_join_label(ru_):
                verified?remote_join_menu::open_map_short(ru_):fresh_guest_label());
            const bool can_open=(remote_load_wait_||!verified||static_surface::remote_map_available())&&(!invalid_pasted_invite_||cancelling||verified);
            remote_button_->Enable(can_open);join_->Enable(can_open);
            if(verified&&!can_open)help_->SetText(remote_join_menu::map_renderer_needed(ru_));
            else if(cancelling)help_->SetText(remote_join_menu::guest_busy_hint(ru_));
            else if(verified)help_->SetText(remote_join_menu::guest_verified_hint(ru_));
            else if(remote_flow_.result()!=remote_join_menu::Result::idle||invalid_pasted_invite_)
                help_->SetText(remote_join_menu::guest_retry_hint(ru_));
            else help_->SetText(remote_join_menu::guest_hint(ru_));
            invite_button_->SetText(remote_flow_.verified_only()?remote_join_menu::remember_label(ru_):
                (remote_invite_.complete()||invalid_pasted_invite_)?remote_ip_menu::clear_invite(ru_):remote_join_menu::paste_label(ru_));
            invite_button_->Show(!choosing);invite_button_->Enable(!choosing&&!remote_load_wait_&&!remote_flow_.busy());
            if(choosing){
                world_assets_->SetText(remote_join_menu::choose_saved_label(ru_));
                map_assets_->SetText("");help_->SetText(remote_join_menu::choose_saved_hint(ru_));
                remote_status(remote_join_menu::choose_saved_label(ru_));
            }else if(previously_choosing)world_assets_->SetText(remote_join_menu::choose_saved_confirmed(ru_));
            if(remote_ip_approval_&&remote_probe_.waiting_ip_approval()){
                const auto code=remote_ip_menu::display_code(remote_probe_.pairing_code());
                if(!code.empty()){
                    world_assets_->SetText((std::string(remote_ip_menu::code_prefix(ru_))+code).c_str());
                    help_->SetText(remote_ip_menu::no_secret_entry(ru_));
                }
            }
        }else if(panel==2){
            const auto state=remote_join_menu::host_transfer().state();
            const bool active=state==remote_join_menu::HostState::checking||state==remote_join_menu::HostState::offering||state==remote_join_menu::HostState::waiting_resume;
            const bool ready=!active&&bool(party_rollback::host_local_package());
            const auto& transfer=remote_join_menu::host_transfer();
            const auto address=transfer.menu_listener_address();const auto port=transfer.menu_listener_port();
            if(state==remote_join_menu::HostState::offering&&!address.empty()&&port){
                const std::string live_address(address),live_port=std::to_string(port);
                if(!ip_->GetText()||live_address!=ip_->GetText())ip_->SetText(live_address.c_str());
                if(!port_->GetText()||live_port!=port_->GetText())port_->SetText(live_port.c_str());
                world_assets_->SetText((std::string(remote_join_menu::listener_endpoint(ru_))+live_address+":"+live_port).c_str());
            }else if(host_active)world_assets_->SetText(remote_join_menu::host_opening_hint(ru_));
            else world_assets_->SetText(ready?remote_join_menu::host_hint(ru_):remote_join_menu::host_save_required(ru_));
            displayed_host_state_=state;displayed_listener_=transfer.menu_listener_mark();
            displayed_close_=close_armed(displayed_listener_);
            if(!displayed_close_)clear_close_request();
            remote_button_->Enable(state==remote_join_menu::HostState::offering?displayed_listener_.alive():(active||ready));
            remote_button_->SetText(state==remote_join_menu::HostState::offering?
                (displayed_close_?remote_join_menu::confirm_close_label(ru_):remote_join_menu::close_session_label(ru_)):
                state==remote_join_menu::HostState::checking?remote_join_menu::cancel_setup_label(ru_):
                state==remote_join_menu::HostState::waiting_resume?remote_join_menu::cancel_resume_label(ru_):
                remote_join_menu::host_label(ru_));
            // The same native host modal reuses the guest's hidden profile
            // button as an explicit free-slot invitation action.
            const bool add=transfer.can_add_invitation();
            saved_member_button_->SetText(remote_join_menu::new_invitation(ru_));
            saved_member_button_->Show(add);saved_member_button_->Enable(add);
            invite_button_->SetText(remote_join_menu::copy_label(ru_,transfer.invitation_index(),transfer.offered_invites()).c_str());
            invite_button_->Show(state==remote_join_menu::HostState::offering&&transfer.offered_invites()!=0);
            invite_button_->Enable(invite_button_->IsShown());
        }
        update_admission_controls(panel);
    }
    void paste_remote_invitation(){
        if(remote_load_wait_||remote_flow_.busy())return;
        if(remote_flow_.verified_only()){
            const bool ok=remote_probe_.remember_member(true);
            if(ok)remote_status((std::string(remote_join_menu::remembered(ru_))+" ID: "+remote_probe_.current_member_code()).c_str());
            else remote_status(remote_join_menu::remember_failed(ru_));
            return;
        }
        if(remote_invite_.complete()||invalid_pasted_invite_){
            remote_invite_.clear();invalid_pasted_invite_=false;
            world_assets_->SetText(remote_ip_menu::optional_invite(ru_));remote_status(remote_ip_menu::optional_invite(ru_));
            remote_controls();return;
        }
        remote_invite_.clear();
        // This is the explicit Paste button; never read the clipboard from
        // a frame tick or put its contents into an engine edit/log/settings.
        if(SDL_HasClipboardText())if(char* code=SDL_GetClipboardText()){
            std::size_t n=0;while(n<=remote_join_menu::invite_chars&&code[n])++n;
            if(n==remote_join_menu::invite_chars)remote_invite_.append(std::string_view(code,n));
            volatile char* wipe=code;for(std::size_t i=0;i<n;++i)wipe[i]=0;SDL_free(code);
        }
        invalid_pasted_invite_=!remote_invite_.complete();
        world_assets_->SetText(remote_invite_.complete()?remote_join_menu::invite_valid(ru_):remote_join_menu::invite_bad(ru_));
        remote_controls();
    }
    void start_remote_guest(bool saved=false){
        static_surface::cancel_rejoin(); // an explicit fresh guest selection supersedes automatic title retry
        if(remote_panel_!=1||(saved&&(remote_load_wait_||remote_flow_.busy()||remote_flow_.verified_only())))return;
        if(remote_load_wait_||remote_flow_.busy()){stop_remote_guest();world_assets_->SetText(remote_ip_menu::optional_invite(ru_));remote_status(remote_ip_menu::optional_invite(ru_));return;}
        menu_session::Settings cfg;
        if(!remote_endpoint(cfg)){Msg("! OXRMP: menu join refused: invalid address/port draft");remote_status(remote_join_menu::text(remote_join_menu::Result::invalid_endpoint,ru_));return;}
        if(!checkpoint_guest_ipv4(cfg.address)){Msg("! OXRMP: menu join refused: current private route not verified");remote_status(remote_join_menu::text(remote_join_menu::Result::invalid_endpoint,ru_));return;}
        if(remote_flow_.verified_only()){
            if(!static_surface::remote_map_available()){
                remote_status(remote_join_menu::map_renderer_needed(ru_));return;
            }
            // A second explicit click, after the authenticated snapshot and
            // installed content were verified by the separate preflight.
            // Probe independently uses the current authenticated receipt;
            // do not spend its short freshness budget rescanning the VFS.
            const bool exact=remote_flow_.verified_only()&&!g_pGameLevel&&campaign_&&remote_address_==cfg.address&&remote_port_==cfg.port;
            if(exact&&!save_name(false))return;
            remote_load_wait_=exact&&remote_probe_.reserve_verified_scene(true);
            map_assets_->SetText("");release_edit();
            if(!remote_load_wait_){
                stop_remote_guest();world_assets_->SetText(remote_ip_menu::optional_invite(ru_));
                remote_status(remote_join_menu::map_refused(ru_));
            }else remote_status(remote_join_menu::map_reserving(ru_));
            // The title retains this one owner until the signed reservation
            // arrives. No ordinary menu session or stock start is issued.
            return;
        }
        // An explicitly invalid pasted credential must not silently become
        // a different authorization mode. The player can clear it first.
        if(!saved&&invalid_pasted_invite_){remote_status(remote_join_menu::invite_bad(ru_));return;}
        // Check the installed active renderer's exact native capability
        // before any new checkpoint download, not while cancelling or
        // observing an existing authenticated transfer. Never change R2/R4/GL.
        if(!static_surface::remote_map_available()){
            Msg("! OXRMP: menu join refused: active renderer lacks matching native map capability");
            remote_status(remote_join_menu::map_renderer_needed(ru_));return;
        }
        const bool ip_approval=!saved&&!remote_invite_.complete();
        stop_probe();release_edit();remote_address_=cfg.address;remote_port_=cfg.port;
        remote_ip_approval_=ip_approval;invalid_pasted_invite_=false;
        remote_flow_.start({true,!g_pGameLevel,campaign_,remote_address_,remote_port_,saved,ip_approval},remote_invite_,dropin_menu::time_ms());
        remote_shown_=remote_flow_.result();
        Msg("OXRMP: menu join started (result=%u)",static_cast<unsigned>(remote_shown_));
        world_assets_->SetText(remote_ip_menu::optional_invite(ru_));
        remote_status(remote_join_menu::text(remote_shown_,ru_));
    }
    void remote_host_button(){
        auto& host=remote_join_menu::host_transfer();
        const auto state=host.state();
        if(state==remote_join_menu::HostState::offering){
            const auto mark=host.menu_listener_mark();
            if(!mark.same(displayed_listener_))return;
            if(!close_armed(mark)){
                clear_auto_request();close_listener_=mark;close_until_=std::chrono::steady_clock::now()+std::chrono::seconds(5);
                help_->SetText(remote_join_menu::close_hint(ru_));remote_controls();return;
            }
            clear_close_request();host.stop();remote_controls();return;
        }
        if(state==remote_join_menu::HostState::checking||state==remote_join_menu::HostState::waiting_resume){host.stop();remote_controls();return;}
        menu_session::Settings cfg;
        const bool endpoint=menu_session::parse_checkpoint(Role::host,ip_->GetText(),port_->GetText(),cfg)==menu_session::Input::ok;
        if(endpoint&&!save_name(false))return;
        if(!endpoint||!host.start(cfg.address,cfg.port)){
            Msg("! OXRMP: menu host open refused (endpoint_valid=%u)",unsigned(endpoint));
            remote_status(remote_join_menu::text(remote_join_menu::HostState::refused,ru_));host_shown_=remote_join_menu::HostState::refused;return;
        }
        host_shown_=host.state();remote_status(remote_join_menu::text(host_shown_,ru_));
    }
    void copy_remote_invitation(){
        auto& host=remote_join_menu::host_transfer();
        const auto index=host.invitation_index();
        auto code=host.invitation(index,true);
        if(!code){remote_status(remote_join_menu::copy_failed(ru_));return;}
        const bool ok=SDL_SetClipboardText(code->c_str())==0;
        volatile char* wipe=code->data();for(std::size_t i=0;i<code->size();++i)wipe[i]=0;code->clear();
        host.invitation_copied(index,ok);
        remote_status(ok?remote_join_menu::copied(ru_):remote_join_menu::copy_failed(ru_));
    }
    void add_remote_invitation(){
        auto& host=remote_join_menu::host_transfer();
        if(!host.add_invitation(true)){remote_status(remote_join_menu::new_invitation_refused(ru_));return;}
        copy_remote_invitation(); // only this explicit local click exports the freshly created code
        remote_controls();
    }
    void tick_remote(){
        remote_controls();
        if(remote_panel_==1){
            menu_session::Settings cfg;
            if((remote_load_wait_||remote_flow_.busy()||remote_flow_.verified_only())&&
               (!remote_endpoint(cfg)||remote_address_!=cfg.address||remote_port_!=cfg.port)){
                stop_remote_guest();remote_status(remote_join_menu::text(remote_join_menu::Result::changed,ru_));return;
            }
            if(remote_load_wait_){
                const auto queued=remote_probe_.poll_verified_scene();
                if(queued==remote_join_menu::SceneQueueStatus::waiting)return;
                stop_remote_guest();world_assets_->SetText(remote_ip_menu::optional_invite(ru_));
                remote_status(queued==remote_join_menu::SceneQueueStatus::queued?remote_join_menu::map_queued(ru_):remote_join_menu::map_refused(ru_));
                return;
            }
            const bool pairing_before=remote_probe_.waiting_ip_approval();
            remote_flow_.tick(dropin_menu::time_ms());const auto state=remote_flow_.result();
            if(state!=remote_shown_){
                remote_shown_=state;
                Msg("OXRMP: menu join state=%u",static_cast<unsigned>(state));
                if(remote_ip_approval_&&pairing_before&&(state==remote_join_menu::Result::auth_failed||state==remote_join_menu::Result::offline))remote_status(remote_ip_menu::join_failed(ru_));
                else if(remote_ip_approval_&&pairing_before&&state==remote_join_menu::Result::timeout)remote_status(remote_ip_menu::join_timeout(ru_));
                else remote_status(remote_join_menu::text(state,ru_));
            }
            if(remote_ip_approval_&&remote_flow_.busy()&&remote_probe_.waiting_ip_approval()){
                const auto code=remote_ip_menu::display_code(remote_probe_.pairing_code());
                if(!code.empty()){
                    world_assets_->SetText((std::string(remote_ip_menu::code_prefix(ru_))+code).c_str());
                    help_->SetText(remote_ip_menu::no_secret_entry(ru_));
                    remote_status(remote_ip_menu::waiting(ru_));
                }else remote_status(remote_ip_menu::request_sent(ru_));
            }else if(remote_ip_approval_){
                // IP Connect may resolve a real prior profile or display
                // the existing exact multi-profile chooser. Never paint a
                // generic new-request caption over either one.
                if(remote_probe_.saved_choices().empty())
                    world_assets_->SetText(remote_probe_.returning_ip_profile()&&state==remote_join_menu::Result::authenticating?
                        remote_join_menu::choose_saved_confirmed(ru_):remote_ip_menu::optional_invite(ru_));
                if(!remote_flow_.busy())remote_ip_approval_=false;
            }
            if(state==remote_join_menu::Result::transferring){
                const auto total=remote_flow_.total();
                if(total){const auto percent=100*remote_flow_.received()/total;map_assets_->SetText((std::to_string(percent)+"%").c_str());}
                else map_assets_->SetText("");
            }else map_assets_->SetText("");
        }else if(remote_panel_==2){
            auto& host=remote_join_menu::host_transfer();host.tick();const auto state=host.state();
            if(state!=host_shown_){host_shown_=state;remote_status(remote_join_menu::text(state,ru_));}
            const auto room=host.menu_listener_mark();const auto now=std::chrono::steady_clock::now();
            if(!room.alive()){counted_room_={};room_guests_=room_readers_=room_waiting_=0;next_room_stats_={};}
            else if(!room.same(counted_room_)||now>=next_room_stats_){
                counted_room_=room;next_room_stats_=now+std::chrono::milliseconds(250);
                room_guests_=host.active_guests();room_readers_=host.authenticated_readers();room_waiting_=host.waiting_for_native_owner();
            }
            const auto guests=room_guests_,readers=room_readers_,waiting=room_waiting_;
            // The profile/invitation buttons occupy map_assets_'s row.
            if(close_armed(host.menu_listener_mark()))help_->SetText(remote_join_menu::close_hint(ru_));
            else if(displayed_auto_armed_)help_->SetText(remote_ip_menu::auto_warning(ru_));
            else if(displayed_ip_request_)help_->SetText(remote_ip_menu::compare(ru_));
            else if(state==remote_join_menu::HostState::offering){
                auto summary=std::string(remote_join_menu::connected_guests(ru_))+std::to_string(guests)+"/"+std::to_string(host.guest_slots());
                if(readers>guests||waiting)summary+=std::string(remote_join_menu::preparing_guests(ru_))+std::to_string(readers>guests?readers-guests:waiting);
                else summary+=std::string("\n")+(displayed_auto_approval_?remote_ip_menu::auto_on(ru_):remote_ip_menu::host_hint(ru_));
                help_->SetText(summary.c_str());
            }else help_->SetText(remote_ip_menu::host_hint(ru_));
        }
    }
#endif
    void revoke_surface(){
        asset_.reset();probe_.forget_surface();
        if(surface_)surface_->Enable(false);
    }
    void stop_probe(){
        revoke_surface();
        check_.cancel();shown_=dropin_menu::Result::off;guid_job_=0;map_present_=false;
        if(probe_controls_){map_assets_->SetText("");world_assets_->SetText("");}
    }
    void paint_probe(){
        const auto r=check_.result();
        if(r==shown_||r==dropin_menu::Result::idle)return;
        shown_=r;
        std::string info=dropin_menu::message(r,ru_);
        guid_job_=0;map_present_=false;
        if(r==dropin_menu::Result::verified_locked){
            surface_until_=std::chrono::steady_clock::now()+std::chrono::seconds(90);
            info+=probe_.observed_level();
            const auto assets=remote_entry::inspect_mounted(probe_.observed_level());
            map_assets_->SetText(remote_entry::text(assets,ru_));
            guid_job_=world_asset::archive_job().start(probe_.observed_world());
            const auto local=guid_job_?world_asset::Status::checking:world_asset::Status::unverified;
            world_assets_->SetText(world_asset::text(local,ru_));
            map_present_=assets==remote_entry::Assets::present;
        }else if(probe_controls_){map_assets_->SetText("");world_assets_->SetText("");}
        status_->SetTextColor(0xffe9cf95);
        status_->SetText(info.c_str());
    }
    void start_probe(){
        if(!probe_controls_ || check_.busy())return;
        static_surface::cancel_rejoin(); // an explicit fresh check owns the title flow, not the old automatic retry
        revoke_surface();probe_.clear_requirement();release_edit();error_=false;
        const auto ip=ip_->GetText(), port=port_->GetText();
        menu_session::Settings cfg;
        auto code=menu_session::parse(Role::client,"127.0.0.1",port,cfg);
        const auto parsed=code==menu_session::Input::ok?cfg.port:std::uint16_t(0);
        const char* configured=std::getenv("OXRMP_MODE"); // role of this explicitly launched test copy
        try{
            check_.start({dropin_menu::opted_in(),!g_pGameLevel,campaign_,configured&&!std::strcmp(configured,"client"),
                ip?ip:"",parsed},dropin_menu::time_ms());
            shown_=dropin_menu::Result::off;paint_probe();
        }catch(...){stop_probe();error_=true;status_->SetText(dropin_menu::message(dropin_menu::Result::bad_package,ru_));}
    }
    bool checked_endpoint_current() const {
        const auto* ip=ip_->GetText();menu_session::Settings cfg;
        return ip&&std::string_view(ip)=="127.0.0.1"&&
            menu_session::parse(Role::client,"127.0.0.1",port_->GetText(),cfg)==menu_session::Input::ok&&
            cfg.port==probe_.observed_port();
    }
    bool renderer_ready() const noexcept {
        return !static_surface::spectator_requested()||static_surface::RendererLease::available();
    }
    void tick_probe(){
        const bool verified=check_.result()==dropin_menu::Result::verified_locked;
        if(!check_.busy()&&!guid_job_&&!verified)return;
        try{
            if(g_pGameLevel){stop_probe();error_=true;status_->SetText(dropin_menu::message(dropin_menu::Result::front_only,ru_));return;}
            // Editing either endpoint while a probe, archive check or checked
            // ticket is live invalidates that exact authorization immediately.
            if(!checked_endpoint_current()){
                stop_probe();error_=true;status_->SetTextColor(0xffffa281);
                status_->SetText(dropin_menu::message(dropin_menu::Result::changed,ru_));return;
            }
            check_.tick(dropin_menu::time_ms());paint_probe();
            if(check_.result()==dropin_menu::Result::verified_locked&&
                (std::chrono::steady_clock::now()>=surface_until_||(surface_&&probe_.has_surface()&&!probe_.surface_current()))){
                // Expired or revoked authorization also invalidates the displayed
                // archive badges; an old green label is not a new Join proof.
                stop_probe();error_=true;status_->SetTextColor(0xffffa281);
                status_->SetText(dropin_menu::message(dropin_menu::Result::changed,ru_));return;
            }
            if(guid_job_){
                const auto local=world_asset::archive_job().result(guid_job_,surface_?&asset_:nullptr);
                if(local){
                    guid_job_=0;world_assets_->SetText(world_asset::text(*local,ru_));
                    status_->SetTextColor(map_present_&&world_asset::matched(*local)?0xffb5dcc1:0xffe9cf95);
                }
            }
            // Renderer lease availability can change after the disk result.
            // Keep the checked ticket while its original window is valid.
            if(surface_)surface_->Enable(!guid_job_&&bool(asset_)&&map_present_&&probe_.has_surface()&&renderer_ready());
        }catch(...){stop_probe();error_=true;status_->SetText(dropin_menu::message(dropin_menu::Result::bad_package,ru_));}
    }
    void submit(Role role) {
        static_surface::cancel_rejoin(); // explicit user role/continue decision owns the title
        const bool host_allowed=entry_==Entry::create||entry_==Entry::continue_campaign;
        const bool join_allowed=entry_==Entry::join||entry_==Entry::continue_campaign;
        if((role==Role::host&&!host_allowed)||(role==Role::client&&!join_allowed)||
           (role==Role::solo&&entry_!=Entry::settings))return;
        // An existing authoritative campaign is never stopped just to open
        // the stock Load page; its ordinary load hook retains vote gating.
        if(role==Role::host&&g_pGameLevel&&menu_session::native_menu_host_requested()){
            if(entry_==Entry::continue_campaign)finish_host_route(*this,entry_);
            return;
        }
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
        remote_controls();
        if(role==Role::client&&remote_panel_==1){start_remote_guest();return;}
        if(role==Role::client&&remote_panel_==2)return;
        // A live level cannot enter a cold signed checkpoint route. Do
        // not tear down the current campaign merely to fall through to the
        // unpaired legacy client transport. Keep the stock world intact.
        if(role==Role::client&&campaign_&&!probe_controls_){
            error_=true;remote_status(remote_join_menu::text(remote_join_menu::Result::off,ru_));return;
        }
        stop_remote_guest();
#endif
        if(role==Role::client&&probe_controls_){start_probe();return;} // do not downgrade to ordinary Join in the opt-in lab
        stop_probe();
        menu_session::Settings next;
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
        const auto* legacy=std::getenv("OXRMP_LOCAL_DROPIN");
        const bool native_host=role==Role::host&&campaign_&&!g_pGameLevel&&(!legacy||!*legacy);
        const auto validation=native_host?menu_session::parse_checkpoint(Role::host,ip_->GetText(),port_->GetText(),next):
            menu_session::parse(role,ip_->GetText(),port_->GetText(),next);
#else
        const auto validation=menu_session::parse(role,ip_->GetText(),port_->GetText(),next);
#endif
        if(validation!=menu_session::Input::ok) {
            error_=true; status_->SetTextColor(0xffffa281);
            status_->SetText(validation==menu_session::Input::bad_address?menu_text::bad_ip(ru_):menu_text::bad_port(ru_));
            return;
        }
        if(role!=Role::solo&&!save_name(false))return;
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
        // A validated explicit replacement role ends hosting. Editing an
        // address, nickname or the next-session settings never disconnects guests.
        remote_join_menu::host_transfer().stop();
#endif
        next.shared_campaign=role!=Role::solo && campaign_;
        release_edit();
        // Clear replicas/physics/HUD and restore background flags before replacing a live role.
        runtime::shutdown();
        if(role==Role::host&&!g_pGameLevel&&next.shared_campaign)menu_session::select_cold_host(next);
        else menu_session::select(next);
        error_=false; refresh();
        if(role==Role::host&&!g_pGameLevel&&next.shared_campaign)finish_host_route(*this,entry_);
    }
    void refresh_stats(){
        const auto now=std::chrono::steady_clock::now();if(now<next_stats_)return;
        next_stats_=now+std::chrono::milliseconds(500);
        auto stats=native::session_latency();
        if(!stats.empty())stats=std::string(menu_text::latency(ru_,menu_session::effective().role==Role::host))+stats;
        latency_->SetText(stats.c_str());
    }
    void refresh() {
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
        if(remote_panel_)return;
#endif
        if(error_||check_.result()!=dropin_menu::Result::idle) return;
        const auto cfg=menu_session::effective(); const char* s=nullptr;
        if(cfg.role==Role::solo) s=menu_text::off(ru_);
        else switch(menu_session::status()) {
        case Link::waiting: s=cfg.role==Role::host?menu_text::host_wait(ru_):menu_text::client_wait(ru_); break;
        case Link::connecting: s=menu_text::connecting(ru_); break;
        case Link::listening: s=menu_text::listening(ru_); break;
        case Link::connected: s=menu_text::connected(ru_); break;
        case Link::retrying: s=menu_text::retrying(ru_); break;
        case Link::rejected: s=menu_text::rejected(ru_); break;
        case Link::local_load: s=menu_text::local_load(ru_); break;
        case Link::failed: s=menu_text::failed(ru_); break;
        }
        status_->SetTextColor(0xffe9cf95); status_->SetText(s?s:"");
    }
public:
    Dialog():CUIDialogWnd("OXRMP cooperative setup") {
        m_bWorkInPause=true;
        SetWndPos({0,0}); SetWndSize({1024,768});
        frame_=xr_new<MenuFrame>();frame_->SetAutoDelete(true);AttachChild(frame_);
        frame_->SetStretchTexture(true);frame_->InitTexture("ui_inGame2_main_window_small",false);frame_->Enable(false);
        title_=label(0,0,1,1,menu_text::title(ru_),0xffeee3c5,true);title_->SetTextAlignment(CGameFont::alCenter);
        shared_=button(0,0,1,checkpoint_options::shared()?menu_text::checkpoints_on(ru_):menu_text::checkpoints_off(ru_));
        subtitle_=label(0,0,1,1,menu_text::subtitle(ru_),0xffb5aa90);subtitle_->SetTextAlignment(CGameFont::alCenter);
        mode_=button(0,0,1,menu_text::mode(ru_,false));
        ip_label_=label(0,0,1,1,menu_text::ip(ru_),0xffd5cdbb);
        port_label_=label(0,0,1,1,menu_text::port(ru_),0xffd5cdbb);
        ip_=edit(0,0,1);port_=edit(0,0,1);
        nick_label_=label(0,0,1,1,menu_text::nickname(ru_),0xffd5cdbb);
        nick_=edit(0,0,1,true);apply_=button(0,0,1,menu_text::apply_name(ru_));
        nick_hint_=label(0,0,1,1,menu_text::nick_hint(ru_),0xffbeb49e);
        world_assets_=label(0,0,1,1,menu_text::localhost(ru_),0xffe0d9c8);
        map_assets_=label(0,0,1,1,menu_text::lan(ru_),0xffe0d9c8);
        help_=label(0,0,1,1,menu_text::world(ru_),0xffe0d9c8);
        status_=label(0,0,1,1,"",0xffe9cf95);
        host_=button(0,0,1,menu_text::host(ru_));join_=button(0,0,1,menu_text::client(ru_));
        solo_=button(0,0,1,menu_text::solo(ru_));back_=button(0,0,1,menu_text::back(ru_));
        latency_=label(0,0,1,1,"",0xffbeb49e);
        keys_=label(0,0,1,1,dropin_menu::opted_in()?dropin_menu::probe_keys(ru_):menu_text::keys(ru_),0xffbeb49e);
        if(dropin_menu::opted_in()){
            latency_->Show(false);map_assets_->SetText("");world_assets_->SetText("");
            probe_controls_=true;join_->SetText(dropin_menu::probe_label(ru_));
            auto* unavailable=button(0,0,1,dropin_menu::load_label(ru_));lab_button_=unavailable;
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
            local_surface_button_=unavailable;
#endif
            unavailable->SetStateTextColor(0xffa99e8a,S_Disabled);unavailable->Enable(false);
            const auto* role=std::getenv("OXRMP_MODE");
            if(static_surface::enabled()&&role&&std::string_view(role)=="client"){
                surface_=unavailable;
                if(static_surface::control_requested()){
                    const bool managed=static_surface::native_managed_requested();
                    surface_->SetText(managed?dropin_menu::managed_join_label(ru_):dropin_menu::control_label(ru_));
                    help_->SetText(managed?dropin_menu::managed_join_hint(static_surface::RendererLease::available(),ru_):
                        dropin_menu::control_hint(static_surface::RendererLease::available(),ru_));
                }else if(static_surface::spectator_requested()){
                    surface_->SetText(dropin_menu::spectator_label(ru_));
                    help_->SetText(dropin_menu::spectator_hint(static_surface::RendererLease::available(),ru_));
                }else{surface_->SetText(dropin_menu::surface_label(ru_));help_->SetText(dropin_menu::surface_hint(ru_));}
            }else help_->SetText(dropin_menu::disabled_reason(ru_));
        }
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
        remote_button_=button(0,0,1,remote_join_menu::check_label(ru_));
        invite_button_=button(0,0,1,remote_join_menu::paste_label(ru_));
        saved_member_button_=button(0,0,1,remote_join_menu::saved_label(ru_));
        saved_member_button_->Show(false);saved_member_button_->Enable(false);
        for(unsigned n=0;n<saved_choice_buttons_.size();++n){
            auto* row=button(0,0,1,"");
            row->Show(false);row->Enable(false);saved_choice_buttons_[n]=row;
        }
        remote_button_->Show(false);remote_button_->Enable(false);
        invite_button_->Show(false);invite_button_->Enable(false);
        init_admission_controls();
#endif
    }
    void set_entry(Entry entry) noexcept{entry_=entry;}
    void Show(bool value) override {
        if(!value) {
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
            stop_remote_guest();clear_close_request();remote_panel_=~0u;displayed_ip_request_.reset();clear_auto_request();
#endif
            stop_probe();release_edit(); restore_root();
        }
        CUIDialogWnd::Show(value);
        if(value) {
            layout_stamp_.reset();
            const auto live=menu_session::effective();
            const auto cfg=g_pGameLevel&&live.role==Role::host&&entry_!=Entry::settings?live:(preference()?*preference():live);
            campaign_=entry_==Entry::settings?cfg.shared_campaign:true;
            mode_->SetText(menu_text::mode(ru_,campaign_));
            title_->SetText(menu_text::coop_entry(ru_,static_cast<unsigned>(entry_)));
            const bool host_allowed=entry_==Entry::create||entry_==Entry::continue_campaign;
            const bool join_allowed=entry_==Entry::join||entry_==Entry::continue_campaign;
            host_->Show(host_allowed);host_->Enable(host_allowed);
            join_->Show(join_allowed);join_->Enable(join_allowed);
            solo_->Show(entry_==Entry::settings);solo_->Enable(entry_==Entry::settings);
            shared_->Show(entry_==Entry::settings);mode_->Show(entry_==Entry::settings&&dropin_menu::opted_in());
            host_->SetText(entry_==Entry::continue_campaign?menu_text::select_save(ru_):menu_text::host(ru_));
            apply_->SetText(entry_==Entry::settings?menu_text::apply_settings(ru_):menu_text::apply_name(ru_));
            const auto port_text=std::to_string(cfg.port);
            nick_->SetText(peer_nick::edit_bytes(identity_native::desired()).c_str());
            ip_->SetText(cfg.address); port_->SetText(port_text.c_str()); error_=false;
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
            remote_controls();
#endif
            refresh();
            if(!dropin_menu::opted_in()){
                keys_->SetText(menu_text::menu_keys(ru_));
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
                if(!remote_panel_){
#endif
                    world_assets_->SetText(menu_text::menu_network_hint(ru_));
                    map_assets_->SetText("");
                    help_->SetText(entry_==Entry::settings?menu_text::campaign_settings_hint(ru_):
                        entry_==Entry::create?menu_text::menu_create_hint(ru_):
                        entry_==Entry::join?menu_text::menu_join_hint(ru_):menu_text::menu_continue_hint(ru_));
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
                }
#endif
            }
            if(surface_&&static_surface::last()!=static_surface::Outcome::none)
                help_->SetText(static_surface::native_managed_requested()?dropin_menu::managed_restart_hint(ru_):
                    static_surface::control_requested()?
                    dropin_menu::control_result(static_surface::last()==static_surface::Outcome::control_closed,ru_):
                    static_surface::spectator_requested()?
                    dropin_menu::spectator_result(static_surface::last()==static_surface::Outcome::spectator_closed,ru_):
                    dropin_menu::surface_result(static_surface::last()==static_surface::Outcome::loaded,ru_));
            layout_controls();
        }
    }
    void Update() override { CUIDialogWnd::Update();
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
        tick_remote();
        if(remote_panel_){layout_controls();return;}
#endif
        tick_probe();refresh();if(!probe_controls_)refresh_stats();layout_controls(); }
    void SendMessage(CUIWindow* from,s16 msg,void* data=nullptr) override {
        if(msg==BUTTON_CLICKED) {
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
            const auto actually_displayed=displayed_saved_members_; // exact rendered row, never a new ordinal after refresh
            const auto presented_panel=remote_panel_;
            const auto presented_state=displayed_host_state_;
            const auto presented_listener=displayed_listener_;
            const bool presented_close=displayed_close_;
            const auto presented_guest=displayed_guest_action_;
            const auto presented_ip_request=displayed_ip_request_;
            const bool presented_auto=displayed_auto_approval_,presented_auto_armed=displayed_auto_armed_;
            remote_controls();
            if(from==admission_mode_){change_auto_approval(presented_auto,presented_auto_armed,presented_listener);return;}
            if(from==admission_accept_||from==admission_reject_){
                resolve_admission(presented_ip_request,presented_listener,from==admission_accept_);return;
            }
            // The same native widget means different things after an asynchronous
            // preflight or host restart. Never execute a newly painted action
            // in response to a click on the previous caption.
            if(presented_panel!=remote_panel_&&(from==remote_button_||from==join_||from==invite_button_||from==saved_member_button_))return;
            if(remote_panel_==2&&from==remote_button_&&(presented_state!=displayed_host_state_||
               (displayed_host_state_==remote_join_menu::HostState::offering&&
                (!presented_listener.same(displayed_listener_)||presented_close!=displayed_close_))))return;
            if(remote_panel_==1&&(from==remote_button_||from==join_||from==invite_button_)&&presented_guest!=displayed_guest_action_)return;
            for(unsigned n=0;n<saved_choice_buttons_.size();++n)if(from==saved_choice_buttons_[n]){
                menu_session::Settings cfg;
                if(remote_panel_==1&&n<actually_displayed.size()&&remote_endpoint(cfg)&&
                   remote_address_==cfg.address&&remote_port_==cfg.port&&remote_probe_.choose_saved_member(actually_displayed[n],true)){
                    world_assets_->SetText(remote_join_menu::choose_saved_confirmed(ru_));
                    remote_status(remote_join_menu::choose_saved_confirmed(ru_));
                    remote_controls();
                }else{stop_remote_guest();remote_status(remote_join_menu::text(remote_join_menu::Result::changed,ru_));}
                return;
            }
            if(remote_panel_==1&&from==saved_member_button_){start_remote_guest(true);return;}
            if(remote_panel_==2&&from==saved_member_button_){add_remote_invitation();return;}
            if((remote_panel_==1||remote_panel_==2)&&from==remote_button_){if(remote_panel_==1)start_remote_guest();else remote_host_button();return;}
            if((remote_panel_==1||remote_panel_==2)&&from==invite_button_){if(remote_panel_==1)paste_remote_invitation();else copy_remote_invitation();return;}
#endif
            if(surface_&&from==surface_){
                // Do not spend a still-live ticket or persist the nickname just
                // because the original eligible renderer disappeared.
                if(!renderer_ready()){
                    surface_->Enable(false);status_->SetTextColor(0xffffa281);
                    status_->SetText(dropin_menu::renderer_unavailable(ru_));return;
                }
                menu_session::Settings cfg;
                const bool valid=campaign_&&asset_&&probe_.has_surface()&&std::chrono::steady_clock::now()<surface_until_&&
                    ip_->GetText()&&std::string_view(ip_->GetText())=="127.0.0.1"&&
                    menu_session::parse(Role::client,"127.0.0.1",port_->GetText(),cfg)==menu_session::Input::ok&&
                    cfg.port==probe_.observed_port()&&probe_.surface_current();
                bool queued=false,denied=false;
                if(valid){
                    // The explicit managed Join is the same name-commit
                    // boundary as ordinary Join. Read-only preflight never
                    // changes the name; an invalid edit keeps the ticket so
                    // the player can fix it without repeating disk validation.
                    if(static_surface::native_managed_requested()&&!save_name(false))return;
                    release_edit();
                    auto ticket=probe_.take_surface();
                    // A checked host is not an implicit Join. A failed
                    // managed profile/offer check must not silently open
                    // an unpaired spectator or send a pending control wish.
                    denied=static_surface::native_managed_requested()&&(!ticket||!ticket->authorize_initial_pairing());
                    if(!denied)queued=static_surface::queue(std::move(ticket),*asset_);
                    // The title verified this exact port and accepted the
                    // restricted queue. Its Ticket owns an independent Probe,
                    // not the ordinary bridge socket. Remember only a
                    // successful managed Join in the owner-thread settings;
                    // automatic rejoin otherwise compares the acknowledged
                    // Origin to stale launch/default settings. No Ready or
                    // profile creation, and no setting change on refusal.
                    if(queued&&static_surface::native_managed_requested()){
                        cfg.shared_campaign=true;menu_session::select(cfg);
                    }
                }
                if(!queued){
                    stop_probe();error_=true;status_->SetTextColor(0xffffa281);
                    status_->SetText(denied?dropin_menu::managed_join_refused(ru_):dropin_menu::message(dropin_menu::Result::changed,ru_));
                }else revoke_surface();
                return;
            }
            if(from==mode_&&entry_==Entry::settings) { stop_probe();campaign_=!campaign_; mode_->SetText(menu_text::mode(ru_,campaign_));
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
                // This is a draft preference, not the live campaign.
                remote_controls();
#endif
                return; }
            if(from==shared_&&entry_==Entry::settings) {
                auto& enabled=checkpoint_options::shared(); enabled=!enabled;
                shared_->SetText(enabled?menu_text::checkpoints_on(ru_):menu_text::checkpoints_off(ru_));
                return;
            }
            if(from==apply_){if(entry_==Entry::settings)save_settings();else save_name(true);return;}
            if(from==back_) { HideDialog(); return; }
            if(from==host_) { submit(Role::host); return; }
            if(from==join_) { submit(Role::client); return; }
            if(from==solo_) { submit(Role::solo); return; }
        }
        CUIDialogWnd::SendMessage(from,msg,data);
    }
    bool OnKeyboardAction(int key,EUIMessages event) override {
        if(event==WINDOW_KEY_PRESSED) {
            switch(key) {
            case SDL_SCANCODE_ESCAPE: HideDialog(); return true;
            case SDL_SCANCODE_TAB: {
                const auto* current=GetKeyboardCapturer();const bool reverse=(SDL_GetModState()&KMOD_SHIFT)!=0;
                if(!ip_->IsEnabled()||!port_->IsEnabled()){release_edit();nick_->CaptureFocus(true);return true;}
                auto* next=reverse?(current==nick_?port_:(current==port_?ip_:nick_)):
                    (current==ip_?port_:(current==port_?nick_:ip_));
                release_edit();next->CaptureFocus(true);return true;
            }
            case SDL_SCANCODE_F1: if(host_->IsShown()&&host_->IsEnabled())SendMessage(host_,BUTTON_CLICKED);return true;
            case SDL_SCANCODE_F2:
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
                if(remote_panel_==1){if(remote_button_->IsShown()&&remote_button_->IsEnabled())SendMessage(remote_button_,BUTTON_CLICKED);return true;}
#endif
                if(join_->IsShown()&&join_->IsEnabled())SendMessage(join_,BUTTON_CLICKED);return true;
            case SDL_SCANCODE_F3: if(solo_->IsShown()&&solo_->IsEnabled())SendMessage(solo_,BUTTON_CLICKED);return true;
            case SDL_SCANCODE_F4:
#if defined(OXRMP_MENU_REMOTE_PREFLIGHT)
                if(remote_panel_==1){if(remote_button_->IsShown()&&remote_button_->IsEnabled())SendMessage(remote_button_,BUTTON_CLICKED);return true;}
#endif
                if(probe_controls_&&join_->IsShown()&&join_->IsEnabled())SendMessage(join_,BUTTON_CLICKED);return true;
            }
        }
        return CUIDialogWnd::OnKeyboardAction(key,event);
    }
};
}

// Included by MainMenu.cpp only: its UI owns this modal for the same lifetime
// as its stock Lua dialog. The pinned engine owns the native submenu rows;
// retail scripts, original music and assets remain untouched.
#include "menu_entry.hpp"
#include "ui/UIMMShniaga.h"
namespace oxrmp::coop_menu {
namespace { Dialog* dialog=nullptr; CUIMMShniaga* underlying=nullptr; bool root_shown{},root_enabled{}; }
const char* entry_text() { return menu_text::title(russian()); }
const char* submenu_text(unsigned row) { return menu_text::coop_entry(russian(),row); }
void open(CUIMMShniaga& menu,Entry entry) {
    if(!dialog) dialog=xr_new<Dialog>();
    if(dialog->IsShown()) return;
    dialog->set_entry(entry);
    underlying=&menu;root_shown=menu.IsShown();root_enabled=menu.IsEnabled();
    underlying->SetVisibleMagnifier(false);underlying->Show(false);
    MainMenu()->StartDialog(dialog,false);
    if(!dialog->IsShown())restore_root();
}
inline void finish_host_route(Dialog& d,Entry entry) {
    auto* menu=underlying;
    if(!menu){menu_session::cancel_cold_host_selection();return;}
    d.HideDialog(); // returns stock focus and magnifier before navigation
    menu_session::native_create_entry(entry==Entry::create&&!g_pGameLevel);
    menu_session::native_continue_entry(entry==Entry::continue_campaign&&!g_pGameLevel);
    if(entry==Entry::continue_campaign)menu->OXRMPShowStockLoad();
    else if(entry==Entry::create&&!g_pGameLevel)menu->ShowPage(CUIMMShniaga::epi_new_game);
}
inline void restore_root() {
    if(underlying) { underlying->Show(root_shown);underlying->Enable(root_enabled);underlying->SetVisibleMagnifier(root_shown);underlying=nullptr; }
}
inline void clear_dialog() {
    if(dialog) { dialog->HideDialog(); restore_root(); xr_delete(dialog); }
}
}
