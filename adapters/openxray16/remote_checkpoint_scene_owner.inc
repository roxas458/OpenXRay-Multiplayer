// Included only inside static_surface's private native Level_start owner.
// This consumes the authenticated import as precondition for a *local*
// serverless static map acquisition. It never hands the peer checkpoint to
// the stock save loader, starts a local simulation or claims gameplay Ready.
constexpr char remote_route[]="oxrmp-remote-verified-map-v1"; // fixed local lifecycle sentinel
struct RemotePending final {
    std::unique_ptr<Endpoint> socket;
    remote_checkpoint::VerifiedImport imported;
    mounted_content::Match mounted;
    guest_frontend::Reservation frontend{true};
    const std::thread::id thread=std::this_thread::get_id();
    RemotePending(std::unique_ptr<Endpoint> endpoint,remote_checkpoint::VerifiedImport receipt,mounted_content::Match resources)
        :socket(std::move(endpoint)),imported(std::move(receipt)),mounted(std::move(resources)){}
    RemotePending(RemotePending&&)=default;
    RemotePending(const RemotePending&)=delete;
    bool owner()const noexcept{return thread==std::this_thread::get_id();}
    std::string level()const{return imported.offer().target.adapter.substr(11);}
    static std::filesystem::path saves(){
        string_path local{};
        if(!FS.path_exist("$game_saves$")||!FS.update_path(local,"$game_saves$","oxrmp.remote",false))return {};
        return world_asset::file_path(local).parent_path();
    }
    bool exact(const checkpoint_transfer::Completed& done)const noexcept{
        try{
            if(!owner()||!socket)return false;
            const auto selected=socket->checkpoint_transfer_selection();
            return socket->active()&&!socket->id()&&!socket->is_ready()&&selected&&
                checkpoint_transfer::valid(*selected)&&bootstrap::same(selected->offer,imported.offer())&&
                selected->digest==imported.digest()&&selected->content==imported.content_digest()&&imported.receipt_current(done)&&
                imported.manifest().world==mounted.witness().world&&mounted.witness().digest==imported.content_digest()&&
                mounted.level()==level()&&stock_name(level());
        }catch(...){return false;}
    }
    // Poll/recheck exact current transfer at every native ownership boundary.
    // The title job's file proof never substitutes for the stock owner's
    // independent check, including the actual local saves alias separation.
    std::optional<checkpoint_transfer::Completed> current()noexcept{
        try{
            if(!owner()||!socket)return {};
            for(const auto& message:socket->poll())if(message.kind==Kind::reject)return {};
            auto done=socket->received_checkpoint_transfer();return done&&exact(*done)?done:std::nullopt;
        }catch(...){return {};}
    }
    bool verified_disk(const checkpoint_transfer::Completed& done)const noexcept{
        try{
            if(!exact(done)||!imported.isolated_from(saves()))return false;
            const remote_checkpoint::Witness witness=[this,&done](const bootstrap::Offer& offer,const personal::Binding& member){
                return exact(done)&&bootstrap::same(offer,imported.offer())&&remote_checkpoint::same_member(member,imported.member());
            };
            return imported.current(done,witness)&&exact(done)&&imported.isolated_from(saves());
        }catch(...){return false;}
    }
    bool map_current(CLevel& level)const noexcept{
        if(!owner()||g_pGameLevel!=&level||!level.OXRMP_PreparedGuestFrontend()||!cold(level)||!level.pLevel||
            !level.ObjectSpace.GetStaticModel()||!level.ObjectSpace.GetStaticModel()->get_tris_count()||
            !FS.path_exist("$level$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
        try{
            const char* add=FS.get_path("$level$")->m_Add;if(!add)return false;
            std::string_view folder(add);if(folder.empty()||(folder.back()!='/'&&folder.back()!='\\'))return false;
            folder.remove_suffix(1);
            return remote_entry::same_component(folder,this->level());
        }catch(...){return false;}
    }
    bool installed_map(CLevel& level)const noexcept{
        try{
            const auto actual=level.name();
            return map_current(level)&&actual.c_str()&&remote_entry::same_component(actual.c_str(),this->level());
        }catch(...){return false;}
    }
};
std::optional<RemotePending> remote_pending;
// One native map owner, one install lifetime. The owner itself never
// creates a stock actor, receives a spawn packet, or exposes a gameplay ID.
class RemoteScene final:public pureFrame,public pureRender,public IInputReceiver {
    CLevel& level_;RemotePending source_;RendererLease renderer_;lifetime::Owner install_;
    bool acquired_{},registered_{},captured_{},closing_{},requested_{},accepted_{};
    std::chrono::steady_clock::time_point deadline_{},assets_at_{};
    void close()noexcept{
        if(closing_)return;
        closing_=true;install_.retire();request_disconnect();
    }
public:
    RemoteScene(CLevel& level,RemotePending&& pending):level_(level),source_(std::move(pending)){}
    RemoteScene(const RemoteScene&)=delete;
    ~RemoteScene(){clear();}
    bool open(){
        if(!source_.installed_map(level_)||!source_.mounted.current_serverless(&level_)||!pInput||!Device.b_is_Ready||
            Device.dwPrecacheFrame||load_screen_renderer.IsActive()||!renderer_.acquire_remote_map())return false;
        acquired_=true;
        if(!renderer_.camera_ready(false))return false;
        // Existing stock texture finalization, with no stock Game.Load,
        // HUD/actor registration, PreCache or stock network stage.
        GEnv.Render->DeferredLoad(FALSE);GEnv.Render->ResourcesDeferredUpload();
        const auto done=source_.current();
        if(!done||!source_.verified_disk(*done)||!source_.installed_map(level_)||!source_.mounted.current_serverless(&level_))return false;
        // Only the actual acquired geometry, exact cold frontend birth,
        // retained mounted content and private import's complete disk read
        // permit minting the install mark. The network proof is still a
        // handoff request, not host-side native actor authority.
#if defined(OXRMP_CHECKPOINT_NATIVE_HANDOFF_PRESENT)
        if(!source_.socket->prepare_checkpoint_native_guest(*done,install_.mark(),true))return false;
        requested_=true;
#else
        return false;
#endif
        Device.seqFrame.Add(this,REG_PRIORITY_NORMAL+1);Device.seqRender.Add(this,REG_PRIORITY_NORMAL);registered_=true;
        IR_Capture();captured_=true;
        const auto now=std::chrono::steady_clock::now();deadline_=now+std::chrono::seconds(30);assets_at_=now+std::chrono::seconds(2);
        g_pGamePersistent->ShowLoadingScreen(false);
        Msg("OXRMP: verified remote static map locally acquired; checkpoint-native handoff requested, no gameplay Ready");
        return true;
    }
    void leave()noexcept{close();}
    void OnFrame()override{
        if(closing_)return;
        try{
            const auto now=std::chrono::steady_clock::now();const auto done=source_.current();
            if(!requested_||!done||!install_.mark().alive()||!source_.installed_map(level_)||!renderer_.live()||
                !Device.b_is_Ready||Device.dwPrecacheFrame||(!accepted_&&now>=deadline_)){close();return;}
            if(now>=assets_at_){
                // Complete mounted source census is not a per-render-frame
                // hash. Recheck exact effective descriptors and file custody
                // during the waiting lifecycle instead.
                if(!source_.mounted.current_serverless(&level_)||!source_.imported.isolated_from(RemotePending::saves())){close();return;}
                assets_at_=now+std::chrono::seconds(2);
            }
#if defined(OXRMP_CHECKPOINT_NATIVE_HANDOFF_PRESENT)
            const auto approved=source_.socket->checkpoint_native_guest_receipt();
            if(approved){
                if(approved->side()!=checkpoint_transfer::NativeSide::guest||!approved->live()||!install_.mark().same(approved->install_lifetime())||
                   !bootstrap::same(approved->offer(),source_.imported.offer())||
                   !remote_checkpoint::same_member(approved->member(),source_.imported.member())||
                   approved->digest()!=source_.imported.digest()||approved->content_digest()!=source_.imported.content_digest()){
                    close();return;
                }
                if(!accepted_){
                    if(!source_.verified_disk(*done)||!source_.mounted.current_serverless(&level_)||!source_.installed_map(level_)){
                        close();return;
                    }
                    accepted_=true;
                    Msg("OXRMP: exact authenticated remote native handoff receipt retained; gameplay bridge not admitted");
                }
            }else if(accepted_){close();return;}
#endif
        }catch(...){close();}
    }
    void OnRender()override{
        if(closing_||!renderer_.live())return;
        // This is a waiting panel, not a local freecam/spectator. Do not send
        // input wishes or run CLevel::OnRender / stock actor or camera tasks.
        const bool old=psDeviceFlags.test(rsClearBB);psDeviceFlags.set(rsClearBB,true);Device.Clear();psDeviceFlags.set(rsClearBB,old);
        if(auto* font=UI().Font().pFontLetterica18Russian){
            const auto ru=observer_action_display::russian();
            const auto label=accepted_?journal_view::tr(ru,"Map and handoff verified; gameplay not connected. ESC: menu",
                u8"Карта и передача подтверждены; игра ещё не подключена. ESC: меню"):
                journal_view::tr(ru,"Map verified; waiting for host handoff. ESC: menu",u8"Карта проверена; ожидаем подтверждение хоста. ESC: меню");
            const auto bytes=journal_view::font_bytes(label,font->IsMultibyte(),ru);
            const auto old_color=font->GetColor();font->SetColor(0xffe6d9ba);font->Out(20,25,"%s",bytes.c_str());font->SetColor(old_color);UI().RenderFont();
        }
    }
    void IR_OnKeyboardPress(int key)override{if(key==SDL_SCANCODE_ESCAPE)close();}
    void clear()noexcept{
        install_.retire();if(g_bRendering)std::abort();
        if(registered_){Device.seqFrame.Remove(this);Device.seqRender.Remove(this);registered_=false;}
        if(captured_){if(pInput)IR_Release();captured_=false;}
        source_.socket.reset(); // exact authenticated link retired before map destruction
        if(acquired_){if(!renderer_.finish_render())std::abort();renderer_.clear();acquired_=false;}
        if(g_pGamePersistent)g_pGamePersistent->ShowLoadingScreen(false);
    }
};
std::unique_ptr<RemoteScene> remote_scene;
