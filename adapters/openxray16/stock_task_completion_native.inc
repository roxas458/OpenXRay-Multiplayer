#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
using CompletionInfo=std::vector<std::pair<std::string,std::uint64_t>>;
struct PendingCompletion{
    GuestClaim guest;Scope scope;Root active;comp::Recipe source;
    std::string trigger;std::uint64_t received{},serial{};
    Clock::time_point at;std::size_t selected{};bool positive=true;std::optional<CompletionInfo> removed_snapshot;
};
std::vector<PendingCompletion>& completion_pending(){static thread_local std::vector<PendingCompletion> rows;return rows;}
inline thread_local std::uint64_t next_completion_serial{};
std::optional<CompletionInfo> completion_info(){
    if(!g_actor||!g_actor->m_known_info_registry||!g_ai_space||!ai().get_alife())return {};
    const auto& ir=ai().alife().registry(static_cast<CInfoPortionRegistry*>(nullptr));
    const auto* canonical=stock_quest::owner_rows(ir);
    if(g_actor->m_known_info_registry->registry().objects_ptr()!=canonical)return {};
    CompletionInfo values;if(!canonical)return values;if(canonical->size()>8192)return {};
    std::set<std::string> unique;
    for(const auto& row:*canonical){
        if(!row.info_id.c_str()||!key_ok(row.info_id.c_str())||!unique.insert(row.info_id.c_str()).second)return {};
        values.emplace_back(row.info_id.c_str(),row.receive_time);
    }
    return values;
}
bool completion_owner_live(const PendingCompletion& p,const Scope& now,Clock::time_point t){
    if(!p.guest.live()||!(p.scope==now)||!(p.guest.story==now.story)||t<p.at||t-p.at>=std::chrono::seconds(30)||
       !g_actor||g_actor!=now.story.actor||!g_actor->m_known_info_registry||!g_ai_space||!ai().get_alife())return false;
    const auto& ir=ai().alife().registry(static_cast<CInfoPortionRegistry*>(nullptr));
    if(g_actor->m_known_info_registry->registry().objects_ptr()!=stock_quest::owner_rows(ir))return false;
    return true;
}
bool completion_live(const PendingCompletion& p,const Scope& now,Clock::time_point t){
    if(!completion_owner_live(p,now,t))return false;
    INFO_DATA d;const bool exists=g_actor->GetInfo(p.trigger.c_str(),d);
    return p.positive?(exists&&d.receive_time==p.received):(!exists&&bool(p.removed_snapshot));
}
bool conditions_live(const PendingCompletion& p){
    // Qualify any actual world-branch function before stock runs it.
    // Its result may change with the original completion effects, so
    // this is a source/identity check, not a selection of on_complete.
    for(const auto& row:p.source.world_rows)for(const auto& check:row.requirements)
        if(check.kind!=comp::Condition::info&&!stock_task_completion_predicates::read(check))return false;
    const auto selected=comp::unique_satisfied(p.source,stock_task_completion_predicates::read);
    return selected&&*selected==p.selected&&comp::trigger(p.source.terminals[*selected],p.trigger,p.positive);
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
void arm_completion(const GuestClaim& guest,std::string_view flag,std::uint64_t received,bool positive=true){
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
            if(!candidate||!comp::trigger(*candidate,flag,positive))continue;
            if(found){found.reset();break;}found=std::move(candidate);
        }
        if(!found||!stock_task_shared_effect::callbacks(found->completion_effects,found->world_effects))continue;
        const auto selected=comp::unique_satisfied(*found,stock_task_completion_predicates::read);
        if(!selected||!comp::trigger(found->terminals[*selected],flag,positive))continue;
        PendingCompletion p{guest,actual->scope,root,std::move(*found),std::string(flag),received,0,now,*selected,positive,positive?std::nullopt:completion_info()};
        // Check the genuinely active native task and its already-instantiated
        // original manager row; missed/stale/foreign scopes confer nothing.
        if(!completion_live(p,actual->scope,now)||!conditions_live(p)||
           !exact_script_root(*static_cast<const CGameTask*>(root.native))||!manager_bound_with_completion(root,&p.source))continue;
        p.serial=++next_completion_serial;pending.push_back(std::move(p));
    }
}
#endif
