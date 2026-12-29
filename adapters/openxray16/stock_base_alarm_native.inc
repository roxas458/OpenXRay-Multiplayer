// Included inside stock_story_zone::detail: reuse exact stock Lua bindings,
// zone identities and existing protected guest body/custody proofs.
struct BaseAlarmFrames {lua_Debug query{},control{},terrain{},binder{};};
inline std::optional<BaseAlarmFrames> base_alarm_frames(lua_State* vm){
    string_path control{},terrain{},binder{};
    if(!FS.update_path(control,"$game_scripts$","smart_terrain_control.script",false)||
       !FS.update_path(terrain,"$game_scripts$","smart_terrain.script",false)||
       !FS.update_path(binder,"$game_scripts$","bind_smart_terrain.script",false))return {};
    const std::string source=std::string("@")+control,terrain_source=std::string("@")+terrain,binder_source=std::string("@")+binder;
    BaseAlarmFrames out;unsigned n=0;
    for(int depth=0;depth<16;++depth){
        lua_Debug frame{};if(!lua_getstack(vm,depth,&frame))break;
        if(!lua_getinfo(vm,"Sl",&frame)||!frame.what||!frame.source)return {};
        if(!std::strcmp(frame.what,"C"))continue;
        switch(n++){
        case 0:if(source!=frame.source||(frame.currentline!=69&&frame.currentline!=78)||frame.linedefined!=59||frame.lastlinedefined!=79)return {};out.query=frame;break;
        case 1:if(source!=frame.source||frame.currentline!=51||frame.linedefined!=30||frame.lastlinedefined!=56)return {};out.control=frame;break;
        case 2:if(terrain_source!=frame.source||frame.currentline!=1060||frame.linedefined!=1003||frame.lastlinedefined!=1064)return {};out.terrain=frame;break;
        case 3:if(binder_source!=frame.source||frame.currentline!=69||frame.linedefined!=66||frame.lastlinedefined!=70)return {};out.binder=frame;return out;
        default:return {};
        }
    }
    return {};
}
inline bool base_alarm_ini(lua_State* vm,int at,const stock_base_alarm::Rule& rule){
    using namespace luabind::detail;
    if(lua_type(vm,at)!=LUA_TUSERDATA||lua_objlen(vm,at)!=sizeof(object_rep))return false;
    const auto* instance=get_instance(vm,at);const auto* cls=instance?instance->crep():nullptr;
    if(!cls||cls->get_class_type()!=class_rep::cpp_class||!cls->name()||std::strcmp(cls->name(),"ini_file"))return false;
    const auto* ini=static_cast<const CScriptIniFile*>(instance->get_instance(registered_class<CScriptIniFile>::id).first);
    string_path effective{};if(!ini||!ini->fname()||!FS.update_path(effective,"$game_config$",rule.config,false)||
       path_key(ini->fname())!=path_key(effective)||!ini->section_exist("smart_control")||ini->CInifile::line_count("smart_control")!=4)return false;
    std::string canonical;std::string_view previous;
    for(int i=0;i<4;++i){
        const char* key=nullptr;const char* value=nullptr;
        if(!ini->r_line("smart_control",i,&key,&value)||!key||!*key||!value||!*value||xr_strlen(key)>128||xr_strlen(value)>1024||previous.compare(key)>=0)return false;
        previous=key;canonical+=key;canonical.push_back('\0');canonical+=value;canonical.push_back('\0');
    }
    return original_surge_task::fingerprint(canonical)==rule.section;
}
struct BaseAlarmProof {
    const CSE_ALifeSmartZone* entity{};const CSmartZone* scene{};const void* control{};
    u16 id{};u32 spawn{};int classes{};
    bool same(const BaseAlarmProof& b)const noexcept{return entity==b.entity&&scene==b.scene&&control==b.control&&id==b.id&&spawn==b.spawn;}
};
inline std::optional<BaseAlarmProof> base_alarm_context(lua_State* vm,const stock_base_alarm::Rule& rule,
        const CScriptGameObject* script_zone,const CScriptGameObject* actor){
    using namespace luabind::detail;
    if(!lua_checkstack(vm,192)||lua_gethook(vm)||!g_ai_space||!ai().get_alife()||!ai().get_game_graph())return {};
    auto frames=base_alarm_frames(vm);if(!frames)return {};
    const auto control=local_at(vm,frames->query,"self"),control_again=local_at(vm,frames->control,"self");
    const auto zone_at=local_at(vm,frames->query,"zone"),smart_at=local_at(vm,frames->terrain,"self"),binder_at=local_at(vm,frames->binder,"self");
    if(!control||!control_again||!lua_rawequal(vm,control,control_again)||!zone_at||!wrapper(vm,zone_at,script_zone)||!smart_at||!binder_at)return {};
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const auto global=lua_gettop(vm);
    if(!raw(vm,global,"smart_terrain_control"))return {};const auto module=lua_gettop(vm);
    const auto control_fields=stock_instance(vm,control,module,"CBaseOnActorControl");
    if(!control_fields||!field(vm,control_fields,"noweap_zone",rule.zone)||!same_field(vm,control_fields,"smart",smart_at)||
       !raw(vm,control_fields,"status")||lua_type(vm,-1)!=LUA_TNUMBER||
       !(lua_tonumber(vm,-1)==0||lua_tonumber(vm,-1)==1||lua_tonumber(vm,-1)==2))return {};
    if(!raw(vm,global,"smart_terrain"))return {};const auto smart_module=lua_gettop(vm);
    const auto smart_fields=stock_instance(vm,smart_at,smart_module,"se_smart_terrain");
    if(!smart_fields||!same_field(vm,smart_fields,"base_on_actor_control",control)||!raw(vm,smart_fields,"ini")||!base_alarm_ini(vm,lua_gettop(vm),rule))return {};
    if(!raw(vm,global,"bind_smart_terrain"))return {};const auto binder_module=lua_gettop(vm);
    const auto binder_fields=stock_instance(vm,binder_at,binder_module,"smart_terrain_binder");
    if(!binder_fields||!same_field(vm,binder_fields,"se_smart_terrain",smart_at))return {};
    // Recover the exact registered stock Lua-derived CSE. Never dereference
    // a stale wrapper before matching its address to the real simulator map.
    const auto* instance=get_instance(vm,smart_at);
    const auto* smart=static_cast<const CSE_ALifeSmartZone*>(instance->get_instance(registered_class<CSE_ALifeSmartZone>::id).first);
    const auto& sim=ai().alife();const auto& objects=sim.objects().objects();
    if(!smart||objects.size()>65534)return {};
    unsigned matches=0;
    for(const auto& [id,row]:objects){if(!row||row->ID!=id)return {};if(row==smart)++matches;}
    const auto* local=Level().Server->GetServerClient();
    if(matches!=1||!local||!local->flags.bLocal||!local->flags.bConnected||Level().Server->ID_to_client(local->ID)!=local||smart->owner!=local||smart->ID==UINT16_MAX||!smart->name_replace()||std::strcmp(smart->name_replace(),rule.smart)||
       !smart->m_bALifeControl||!smart->m_bOnline||sim.objects().object(smart->ID,true)!=smart||
       Level().Server->ID_to_entity(smart->ID)!=smart||!ai().game_graph().valid_vertex_id(smart->m_tGraphID)||
       ai().game_graph().vertex(smart->m_tGraphID)->level_id()!=sim.graph().level().level_id())return {};
    auto* body=dynamic_cast<CSmartZone*>(Level().Objects.net_Find(smart->ID));
    if(!body||typeid(*body)!=typeid(CSmartZone)||!body->getReady()||body->getDestroy()||!body->Local()||body->H_Parent()||
       !body->cName().c_str()||std::strcmp(body->cName().c_str(),rule.smart)||!body->cNameSect().c_str()||
       !smart->s_name.c_str()||std::strcmp(body->cNameSect().c_str(),smart->s_name.c_str())||
       body->GetClassId()!=smart->m_tClassID||!raw(vm,binder_fields,"object")||!body->OXRMP_ExistingLuaGameObject()||
       !wrapper(vm,lua_gettop(vm),body->OXRMP_ExistingLuaGameObject()))return {};
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT)
    if(body->GetClassId()!=xray::make_clsid("SMRTTRRN")||!g_object_factory||!pSettings||!pSettings->section_exist(body->cNameSect().c_str())||
       !pSettings->line_exist(body->cNameSect().c_str(),"class")||pSettings->r_clsid(body->cNameSect().c_str(),"class")!=body->GetClassId()||
       !g_object_factory->OXRMP_MatchesScriptPair(body->GetClassId(),"ce_smart_zone","smart_terrain.se_smart_terrain","smart_terrain"))return {};
