// Included in stock_story_zone::detail. Observe the actual freshly created
// offline stock squad member, not a received command or a source-bypassing
// spawn request. Native code never creates, relocates or inserts a hint.
inline bool squad_spawn_callsite(lua_State* vm,lua_Debug& frame){
    if(!lua_checkstack(vm,96)||lua_gethook(vm))return false;
    string_path fixed{};if(!FS.update_path(fixed,"$game_scripts$","sim_squad_scripted.script",false))return false;
    const std::string source=std::string("@")+fixed;
    for(int depth=0;depth<16;++depth){
        if(!lua_getstack(vm,depth,&frame))return false;
        if(!lua_getinfo(vm,"Sl",&frame)||!frame.what||!frame.source)return false;
        if(!std::strcmp(frame.what,"C"))continue;
        return source==frame.source&&frame.currentline==526&&frame.linedefined==509&&frame.lastlinedefined==531;
    }return false;
}
inline bool squad_spawn_near(double object,double group,double node,double graph)noexcept{
    using namespace luabind::detail;
    namespace mp=managed_alife_proximity;
    try{
        const auto whole=[](double n,double min,double max){return std::isfinite(n)&&n>=min&&n<=max&&std::floor(n)==n;};
        if(!whole(object,1.,UINT16_MAX-1.)||!whole(group,1.,UINT16_MAX-1.)||object==group||!whole(node,0.,UINT32_MAX-1.)||!whole(graph,0.,UINT16_MAX-1.)||
           !g_ai_space||!ai().get_alife()||!ai().get_game_graph()||!ai().get_level_graph()||!GEnv.ScriptEngine||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
        const auto& sim=ai().alife();const auto scope=mp::scope(sim);mp::Pass pass(scope);
        if(!mp::current(scope))return false;
        const auto id=static_cast<u16>(object),sid=static_cast<u16>(group);const auto lv=static_cast<u32>(node);const auto gv=static_cast<u16>(graph);
        const auto* row=sim.objects().object(id,true);const auto* squad=dynamic_cast<const CSE_ALifeOnlineOfflineGroup*>(sim.objects().object(sid,true));
        const auto* member=dynamic_cast<const CSE_ALifeMonsterAbstract*>(row);
        if(!row||!squad||!member||!mp::creature(*row)||!member->g_Alive()||member->m_group_id!=sid||row->m_bOnline||squad->m_bOnline||
           row->m_tSpawnID!=UINT16_MAX||row->ID_Phantom!=UINT16_MAX||row->m_tNodeID!=lv||row->m_tGraphID!=gv||
           !mp::canonical(*row,sim,scope)||!mp::canonical(*squad,sim,scope)||squad->squad_members().size()>256||
           !ai().level_graph().valid_vertex_id(lv)||!ai().game_graph().valid_vertex_id(gv)||ai().game_graph().vertex(gv)->level_id()!=scope.level)return false;
        const auto members=squad->squad_members().find(id);
        if(members==squad->squad_members().end()||members->second!=member)return false;
        // Never set a fresh hint on an already-online squad. Its stock
        // registration may have already entered the binder before this Lua
        // line, leaving a later stale vertex. The original solo branch is unchanged.
        const auto position=row->o_Position;const float radius=sim.switch_distance();
        if(!std::isfinite(radius)||radius<=0.f)return false;
        const auto distance2=mp::nearest_distance2(scope,position);
        if(!distance2||double(*distance2)>double(radius)*radius)return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
        struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
        lua_Debug frame{};if(!squad_spawn_callsite(vm,frame))return false;
        const auto self=local_at(vm,frame,"self"),obj=local_at(vm,frame,"obj"),point=local_at(vm,frame,"position");
        const auto local_lv=local_at(vm,frame,"lv_id"),local_gv=local_at(vm,frame,"gv_id");
        if(!self||!obj||!point||!local_lv||!local_gv||lua_type(vm,local_lv)!=LUA_TNUMBER||lua_tonumber(vm,local_lv)!=node||
           lua_type(vm,local_gv)!=LUA_TNUMBER||lua_tonumber(vm,local_gv)!=graph)return false;
        lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
        if(!raw(vm,globals,"sim_squad_scripted")||!stock_instance(vm,self,lua_gettop(vm),"sim_squad_scripted"))return false;
        const auto* squad_instance=get_instance(vm,self);
        if(!squad_instance||squad_instance->get_instance(registered_class<CSE_ALifeOnlineOfflineGroup>::id).first!=squad)return false;
        const auto* human=dynamic_cast<const CSE_ALifeHumanStalker*>(row);const auto* monster=dynamic_cast<const CSE_ALifeMonsterBase*>(row);
        if((!human&&!monster)||!raw(vm,globals,human?"se_stalker":"se_monster")||!stock_instance(vm,obj,lua_gettop(vm),human?"se_stalker":"se_monster"))return false;
        const auto* body=get_instance(vm,obj);
        if(!body||(human?body->get_instance(registered_class<CSE_ALifeHumanStalker>::id).first!=human:
            body->get_instance(registered_class<CSE_ALifeMonsterBase>::id).first!=monster))return false;
        if(lua_type(vm,point)!=LUA_TUSERDATA||lua_objlen(vm,point)!=sizeof(object_rep))return false;
        const auto* vector_instance=get_instance(vm,point);const auto* cls=vector_instance?vector_instance->crep():nullptr;
        if(!cls||cls->get_class_type()!=class_rep::cpp_class||!cls->name()||std::strcmp(cls->name(),"vector"))return false;
        const auto* supplied=static_cast<const Fvector*>(vector_instance->get_instance(registered_class<Fvector>::id).first);
        if(!supplied||!_valid(*supplied)||supplied->x!=position.x||supplied->y!=position.y||supplied->z!=position.z)return false;
        // The real original singleton hint table must still be empty for
        // this just-created member. Never overwrite another pending stamp.
        if(!raw(vm,globals,"db")||!raw(vm,lua_gettop(vm),"spawned_vertex_by_id")||!lua_istable(vm,-1)||lua_getmetatable(vm,-1))return false;
        lua_rawgeti(vm,-1,id);if(!lua_isnil(vm,-1))return false;
        if(!original_surge_task::cop_resource("$game_scripts$","sim_squad_scripted.script",relocate_squad_script)||
           !stock_squad_spawn::dependencies(original_surge_task::cop_resource)||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!mp::current(scope)||
           sim.objects().object(id,true)!=row||sim.objects().object(sid,true)!=squad||row->m_bOnline||squad->m_bOnline||!member->g_Alive()||member->m_group_id!=sid||
           row->m_tNodeID!=lv||row->m_tGraphID!=gv||row->o_Position.x!=position.x||row->o_Position.y!=position.y||row->o_Position.z!=position.z||sim.switch_distance()!=radius)return false;
        const auto again=squad->squad_members().find(id);const auto checked=mp::nearest_distance2(scope,position);
        return again!=squad->squad_members().end()&&again->second==member&&checked&&*checked==*distance2&&mp::current(scope);
    }catch(...){return false;}
}
