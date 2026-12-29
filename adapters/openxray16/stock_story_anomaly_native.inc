// Borrow only the exact existing two-way stock registry. No getter call.
inline std::optional<u16> stock_world_story_id(lua_State* vm,const char* name){
    using namespace luabind::detail;
    if(!name||!lua_checkstack(vm,48))return {};
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const auto globals=lua_gettop(vm);
    if(!raw(vm,globals,"story_objects"))return {};const auto module=lua_gettop(vm);
    if(!raw(vm,module,"get_story_objects_registry"))return {};const auto getter=lua_gettop(vm);
    const auto* up=lua_getupvalue(vm,getter,1);if(!up||std::strcmp(up,"story_obj_registry")||lua_getupvalue(vm,getter,2))return {};
    const auto registry=lua_gettop(vm);const auto fields=stock_instance(vm,registry,module,"story_objects_registry");
    string_path fixed{};if(!fields||!FS.update_path(fixed,"$game_scripts$","story_objects.script",false))return {};
    const auto source=std::string("@")+fixed;
    if(!board_method(vm,registry,fields,module,"get",source.c_str(),42,44)||
       !raw(vm,fields,"id_by_story_id")||!lua_istable(vm,-1)||lua_getmetatable(vm,-1))return {};
    const auto direct=lua_gettop(vm);if(!raw(vm,direct,name)||lua_type(vm,-1)!=LUA_TNUMBER)return {};
    const auto value=lua_tonumber(vm,-1);if(!std::isfinite(value)||value<=0||value>=UINT16_MAX||std::floor(value)!=value)return {};
    const auto id=static_cast<u16>(value);lua_pop(vm,1);
    if(!raw(vm,fields,"story_id_by_id")||!lua_istable(vm,-1)||lua_getmetatable(vm,-1))return {};
    const auto reverse=lua_gettop(vm);lua_rawgeti(vm,reverse,id);if(!text(vm,-1,name))return {};lua_pop(vm,1);
    // The exact current two-way story name/id relation must be unique.
    for(unsigned pass=0;pass<2;++pass){
        const auto table=pass?reverse:direct;unsigned count=0,matches=0;lua_pushnil(vm);
        while(lua_next(vm,table)){
            const auto num=pass?-2:-1,key=pass?-1:-2;
            if(++count>65534||lua_type(vm,num)!=LUA_TNUMBER||lua_type(vm,key)!=LUA_TSTRING)return {};
            const auto n=lua_tonumber(vm,num);if(!std::isfinite(n)||n<0||n>=UINT16_MAX||std::floor(n)!=n)return {};
            const bool named=text(vm,key,name);if(named!=(n==id))return {};
            if(named)++matches;lua_pop(vm,1);
        }
        if(matches!=1)return {};
    }
    return id;
}
// The only admitted new action is the original stock activate-electric-zone
// row. The currently running sr_idle condlist, not OXRMP, calls ZoneEnable.
inline bool anomaly_ready(lua_State* vm,const Rule& rule){
    using namespace luabind::detail;
    if(!rule.anomaly)return true;
    using namespace original_surge_task;
    if(!owner_ready()||!g_actor||!lua_checkstack(vm,112)||lua_gethook(vm)||!pSettings||!g_ai_space||!Level().Server||
       !cop_resource("$game_scripts$","xr_effects.script",spawn_effects)||
       !cop_resource("$game_scripts$","_g.script",cop::cover_inputs[5].pin)||
       !cop_resource("$game_scripts$","story_objects.script",cop::cover_inputs[6].pin)||
       !managed_shelter_native::cop_cover_callback("xr_effects","enable_anomaly","xr_effects.script",2022,2032)||
       !managed_shelter_native::cop_cover_callback("xr_effects","disable_anomaly","xr_effects.script",2034,2044)||
       !managed_shelter_native::cop_cover_callback(nullptr,"get_story_object","_g.script",796,800)||
       !managed_shelter_native::cop_cover_callback("story_objects","get_story_objects_registry","story_objects.script",80,85))return false;
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    const auto host=campaign_native::HostAgentSource::bind(*g_actor);if(!host)return false;
    const auto resolved=stock_world_story_id(vm,rule.anomaly);if(!resolved)return false;const auto id=*resolved;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const auto globals=lua_gettop(vm);
    auto* zone=dynamic_cast<CCustomZone*>(Level().Objects.net_Find(id));
    const auto* entity=dynamic_cast<const CSE_ALifeAnomalousZone*>(host->host.ID_to_entity(id));
    if(!zone||!entity||zone->ID()!=id||zone->getDestroy()||!zone->getReady()||!zone->is_spawned()||!zone->Local()||zone->H_Parent()||
       !zone->cNameSect().c_str()||!zone->GetCForm()||entity->ID_Phantom!=UINT16_MAX||entity->m_owner_id!=u32(-1)||entity->m_tClassID!=zone->GetClassId()||
       entity->m_tHitType!=zone->GetHitType()||!entity->m_bALifeControl||!entity->m_bOnline||
       (entity->m_story_id!=INVALID_STORY_ID&&host->sim.story_objects().object(entity->m_story_id,true)!=entity)||
       !campaign_native::host_world_row(entity,&host->local,host->sim.objects().object(id,true),host->graph,id,zone->cNameSect().c_str(),zone->story_id(),Level().name().c_str())||
       !managed_zone_stock::entity_matches(*zone,*entity)||!managed_zone_stock::geometry(*zone,*entity))return false;
    // Exact original get_story_object selects the existing db object before
    // the generic level lookup. Require that current, actual native wrapper;
    // a stale/missing/modified Lua target does not authorize an enable call.
    if(!raw(vm,globals,"db")||!raw(vm,lua_gettop(vm),"storage")||!lua_istable(vm,-1))return false;
    lua_rawgeti(vm,-1,id);
    if(!raw(vm,lua_gettop(vm),"object")||!wrapper(vm,lua_gettop(vm),zone->OXRMP_ExistingLuaGameObject()))return false;
    const auto* actual=get_instance(vm,lua_gettop(vm));actual->crep()->get_table(vm);
    if(!raw(vm,lua_gettop(vm),"enable_anomaly")||!lua_iscfunction(vm,-1)||!is_luabind_function(vm,-1))return false;
    // The existing stock native anomaly phase/contact and publication hooks
    // will observe this same zone after the genuine Lua call. No direct
    // ZoneEnable, hit, clock advance or guessed electric-zone ID here.
    return !zone->IsEnabled()&&zone->ZoneState()==CCustomZone::eZoneStateDisabled&&zone->GetHitType()==ALife::eHitTypeShock&&
        managed_zone_stock::family(*zone)==managed_zone_stock::Family::common&&owner_ready()&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan);
}