#else
    return {};
#endif
    // Actual stock db and current named no-weapon zone, not a zone passed by
    // another script. Verify original weapon predicate's captured class set,
    // without calling either its get_clsid helper or any guest Lua wrapper.
    if(!raw(vm,global,"db"))return {};const auto db=lua_gettop(vm);
    if(!raw(vm,db,"actor")||!wrapper(vm,lua_gettop(vm),actor)||!raw(vm,db,"zone_by_name")||!raw(vm,lua_gettop(vm),rule.zone)||
       !wrapper(vm,lua_gettop(vm),script_zone)||
       !managed_shelter_native::cop_cover_callback(nullptr,"isWeapon","_g.script",419,422)||
       !managed_shelter_native::cop_cover_callback(nullptr,"get_clsid","_g.script",299,302)||
       !raw(vm,global,"isWeapon"))return {};
    const auto fn=lua_gettop(vm);const auto* up=lua_getupvalue(vm,fn,1);if(!up||std::strcmp(up,"weapon_classes"))return {};
    const auto classes=lua_gettop(vm);if(!plain(vm,classes,21)||lua_getupvalue(vm,fn,2))return {};
    return BaseAlarmProof{smart,body,lua_topointer(vm,control),smart->ID,body->spawn_time(),classes};
}
inline bool base_alarm_party(CSpaceRestrictor& zone,const CScriptGameObject* script_zone,const CScriptGameObject* actor){
    if(!zone.cName().c_str()||!Level().name().c_str())return false;
    const stock_base_alarm::Rule* rule=nullptr;
    for(const auto& r:stock_base_alarm::rules)if(std::string_view(zone.cName().c_str())==r.zone&&std::string_view(Level().name().c_str())==r.level)rule=&r;
    if(!rule||!owner_ready()||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!physics_world()||
       !stock_task_party::detail::zone_current(zone,stock_task_party::Rule{"",rule->level,rule->zone}))return false;
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    const auto proof=base_alarm_context(vm,*rule,script_zone,actor);if(!proof)return false;
    if(!stock_base_alarm::dependencies_current(original_surge_task::cop_resource)||
       !original_surge_task::cop_resource("$game_config$",rule->config,rule->pin))return false;
    const auto epoch=native::connection_epoch();const auto world=native::ground_generation();const auto step=physics_world()->StepsNum();
    const auto story=g_actor;const auto level=g_pGameLevel;const auto zone_id=zone.ID();const auto born=zone.spawn_time();const auto host_pos=story->Position();
    if(!epoch||!world||!step||!_valid(host_pos))return false;
    const auto still=[&]{return owner_ready()&&g_actor==story&&g_pGameLevel==level&&native::connection_epoch()==epoch&&native::ground_generation()==world&&
        Level().Objects.net_Find(zone_id)==&zone&&zone.spawn_time()==born&&zone.OXRMP_ExistingLuaGameObject()==script_zone&&
        Level().Objects.net_Find(proof->id)==proof->scene&&proof->scene->spawn_time()==proof->spawn&&Level().Server->ID_to_entity(proof->id)==proof->entity&&
        managed_sleep_zone::detail::same_position(story->Position(),host_pos)&&physics_world()&&physics_world()->StepsNum()==step;};
    unsigned visited=0;bool any=false,malformed=false;
    const auto inspect=[&](const CActor& guest,const CSE_ALifeCreatureActor& cse,const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
        if(!still()||++visited>bootstrap::max_managed_guests||!lease.alive()||lease.session()!=epoch||lease.world()!=world||
           !native_guest_actor::valid(pose)||pose.world!=world||guest.ID()!=pose.id||cse.ID!=pose.id||&guest==story||guest.spatial.node_ptr||
           guest.getDestroy()||!guest.g_Alive()||!cse.g_Alive()||!solved.step||solved.step!=step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||
           !managed_sleep_zone::detail::same_solved_position(guest.Position(),pose)){malformed=true;return;}
        if(!managed_sleep_zone::detail::inside(zone,guest.Position()))return;
        const auto* item=guest.inventory().ActiveItem();if(!item)return;
        // Only actual current committed native active-slot carriers have the
        // private exact item/CSE/owner-chain readback. A selection request,
        // personal profile item, empty slot or unsupported gear is no proof.
        const auto* weapon=dynamic_cast<const managed_supply::LocalPM*>(item);
        if(!weapon||!managed_weapon_visual::private_pm(guest,pose,*item)||!g_object_factory)return;
        const auto script_id=g_object_factory->script_clsid(weapon->stock_weapon().CLS_ID);if(script_id<0)return;
        lua_rawgeti(vm,proof->classes,script_id);
        const bool armed=lua_isboolean(vm,-1)&&lua_toboolean(vm,-1);lua_pop(vm,1);
        any=any||armed;
    };
    bool complete=false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
    if(native_guest_host_runtime::remote_manual_load_required()){
        if(!native_guest_host_runtime::runtime().idle())return false;
        complete=native_guest_host_runtime::remote_pending::native_owner().visit_zone_party(
            [&](native_guest::Registry&,const CActor& guest,const CSE_ALifeCreatureActor& cse,const observer_control::Lease& lease,
            const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){inspect(guest,cse,lease,pose,solved,true);});
    }else
#endif
    complete=native_guest_host_runtime::visit_managed_sensory_party(inspect);
    if(!complete||malformed||!visited||!any||!still()||physics_world()->StepsNum()!=step)return false;
    lua_settop(vm,restore.top);
    const auto confirmed=base_alarm_context(vm,*rule,script_zone,actor);
    // Only the original update() may set NORMAL/DANGER. The original host
    // current_smart_id, ALARM expiry, sounds, goodwill and attacks remain
    // exactly stock. This fallback merely observes another armed member.
    return confirmed&&confirmed->same(*proof)&&still()&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan);
}
