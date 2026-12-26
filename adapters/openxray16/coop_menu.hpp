#pragma once
// Native CoP dialog; assets are looked up in the player's existing installation.
#include "menu_session.hpp"
#include "dropin_menu_probe.hpp"
#include "dropin_menu_text.hpp"
#include "remote_level_entry_native.hpp"
#include "world_asset_native.hpp"
#include "static_surface_entry.hpp"
#include "spectator_renderer.hpp"
#include "checkpoint_options.hpp"
#include "menu_text.hpp"
#include "peer_name_edit.hpp"
#include "peer_identity_native.hpp"
#include "runtime_api.hpp"
#include "ui/UIDialogWnd.h"
#include "xrUICore/Buttons/UI3tButton.h"
#include "xrUICore/EditBox/UIEditBox.h"
#include <string>
#include <chrono>
namespace oxrmp::coop_menu {
using menu_session::Role;
inline void restore_root();
inline bool russian() { auto lang=StringTable().GetCurrentLanguage(); return lang.c_str() && !xr_strcmp(lang.c_str(),"rus"); }
class Dialog final: public CUIDialogWnd {
    using Link=menu_session::Link;
    bool ru_=russian(), error_=false, campaign_=false;
    CUIEditBox *ip_,*port_,*nick_;
    CUI3tButton *host_,*join_,*solo_,*back_,*shared_,*apply_,*mode_;
    CUIStatic *status_,*latency_,*help_,*map_assets_,*world_assets_;
    bool probe_controls_=false,map_present_=false;
    std::uint64_t guid_job_=0;
    CUI3tButton* surface_=nullptr;
    std::optional<world_asset::Match> asset_;
    std::chrono::steady_clock::time_point surface_until_{};
    dropin_menu::Probe probe_;
    dropin_menu::Flow<dropin_menu::Probe> check_{probe_};
    dropin_menu::Result shown_=dropin_menu::Result::off;
    std::chrono::steady_clock::time_point next_stats_{};
    CUIStatic* label(float x,float y,float w,float h,const char* text,u32 color,bool title=false) {
        auto* s=xr_new<CUIStatic>("OXRMP label");
        s->SetAutoDelete(true); AttachChild(s);
        s->SetWndPos({x,y}); s->SetWndSize({w,h}); s->TextureOff();
        s->SetFont(title?UI().Font().pFontGraffiti32Russian:UI().Font().pFontLetterica18Russian);
        s->SetTextColor(color); s->SetVTextAlignment(valCenter); s->SetText(text); s->Enable(false);
        return s;
    }
    CUIEditBox* edit(float x,float y,float w,bool name=false) {
        CUIEditBox* e=name?static_cast<CUIEditBox*>(xr_new<NameEdit>()):xr_new<CUIEditBox>(); e->SetAutoDelete(true); AttachChild(e);
        // Allow extra input so invalid suffixes are rejected, not silently truncated to a valid endpoint.
        e->Init(64); e->InitCustomEdit({x,y},{w,25});
        e->InitTexture("ui_inGame2_edit_box_1",false);
        e->SetTextOffset(6,0); e->SetFont(UI().Font().pFontLetterica18Russian); e->SetTextColor(0xffeee6ce);
        return e;
    }
    CUI3tButton* button(float x,float y,float w,const char* text) {
        auto* b=xr_new<CUI3tButton>(); b->SetAutoDelete(true); AttachChild(b);
        b->InitButton({x,y},{w,28}); b->InitTexture("ui_inGame2_Mp_bigbuttone",false);
        b->SetFont(UI().Font().pFontLetterica18Russian); b->SetTextAlignment(CGameFont::alCenter);
        b->SetVTextAlignment(valCenter); b->SetText(text); b->SetTextColor(0xffe6ddc8);
        b->SetStateTextColor(0xffffd990,S_Highlighted); return b;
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
        if(role==Role::client&&probe_controls_){start_probe();return;} // do not downgrade to ordinary Join in the opt-in lab
        stop_probe();
        menu_session::Settings next;
        const auto validation=menu_session::parse(role,ip_->GetText(),port_->GetText(),next);
        if(validation!=menu_session::Input::ok) {
            error_=true; status_->SetTextColor(0xffffa281);
            status_->SetText(validation==menu_session::Input::bad_address?menu_text::bad_ip(ru_):menu_text::bad_port(ru_));
            return;
        }
        if(role!=Role::solo&&!save_name(false))return;
        next.shared_campaign=role!=Role::solo && campaign_;
        release_edit();
        // Clear replicas/physics/HUD and restore background flags before replacing a live role.
        runtime::shutdown(); menu_session::select(next);
        error_=false; refresh();
    }
    void refresh_stats(){
        const auto now=std::chrono::steady_clock::now();if(now<next_stats_)return;
        next_stats_=now+std::chrono::milliseconds(500);
        auto stats=native::session_latency();
        if(!stats.empty())stats=std::string(menu_text::latency(ru_,menu_session::effective().role==Role::host))+stats;
        latency_->SetText(stats.c_str());
    }
    void refresh() {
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
        auto* bg=xr_new<CUIStatic>("OXRMP frame");
        bg->SetAutoDelete(true); AttachChild(bg); bg->SetWndPos({182,148}); bg->SetWndSize({660,505});
        bg->SetStretchTexture(true); bg->InitTexture("ui_inGame2_main_window_small",false); bg->Enable(false);
        label(226,184,570,40,menu_text::title(ru_),0xffeee3c5,true);
        shared_=button(518,191,274,checkpoint_options::shared()?menu_text::checkpoints_on(ru_):menu_text::checkpoints_off(ru_));
        label(226,227,275,22,menu_text::subtitle(ru_),0xffb5aa90);
        mode_=button(518,225,274,menu_text::mode(ru_,false));
        label(226,264,285,23,menu_text::ip(ru_),0xffd5cdbb);
        label(540,264,200,23,menu_text::port(ru_),0xffd5cdbb);
        ip_=edit(226,290,285); port_=edit(540,290,190);
        label(226,323,280,23,menu_text::nickname(ru_),0xffd5cdbb);
        nick_=edit(226,348,285,true);apply_=button(540,347,190,menu_text::apply_name(ru_));
        label(226,377,560,20,menu_text::nick_hint(ru_),0xffbeb49e);
        world_assets_=label(226,405,575,24,menu_text::localhost(ru_),0xffe0d9c8);
        map_assets_=label(226,430,575,24,menu_text::lan(ru_),0xffe0d9c8);
        help_=label(226,455,575,24,menu_text::world(ru_),0xffe0d9c8);
        status_=label(226,490,580,30,"",0xffe9cf95);
        host_=button(225,532,178,menu_text::host(ru_)); join_=button(420,532,178,menu_text::client(ru_));
        solo_=button(615,532,178,menu_text::solo(ru_)); back_=button(615,569,178,menu_text::back(ru_));
        latency_=label(226,570,370,23,"",0xffbeb49e);
        label(226,609,580,20,dropin_menu::opted_in()?dropin_menu::probe_keys(ru_):menu_text::keys(ru_),0xffbeb49e);
        if(dropin_menu::opted_in()){
            latency_->Show(false);map_assets_->SetText("");world_assets_->SetText("");
            probe_controls_=true;join_->SetText(dropin_menu::probe_label(ru_));
            auto* unavailable=button(225,569,373,dropin_menu::load_label(ru_));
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
    }
    void Show(bool value) override {
        if(!value) { stop_probe();release_edit(); restore_root(); }
        CUIDialogWnd::Show(value);
        if(value) {
            const auto cfg=menu_session::effective();
            campaign_=cfg.shared_campaign;mode_->SetText(menu_text::mode(ru_,campaign_));
            const auto port_text=std::to_string(cfg.port);
            nick_->SetText(peer_nick::edit_bytes(identity_native::desired()).c_str());
            ip_->SetText(cfg.address); port_->SetText(port_text.c_str()); error_=false;refresh();
            if(surface_&&static_surface::last()!=static_surface::Outcome::none)
                help_->SetText(static_surface::native_managed_requested()?dropin_menu::managed_restart_hint(ru_):
                    static_surface::control_requested()?
                    dropin_menu::control_result(static_surface::last()==static_surface::Outcome::control_closed,ru_):
                    static_surface::spectator_requested()?
                    dropin_menu::spectator_result(static_surface::last()==static_surface::Outcome::spectator_closed,ru_):
                    dropin_menu::surface_result(static_surface::last()==static_surface::Outcome::loaded,ru_));
        }
    }
    void Update() override { CUIDialogWnd::Update(); tick_probe();refresh();if(!probe_controls_)refresh_stats(); }
    void SendMessage(CUIWindow* from,s16 msg,void* data=nullptr) override {
        if(msg==BUTTON_CLICKED) {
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
            if(from==mode_) { stop_probe();campaign_=!campaign_; mode_->SetText(menu_text::mode(ru_,campaign_));return; }
            if(from==shared_) {
                auto& enabled=checkpoint_options::shared(); enabled=!enabled;
                shared_->SetText(enabled?menu_text::checkpoints_on(ru_):menu_text::checkpoints_off(ru_));
                return;
            }
            if(from==apply_){save_name(true);return;}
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
                auto* next=GetKeyboardCapturer()==ip_?port_:(GetKeyboardCapturer()==port_?nick_:ip_);
                release_edit(); next->CaptureFocus(true); return true;
            }
            case SDL_SCANCODE_F1: submit(Role::host); return true;
            case SDL_SCANCODE_F2: submit(Role::client); return true;
            case SDL_SCANCODE_F3: submit(Role::solo); return true;
            case SDL_SCANCODE_F4: if(probe_controls_){start_probe();return true;}break;
            }
        }
        return CUIDialogWnd::OnKeyboardAction(key,event);
    }
};
}

// Included by MainMenu.cpp only: its UI owns this modal for the same lifetime
// as its stock Lua dialog. No engine class layout/retail script is changed.
#include "menu_entry.hpp"
#include "ui/UIMMShniaga.h"
namespace oxrmp::coop_menu {
namespace { Dialog* dialog=nullptr; CUIMMShniaga* underlying=nullptr; }
const char* entry_text() { return menu_text::title(russian()); }
void open(CUIMMShniaga& menu) {
    if(!dialog) dialog=xr_new<Dialog>();
    if(dialog->IsShown()) return;
    underlying=&menu; underlying->SetVisibleMagnifier(false);
    MainMenu()->StartDialog(dialog,false);
}
inline void restore_root() {
    if(underlying) { underlying->SetVisibleMagnifier(true); underlying=nullptr; }
}
inline void clear_dialog() {
    if(dialog) { dialog->HideDialog(); restore_root(); xr_delete(dialog); }
}
}
