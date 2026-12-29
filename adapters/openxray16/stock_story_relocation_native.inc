// A single original missing-hunter group rendezvous. Admit only the real
// offline branch of the original set_squad_position: online reset_animation
// and live talk/combat state cannot inherit this offline proof.
inline bool relocation_ready(lua_State* vm,const Rule& rule){
    using namespace luabind::detail;
    using namespace original_surge_task;
    const auto& recipe=rule.relocate;if(!recipe.latch)return true;
    if(!owner_ready()||!g_actor||g_actor->HasInfo(recipe.latch)||!g_actor->HasInfo(recipe.prereq)||!lua_checkstack(vm,180)||lua_gethook(vm)||
       !pSettings||!g_ai_space||!ai().get_level_graph()||!ai().get_cross_table()||!Level().Server||
       !cop_resource("$game_scripts$","xr_effects.script",spawn_effects)||
       !cop_resource("$game_scripts$","sim_squad_scripted.script",relocate_squad_script)||
       !cop_resource("$game_scripts$","sim_board.script",cop::cover_inputs[2].pin)||
       !cop_resource("$game_scripts$","_g.script",cop::cover_inputs[5].pin)||
       !cop_resource("$game_scripts$","story_objects.script",cop::cover_inputs[6].pin)||
       !cop_resource("$game_scripts$","class_registrator.script",stock_base_alarm::factory)||
       !cop_resource("$game_config$","misc\\squad_descr_zaton.ltx",descr_zaton)||
       !managed_shelter_native::cop_cover_callback("xr_effects","teleport_squad","xr_effects.script",383,396)||
       !managed_shelter_native::cop_cover_callback(nullptr,"get_story_squad","_g.script",835,838)||
       !managed_shelter_native::cop_cover_callback(nullptr,"get_story_object_id","_g.script",806,808)||
       !managed_shelter_native::cop_cover_callback("story_objects","get_story_objects_registry","story_objects.script",80,85)||
       !managed_shelter_native::cop_cover_callback("sim_board","get_sim_board","sim_board.script",427,432))return false;
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    const auto id=stock_world_story_id(vm,recipe.squad);const auto host=campaign_native::HostAgentSource::bind(*g_actor);
    if(!id||!host||!pSettings->section_exist(recipe.squad)||!pSettings->section_exist(recipe.member)||
       !pSettings->line_exist(recipe.squad,"class")||pSettings->r_clsid(recipe.squad,"class")!=xray::make_clsid("ON_OFF_S")||
       !pSettings->line_exist(recipe.squad,"npc")||pSettings->line_exist(recipe.squad,"npc_random")||!pSettings->line_exist(recipe.squad,"faction")||
       !pSettings->line_exist(recipe.squad,"story_id"))return false;
    const auto* authored_member=pSettings->r_string(recipe.squad,"npc");const auto* faction=pSettings->r_string(recipe.squad,"faction");
    const auto* story=pSettings->r_string(recipe.squad,"story_id");
    if(!authored_member||std::strcmp(authored_member,recipe.member)||!faction||std::strcmp(faction,"stalker")||!story||std::strcmp(story,recipe.squad))return false;
    const auto* group=dynamic_cast<const CSE_ALifeOnlineOfflineGroup*>(host->sim.objects().object(*id,true));
    if(!group||group->ID!=*id||group->m_alife_simulator!=&host->sim||group->m_bOnline||!group->m_bALifeControl||!group->used_ai_locations()||
       group->m_tClassID!=xray::make_clsid("ON_OFF_S")||!group->s_name.c_str()||std::strcmp(group->s_name.c_str(),recipe.squad)||
       !host->graph.valid_vertex_id(group->m_tGraphID)||host->graph.vertex(group->m_tGraphID)->level_id()!=host->sim.graph().level().level_id()||
       host->sim.graph().level().object(*id,true)!=group||group->squad_members().size()!=1||Level().Objects.net_Find(*id))return false;
    const auto* server=host->host.ID_to_entity(*id);if(server&&server!=group)return false;
    if(group->m_story_id!=INVALID_STORY_ID&&host->sim.story_objects().object(group->m_story_id,true)!=group)return false;
    const auto& [member_id,member]=*group->squad_members().begin();
    if(!member||member_id==UINT16_MAX||member->ID!=member_id||member->m_group_id!=group->ID||member->m_alife_simulator!=&host->sim||
       !member->g_Alive()||member->m_bOnline||!member->m_bALifeControl||!dynamic_cast<const CSE_ALifeHumanStalker*>(member)||
       !campaign_native::HostAgentSource::census_entity(*member,AgentKind::stalker)||!member->s_name.c_str()||
       std::strcmp(member->s_name.c_str(),recipe.member)||host->sim.objects().object(member_id,true)!=member||Level().Objects.net_Find(member_id)||
       !host->graph.valid_vertex_id(member->m_tGraphID)||host->graph.vertex(member->m_tGraphID)->level_id()!=host->sim.graph().level().level_id())return false;
    const auto* server_member=host->host.ID_to_entity(member_id);if(server_member&&server_member!=member)return false;
    if(member->m_story_id!=INVALID_STORY_ID&&host->sim.story_objects().object(member->m_story_id,true)!=member)return false;
    // Real authored destination index 1. The native force_change_position
    // resolves this same level cell and cross-table graph node, not a peer
    // coordinate, and requires the actual offline graph registry membership.
    const auto* path=ai().patrol_paths().path(recipe.patrol,true);const auto* vertex=path?path->vertex(1):nullptr;
    if(!vertex)return false;const auto& point=vertex->data();const auto& level=ai().level_graph();const auto& cross=ai().cross_table();
    if(!_valid(point.position())||!level.valid_vertex_position(point.position())||!level.valid_vertex_id(point.level_vertex_id())||
       level.vertex_id(point.position())!=point.level_vertex_id()||!level.inside(point.level_vertex_id(),point.position())||
       point.level_vertex_id()>=cross.header().level_vertex_count()||!host->graph.valid_vertex_id(point.game_vertex_id())||
       cross.vertex(point.level_vertex_id()).game_vertex_id()!=point.game_vertex_id()||host->graph.vertex(point.game_vertex_id())->level_id()!=level.level_id())return false;
    const auto& graph=host->sim.graph().objects();const auto old=group->m_tGraphID;const auto next=point.game_vertex_id();
    if(old>=graph.size()||next>=graph.size())return false;
    const auto& actual=graph[old].objects().objects();const auto found=actual.find(group->ID);
    if(found==actual.end()||found->second!=group||(old!=next&&graph[next].objects().objects().find(group->ID)!=graph[next].objects().objects().end()))return false;
    // Borrow actual sim_board registration and exact Lua-derived stock
    // group wrapper; the original callback may not target unrelated squads.
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const auto globals=lua_gettop(vm);
    if(!raw(vm,globals,"sim_board"))return false;const auto module=lua_gettop(vm);
    if(!raw(vm,module,"get_sim_board"))return false;const auto getter=lua_gettop(vm);
    const auto* up=lua_getupvalue(vm,getter,1);if(!up||std::strcmp(up,"board")||lua_getupvalue(vm,getter,2))return false;
    const auto board=lua_gettop(vm);const auto board_fields=stock_instance(vm,board,module,"sim_board");
    if(!board_fields||!raw(vm,board_fields,"squads")||!lua_istable(vm,-1))return false;
    lua_rawgeti(vm,-1,*id);const auto squad_at=lua_gettop(vm);
    if(!raw(vm,globals,"sim_squad_scripted"))return false;const auto squad_module=lua_gettop(vm);
    const auto squad_fields=stock_instance(vm,squad_at,squad_module,"sim_squad_scripted");
    if(!squad_fields||!same_field(vm,squad_fields,"board",board)||!field(vm,squad_fields,"settings_id",recipe.squad)||
       !raw_nil(vm,squad_fields,"online")||!raw_nil(vm,squad_fields,"force_change_position"))return false;
    const auto* instance=get_instance(vm,squad_at);
    if(instance->get_instance(registered_class<CSE_ALifeOnlineOfflineGroup>::id).first!=group)return false;
    // The genuine inherited native force-change/member enumerator, not a
    // shadowed Lua method or an unrelated C binding in the derived wrapper.
    const auto native_method=[&](const char* key){
        if(!raw_nil(vm,squad_fields,key)||!lua_getmetatable(vm,squad_fields)||!raw(vm,lua_gettop(vm),key)||
           !lua_iscfunction(vm,-1)||!is_luabind_function(vm,-1))return false;
        const auto method=lua_gettop(vm);
        if(!raw(vm,globals,"cse_alife_online_offline_group")||lua_type(vm,-1)!=LUA_TUSERDATA||lua_objlen(vm,-1)!=sizeof(class_rep))return false;
        const auto* cls=static_cast<class_rep*>(lua_touserdata(vm,-1));
        if(!cls||cls->get_class_type()!=class_rep::cpp_class||!cls->name()||std::strcmp(cls->name(),"cse_alife_online_offline_group"))return false;
        cls->get_table(vm);return raw(vm,lua_gettop(vm),key)&&lua_rawequal(vm,method,-1)!=0;
    };
    if(!native_method("force_change_position")||!native_method("squad_members"))return false;

    string_path fixed{};if(!FS.update_path(fixed,"$game_scripts$","sim_squad_scripted.script",false))return false;
    const auto source=std::string("@")+fixed;
    if(!board_method(vm,squad_at,squad_fields,squad_module,"set_squad_position",source.c_str(),667,684)||
       !raw(vm,globals,"db")||!raw(vm,lua_gettop(vm),"offline_objects")||!lua_istable(vm,-1))return false;
    lua_rawgeti(vm,-1,member_id);
    if(!lua_istable(vm,-1)||lua_getmetatable(vm,-1))return false;
    // Stock script must never manufacture missing offline rows or execute
    // reset_animation on an online NPC under this proof. No actual native
    // change, flag grant, radio or timer is performed by OXRMP here.
    return owner_ready()&&!group->m_bOnline&&!member->m_bOnline&&host->sim.objects().object(*id,true)==group&&host->sim.objects().object(member_id,true)==member&&
        !Level().Objects.net_Find(member_id)&&!g_actor->HasInfo(recipe.latch)&&g_actor->HasInfo(recipe.prereq)&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan);
}
