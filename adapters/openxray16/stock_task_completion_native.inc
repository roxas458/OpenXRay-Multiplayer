#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
struct PendingCompletion{
    GuestClaim guest;Scope scope;Root active;comp::Recipe source;
    std::string trigger;std::uint64_t received{},serial{};
    Clock::time_point at;
};
std::vector<PendingCompletion>& completion_pending(){static thread_local std::vector<PendingCompletion> rows;return rows;}
inline thread_local std::uint64_t next_completion_serial{};
bool completion_live(const PendingCompletion& p,const Scope& now,Clock::time_point t){
    if(!p.guest.live()||!(p.scope==now)||!(p.guest.story==now.story)||t<p.at||t-p.at>=std::chrono::seconds(30)||
       !g_actor||g_actor!=now.story.actor||!g_actor->m_known_info_registry||!g_ai_space||!ai().get_alife())return false;
    const auto& ir=ai().alife().registry(static_cast<CInfoPortionRegistry*>(nullptr));
    if(g_actor->m_known_info_registry->registry().objects_ptr()!=stock_quest::owner_rows(ir))return false;
    INFO_DATA d;return g_actor->GetInfo(p.trigger.c_str(),d)&&d.receive_time==p.received;
}
bool conditions_live(const PendingCompletion& p){
    for(const auto& f:p.source.requirements)if(bool(g_actor->HasInfo(f.name.c_str()))!=f.required)return false;
    return true;
}
void prune_completion(const std::optional<Scope>& scope){
    auto& rows=completion_pending();if(!scope||!zone::owner_ready()){rows.clear();return;}
    const auto t=Clock::now();
    rows.erase(std::remove_if(rows.begin(),rows.end(),[&](const auto& p){return !completion_live(p,*scope,t);}),rows.end());
}
std::optional<std::string> mounted_task_table(unsigned dep){
    if(dep<6||dep>8||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
    const auto& file=stock_task_party::dependencies[dep];
    string_path path{};if(!FS.update_path(path,file.alias,file.path,false))return {};
    struct Reader{IReader* ptr;~Reader(){if(ptr)FS.r_close(ptr);}} in{FS.r_open(path)};
    if(!in.ptr||!in.ptr->pointer()||in.ptr->length()!=file.pin.size)return {};
    const auto* bytes=static_cast<const u8*>(in.ptr->pointer());const std::string_view text(reinterpret_cast<const char*>(bytes),file.pin.size);
    if(!stock_task_party::matches(file.pin,text,crypto::xr_sha1::calculate(bytes,static_cast<u32>(file.pin.size))))return {};
    return std::string(text);
}
void arm_completion(const GuestClaim& guest,std::string_view flag,std::uint64_t received){
    if(!g_pGameLevel||!guest.live()||!zone::owner_ready()||!sources_current())return;
    const auto actual=snapshot(&Level().GameTaskManager());if(!actual||!(actual->scope.story==guest.story))return;
    const auto now=Clock::now();prune_completion(actual->scope);
    // Only three exact original regional task tables. No generated retail
    // quest bodies, caller-provided task IDs or invocation of original Lua.
    std::array<std::optional<std::string>,3> text;for(unsigned i=0;i<text.size();++i){text[i]=mounted_task_table(i+6);if(!text[i])return;}
    auto& pending=completion_pending();
    for(const auto& root:actual->roots){
        if(root.phase!=QuestPhase::active||pending.size()>=64||next_completion_serial==UINT64_MAX)continue;
        if(std::any_of(pending.begin(),pending.end(),[&](const auto& p){return p.active.native==root.native;}))continue;
        std::optional<comp::Recipe> found;
        for(unsigned i=0;i<text.size();++i){
            auto candidate=comp::recipe(*text[i],root.id,i+6);
            if(!candidate||!comp::trigger(*candidate,flag))continue;
            if(found){found.reset();break;}found=std::move(candidate);
        }
        if(!found)continue;
        PendingCompletion p{guest,actual->scope,root,std::move(*found),std::string(flag),received,0,now};
        // Check the genuinely active native task and its already-instantiated
        // original manager row; missed/stale/foreign scopes confer nothing.
        if(!completion_live(p,actual->scope,now)||!conditions_live(p)||
           !exact_script_root(*static_cast<const CGameTask*>(root.native))||!manager_bound_with_completion(root,&p.source))continue;
        p.serial=++next_completion_serial;pending.push_back(std::move(p));
    }
}
#endif
