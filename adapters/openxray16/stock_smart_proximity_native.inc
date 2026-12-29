// Included in stock_story_zone::detail. No Lua action invocation, synthetic
// job/spawn, or object ownership changes. The stock smart still evaluates
// every original respawn gate and performs all jobs and squad creation.
inline bool smart_proximity_callsite(lua_State* vm,lua_Debug& frame){
    if(!lua_checkstack(vm,48)||lua_gethook(vm))return false;
    string_path fixed{};if(!FS.update_path(fixed,"$game_scripts$","smart_terrain.script",false))return false;
    const std::string source=std::string("@")+fixed;
    for(int depth=0;depth<16;++depth){
        if(!lua_getstack(vm,depth,&frame))return false;
        if(!lua_getinfo(vm,"Sl",&frame)||!frame.what||!frame.source)return false;
        if(!std::strcmp(frame.what,"C"))continue;
        if(source!=frame.source)return false;
        return ((frame.currentline==1026||frame.currentline==1040)&&frame.linedefined==1003&&frame.lastlinedefined==1064)||
            (frame.currentline==1405&&frame.linedefined==1394&&frame.lastlinedefined==1410);
    }return false;
}
// Only immutable coordinates are shared across scheduler threads. Reuse
// the existing ALife pass's scope/era; no gameplay or transport calls on a
// scheduler worker. Resolve the smart from the canonical stock registry
// in the native callback's own stock context, not a received client ID.
inline double smart_proximity(double requested)noexcept{
    using namespace luabind::detail;
    namespace mp=managed_alife_proximity;
    try{
        if(!std::isfinite(requested)||requested<1.||requested>=UINT16_MAX||std::floor(requested)!=requested||
            !g_ai_space||!ai().get_alife()||!GEnv.ScriptEngine||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return -1.;
        const auto& sim=ai().alife();const auto scope=mp::scope(sim);mp::Pass pass(scope);
        if(!mp::current(scope))return -1.;
        const auto id=static_cast<u16>(requested);const auto* row=sim.objects().object(id,true);
        const auto* smart=dynamic_cast<const CSE_ALifeSmartZone*>(row);
        if(!smart||smart->ID!=id||!mp::canonical(*smart,sim,scope)||smart->ID_Phantom!=UINT16_MAX)return -1.;
        const auto position=smart->o_Position;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return -1.;
        struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
        lua_Debug frame{};if(!smart_proximity_callsite(vm,frame))return -1.;
        const auto self=local_at(vm,frame,"self");
        lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
        if(!self||!raw(vm,globals,"smart_terrain")||!stock_instance(vm,self,lua_gettop(vm),"se_smart_terrain"))return -1.;
        const auto* instance=get_instance(vm,self);
        if(!instance||instance->get_instance(registered_class<CSE_ALifeSmartZone>::id).first!=smart)return -1.;
        // Rechecking the same exact mounted file for every smart each frame
        // would add substantial VFS traffic. Cache only the byte-pin verdict
        // on this thread for the immutable published proximity image.
        struct PinMemo{const void* filesystem{};const void* vm{};mp::Scope scope{};mp::Clock::time_point at{};std::uint64_t era{};bool valid{};};
        static thread_local PinMemo memo;
        const auto* seen=mp::active;
        if(!seen)return -1.;
        if(memo.filesystem!=xr_FS.get()||memo.vm!=vm||!(memo.scope==scope)||memo.at!=seen->at||memo.era!=seen->era){
            memo={xr_FS.get(),vm,scope,seen->at,seen->era,
                original_surge_task::cop_resource("$game_scripts$","smart_terrain.script",original_surge_task::cop::cover_inputs[3].pin)};
        }
        if(!memo.valid||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!mp::current(scope)||sim.objects().object(id,true)!=row||!mp::canonical(*smart,sim,scope)||
           !(smart->o_Position.x==position.x&&smart->o_Position.y==position.y&&smart->o_Position.z==position.z))return -1.;
        const auto nearest=mp::nearest_distance2(scope,position);
        return nearest&&mp::current(scope)?double(*nearest):-1.;
    }catch(...){return -1.;}
}
