// Included in stock_story_zone::detail. Exactly the original corpse
// selection callback, never a native release, inventory or story mutation.
struct CorpseCleanupFrames{lua_Debug selector{},release{},moving{};};
inline std::optional<CorpseCleanupFrames> corpse_cleanup_frames(lua_State* vm){
    if(!lua_checkstack(vm,128)||lua_gethook(vm))return {};
    string_path fixed{},caller{};
    if(!FS.update_path(fixed,"$game_scripts$","release_body_manager.script",false)||!FS.update_path(caller,"$game_scripts$","xr_motivator.script",false))return {};
    const std::string source=std::string("@")+fixed,binder=std::string("@")+caller;
    CorpseCleanupFrames out;unsigned n=0;
    for(int depth=0;depth<16;++depth){
        lua_Debug frame{};if(!lua_getstack(vm,depth,&frame))return {};
        if(!lua_getinfo(vm,"Sl",&frame)||!frame.what||!frame.source)return {};
        if(!std::strcmp(frame.what,"C"))continue;
        switch(n++){
        case 0:if(source!=frame.source||frame.currentline!=27||frame.linedefined!=16||frame.lastlinedefined!=36)return {};out.selector=frame;break;
        case 1:if(source!=frame.source||frame.currentline!=84||frame.linedefined!=79||frame.lastlinedefined!=101)return {};out.release=frame;break;
        case 2:if(source!=frame.source||frame.currentline!=73||frame.linedefined!=60||frame.lastlinedefined!=77)return {};out.moving=frame;break;
        case 3:if(binder!=frame.source||!((frame.currentline==117&&frame.linedefined==64&&frame.lastlinedefined==179)||
            (frame.currentline==339&&frame.linedefined==287&&frame.lastlinedefined==340)))return {};return out;
        default:return {};
        }
    }return {};
}
inline bool corpse_cleanup_party_present(){
    return native::is_host()&&native::shared_campaign()&&
        (native_guest_host_runtime::remote_manual_load_required()||!native_guest_host_runtime::runtime().idle()||!native::sync_members().empty());
}
inline double corpse_cleanup_distance(double requested)noexcept{
    using namespace luabind::detail;
    namespace mp=managed_alife_proximity;
    // Negative always preserves the original outside an actual shared
    // party / exact callback. Once a same-level stock corpse is identified
    // in that callback, uncertain admission/physics defers irreversible
    // deletion rather than declaring the body far away.
    bool protecting=false;
    try{
        if(!std::isfinite(requested)||requested<1.||requested>=UINT16_MAX||std::floor(requested)!=requested||!corpse_cleanup_party_present()||
           !g_pGameLevel||!g_actor||!g_ai_space||!ai().get_alife()||!ai().get_game_graph()||!GEnv.ScriptEngine||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return -1.;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return -1.;
        struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
        auto frames=corpse_cleanup_frames(vm);if(!frames)return -1.;
        struct PinMemo{const void* filesystem{};const void* vm{};const void* scene{};std::uint64_t load{};u32 frame{};bool valid{};};
        static thread_local PinMemo memo;
        const auto load=managed_scripted_emission::native_load_serial();
        if(memo.filesystem!=xr_FS.get()||memo.vm!=vm||memo.scene!=g_pGameLevel||memo.load!=load||memo.frame!=Device.dwFrame){
            memo={xr_FS.get(),vm,g_pGameLevel,load,Device.dwFrame,original_surge_task::cop_resource("$game_scripts$","release_body_manager.script",stock_corpse_cleanup::manager)&&
                stock_corpse_cleanup::dependencies(original_surge_task::cop_resource)};
        }
        if(!memo.valid)return -1.;
        const auto id=static_cast<u16>(requested);
        const auto& sim=ai().alife();const auto scope=mp::scope(sim);const auto* row=sim.objects().object(id,true);
        const auto* corpse=dynamic_cast<const CSE_ALifeMonsterAbstract*>(row);
        if(!row||!corpse||!mp::creature(*row)||corpse->g_Alive())return -1.;
        const auto body_at=local_at(vm,frames->selector,"object"),entry=local_at(vm,frames->selector,"v"),index=local_at(vm,frames->selector,"k");
        const auto table=local_at(vm,frames->selector,"release_tbl"),manager=local_at(vm,frames->release,"self"),moving=local_at(vm,frames->moving,"self");
        const auto actor_at=local_at(vm,frames->selector,"actor");
        if(!body_at||!entry||!index||!table||!manager||!moving||!actor_at||!lua_rawequal(vm,manager,moving)||
           !lua_istable(vm,table)||lua_getmetatable(vm,table)||lua_type(vm,index)!=LUA_TNUMBER||
           !wrapper(vm,actor_at,g_actor->OXRMP_ExistingLuaGameObject()))return -1.;
        const auto key=lua_tonumber(vm,index);if(!(key>=1&&key<=65534)||key!=std::floor(key))return -1.;
        lua_rawgeti(vm,table,int(key));if(!lua_rawequal(vm,-1,entry)||!raw(vm,entry,"id")||lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=requested)return -1.;
        lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
        if(!raw(vm,globals,"release_body_manager"))return -1.;const int module=lua_gettop(vm);
        const int fields=stock_instance(vm,manager,module,"Crelease_body");
        if(!fields||!same_field(vm,fields,"release_objects_table",table)||!raw(vm,module,"get_release_body_manager")||!lua_isfunction(vm,-1))return -1.;
        const int getter=lua_gettop(vm);const auto* name=lua_getupvalue(vm,getter,1);
        if(!name||std::strcmp(name,"RB_manager")||!lua_rawequal(vm,-1,manager)||lua_getupvalue(vm,getter,2))return -1.;
        if(lua_type(vm,body_at)!=LUA_TUSERDATA||lua_objlen(vm,body_at)!=sizeof(object_rep))return -1.;
        const auto* body=get_instance(vm,body_at);const auto* human=dynamic_cast<const CSE_ALifeHumanStalker*>(row);const auto* monster=dynamic_cast<const CSE_ALifeMonsterBase*>(row);
        if(!body||(!human&&!monster)||(human?body->get_instance(registered_class<CSE_ALifeHumanStalker>::id).first!=human:
           body->get_instance(registered_class<CSE_ALifeMonsterBase>::id).first!=monster))return -1.;
        // Other maps keep stock cleanup semantics. Same-level dead bodies
        // must never be treated as far merely because a guest pose is missing.
        if(ai().game_graph().valid_vertex_id(row->m_tGraphID)&&scope.valid()&&ai().game_graph().vertex(row->m_tGraphID)->level_id()!=scope.level)return -1.;
        protecting=true;
        if(!owner_ready()||!scope.valid()||!physics_world()||!mp::canonical(*row,sim,scope)||row->ID_Phantom!=UINT16_MAX)return 0.;
        const auto source=campaign_native::HostAgentSource::bind(*g_actor);
        if(!source)return 0.;
        // Stock offline rows survive in the simulator after Perform_destroy
        // removed the online server entity. Retain the exact preimage (nil
        // is valid for an offline row), never demand an online surrogate.
        const auto* server_row=source->host.ID_to_entity(id);
        if(row->m_bOnline?server_row!=row:(server_row&&server_row!=row))return 0.;
        const auto original=row->o_Position;const auto story=g_actor;const auto scene=g_pGameLevel;const auto host_pos=story->Position();
        const auto epoch=native::connection_epoch();const auto world=native::ground_generation();const auto step=physics_world()->StepsNum();
        if(!epoch||!world||!step||!_valid(original)||!_valid(host_pos))return 0.;
        CGameObject* live=nullptr;std::optional<campaign_view::NativeBirth> birth;Fvector physical=original;
        if(row->m_bOnline){
            live=smart_cast<CGameObject*>(Level().Objects.net_Find(id));
            if(!live||!(birth=source->birth(*live,human!=nullptr))||!live->cast_entity_alive()||live->cast_entity_alive()->g_Alive()||!_valid(live->Position()))return 0.;
            physical=live->Position();
        }else if(Level().Objects.net_Find(id))return 0.;
        const auto still=[&]{
            if(!owner_ready()||!corpse_cleanup_party_present()||g_actor!=story||g_pGameLevel!=scene||Level().Server!=&source->host||native::connection_epoch()!=epoch||native::ground_generation()!=world||
               !physics_world()||physics_world()->StepsNum()!=step||!managed_sleep_zone::detail::same_position(story->Position(),host_pos)||!(mp::scope(sim)==scope)||
               sim.objects().object(id,true)!=row||source->host.ID_to_entity(id)!=server_row||corpse->g_Alive()||!mp::canonical(*row,sim,scope)||
               !managed_sleep_zone::detail::same_position(row->o_Position,original)||bool(row->m_bOnline)!=bool(live))return false;
            if(!live)return !Level().Objects.net_Find(id);
            return Level().Objects.net_Find(id)==live&&source->birth(*live,human!=nullptr)==birth&&
                managed_sleep_zone::detail::same_position(live->Position(),physical);
        };
        if(!still())return 0.;
        std::optional<float> distance2;unsigned count=0;bool malformed=false;
        const auto inspect=[&](const CActor& guest,const CSE_ALifeCreatureActor& entity,const observer_control::Lease& lease,
            const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool admitted){
            if(!admitted||!still()||++count>bootstrap::max_managed_guests||!lease.alive()||lease.session()!=epoch||lease.world()!=world||
               !native_guest_actor::valid(pose)||pose.world!=world||guest.ID()!=pose.id||entity.ID!=pose.id||&guest==story||guest.spatial.node_ptr||
               guest.getDestroy()||!guest.g_Alive()||!entity.g_Alive()||solved.step!=step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||
               !managed_sleep_zone::detail::same_solved_position(guest.Position(),pose)){malformed=true;return;}
            // Either native corpse position can be nearer than the CSE's
            // quantized pose. Use the smaller radius, never delete at a
            // stale server coordinate while the visible body is nearby.
            const auto a=guest.Position().distance_to_sqr(original),b=guest.Position().distance_to_sqr(physical);
            if(!std::isfinite(a)||!std::isfinite(b)||a<0.f||b<0.f){malformed=true;return;}
            const auto value=std::min(a,b);if(!distance2||value<*distance2)distance2=value;
        };
        bool complete=false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if(native_guest_host_runtime::remote_manual_load_required()){
            if(!native_guest_host_runtime::runtime().idle())return 0.;
            complete=native_guest_host_runtime::remote_pending::native_owner().visit_zone_party(
                [&](native_guest::Registry&,const CActor& guest,const CSE_ALifeCreatureActor& entity,const observer_control::Lease& lease,
                    const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){inspect(guest,entity,lease,pose,solved,true);});
        }else
#endif
        complete=native_guest_host_runtime::visit_managed_sensory_party(inspect);
        return complete&&!malformed&&count&&distance2&&still()?double(*distance2):0.;
    }catch(...){return protecting?0.:-1.;}
}
