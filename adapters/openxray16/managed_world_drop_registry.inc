// Included only inside the matched native Registry, CONTACT fixture.
// No raw stock packets, no direct local net_Spawn and no script-based
// unregister rollback. The ordinary stock A-Life switch creates the online
// local representation AFTER this complete native custody handoff.
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
struct WorldDropSite{
    Fvector point;u32 node;GameGraph::_GRAPH_ID game;float distance;
};
// A pick up operates on an already-online stock object, whereas a drop
// must establish a new offline ALife placement that the stock switch
// manager can actually activate. Both start from the exact solved native
// guest body, but the latter additionally needs a real graph vertex.
struct WorldInteractionOrigin{Fvector point;Fvector canonical_host;};
std::optional<WorldInteractionOrigin> managed_interaction_origin(Row& r)const{
    if(!r.managed||!r.managed->solved||!r.participant||!r.participant->actor_||!g_actor||!g_actor->g_Alive()||
       !g_pGameLevel||&Level()!=scope_.scene||Level().Server!=&server_||!g_ai_space||!g_ai_space->get_alife())return {};
    const auto& solved=*r.managed->solved;
    if(!solved.grounded||!solved.support_contact||solved.jumping||solved.at_wall||solved.step!=solved.body_step)return {};
    const auto point=r.participant->actor_->Position();const auto& host=g_actor->Position();
    for(float f:{point.x,point.y,point.z,host.x,host.y,host.z})if(!std::isfinite(f)||std::abs(f)>100000.f)return {};
    Fvector from_wire;from_wire.set(solved.body.position[0]*.01f,solved.body.position[1]*.01f,solved.body.position[2]*.01f);
    const auto& sim=ai().alife();auto* const raw=server_.GetServerClient();
    auto* const local=raw?server_.ID_to_client(raw->ID):nullptr;
    if(!sim.initialized()||!local||static_cast<IClient*>(local)!=raw||!local->flags.bLocal||!local->flags.bConnected||
       !sim.graph().actor()||local->owner!=sim.graph().actor()||server_.ID_to_entity(g_actor->ID())!=local->owner||
       g_actor->ID()!=0)return {};
    const auto& story_foot=sim.graph().actor()->o_Position;
    for(float f:{story_foot.x,story_foot.y,story_foot.z})if(!std::isfinite(f)||std::abs(f)>100000.f)return {};
    if(story_foot.distance_to_sqr(host)>1.f||point.distance_to_sqr(from_wire)>.0004f||
       !Level().ObjectSpace.GetBoundingVolume().contains(point))return {};
    return WorldInteractionOrigin{point,story_foot};
}
bool managed_pickup_origin(Row& r)const{
    // Ground/container begin independently reborrows the actual public
    // stock object, scene/CSE/ALife membership, accepted eye and two-metre
    // reach, ray obstruction and exact bag. No remote ID or new graph
    // location is requested. Host proximity is not a permission rule.
    return managed_interaction_origin(r).has_value();
}
std::optional<WorldDropSite> managed_drop_site(Row& r)const{
    const auto origin=managed_interaction_origin(r);
    if(!origin||!g_ai_space->get_level_graph()||!g_ai_space->get_game_graph()||!g_ai_space->get_cross_table())return {};
    const auto& point=origin->point;const auto& sim=ai().alife();
    const auto& graph=ai().level_graph();const auto& cross=ai().cross_table();const auto& game=ai().game_graph();
    // Pinned stock CSE_ALifeDynamicObject::try_switch_online gates its
    // real switch on canonical actor distance. Leave one metre of margin
    // and keep the exact local graph placement; no synthetic world object.
    if(!std::isfinite(sim.online_distance())||point.distance_to(origin->canonical_host)+1.f>=sim.online_distance()||
       !graph.valid_vertex_position(point))return {};
    const auto node=graph.vertex_id(point);if(!graph.valid_vertex_id(node)||node>=cross.header().level_vertex_count()||!graph.inside(node,point))return {};
    const auto& link=cross.vertex(node);const auto g=link.game_vertex_id();const float distance=link.distance();
    if(!game.valid_vertex_id(g)||game.vertex(g)->level_id()!=graph.level_id()||sim.graph().level().level_id()!=graph.level_id()||
       !std::isfinite(distance)||distance<0.f)return {};
    return WorldDropSite{point,node,g,distance};
}
std::optional<managed_supply::world_drop::Key> promote_drop(Row& r,const WorldDropSite& site,CSE_ALifeItem& e,
        const Gate::ChildTicket& ticket,const lifetime::Mark& birth,const lifetime::Mark& bag,u32 flags){
    namespace wd=managed_supply::world_drop;
    const auto* section=e.s_name.c_str();if(!section)return {};
    const auto kind=std::strcmp(section,"medkit")==0?personal::Kind::medkit:
        std::strcmp(section,"bandage")==0?personal::Kind::bandage:
        std::strcmp(section,"antirad")==0?personal::Kind::antirad:
        std::strcmp(section,"bread")==0?personal::Kind::bread:
        std::strcmp(section,"kolbasa")==0?personal::Kind::sausage:
        std::strcmp(section,"conserva")==0?personal::Kind::tin:
        std::strcmp(section,managed_supply::jacket_recipe::section)==0?personal::Kind::jacket:
        std::strcmp(section,managed_supply::echo_recipe::section)==0?personal::Kind::echo:personal::Kind{};
    const auto* recipe=resident_inventory::recipe(kind);const bool jacket=kind==personal::Kind::jacket,echo=kind==personal::Kind::echo;
    if(!wd::promotion_supported(kind)||(jacket?e.m_tClassID!=CLSID_EQUIPMENT_STALKER:echo?e.m_tClassID!=CLSID_DETECTOR_SIMPLE:(!recipe||e.m_tClassID!=recipe->cls)))return {};
    if(!owned_supply(r,e,ticket,birth)||!bag.alive()||!r.managed||!r.managed->ruck||
       e.ID_Parent!=UINT16_MAX||e.owner!=r.client||e.m_bALifeControl||e.m_bOnline||e.m_bDirectControl||e.m_alife_simulator||
       e.m_physics_disabled||e.m_u8NumItems||e.ID_Phantom!=UINT16_MAX||e.RespawnTime||e.m_story_id!=INVALID_STORY_ID||e.m_spawn_story_id!=INVALID_SPAWN_STORY_ID||
       e.m_tSpawnID!=ALife::_SPAWN_ID(-1)||!e.children.empty()||!e.client_data.empty()||e.m_ini_file||e.m_ini_string.size()||
       e.m_fCondition!=1.f||!e.m_upgrades.empty()||
       e.s_flags.get()||!(flags&CSE_ALifeObject::flUsedAI_Locations)||!(flags&CSE_ALifeObject::flCanSave)||
       !(flags&CSE_ALifeObject::flSwitchOnline))return {};
    if(jacket){
        // Exact stock CSE_ALifeItemCustomOutfit inherits the ordinary item
        // ALife registration/on_register lifecycle, no custom script hooks.
        const auto config=managed_supply::jacket_native::config();
        if(!config||!managed_supply::jacket_native::native_entity(e,*config)||!managed_supply::jacket_native::mesh_exists(*config))return {};
    }else if(echo){
        // Direct CSE_ALifeItemDetector also inherits the ordinary native
        // registration lifecycle, with no custom on_register or story hook.
        const auto config=managed_supply::echo_native::config();
        if(!config||!managed_supply::echo_native::native_entity(e,*config)||!managed_supply::echo_native::mesh_exists(*config)||!managed_supply::echo_native::world_loader_ready())return {};
    }else if(std::strcmp(section,recipe->section)||typeid(e)!=typeid(CSE_ALifeItem)||!resident_inventory::NativeSupply::config(kind))return {};
    if(e.can_save()||!e.match_configuration())return {};
    if(!g_ai_space||!g_ai_space->get_alife()||!g_pGameLevel||Level().Server!=&server_||!pSettings||
       FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$")||!pSettings->line_exist(section,"visual"))return {};
    const auto name=normalize_model(e.get_visual()?e.get_visual():""),configured=normalize_model(pSettings->r_string(section,"visual"));
    string_path file;if(name.empty()||name!=configured||!FS.exist(file,"$game_meshes$",(name+".ogf").c_str()))return {};
    auto& sim=const_cast<CALifeSimulator&>(ai().alife());if(!sim.initialized())return {};auto& graph=sim.graph();
    auto& registry=const_cast<CALifeObjectRegistry&>(static_cast<const CALifeSimulator&>(sim).objects());
    const auto id=e.ID;auto& level=graph.level();const auto& points=graph.objects();
    if(!sim.initialized()||&sim.server()!=static_cast<IPureServer*>(&server_)||!graph.actor()||
       site.game>=points.size()||registry.object(id,true)||level.object(id,true)||Level().Objects.net_Find(id)||
       !((jacket||echo)?ground_native::ready_promoted(id,kind):ground_native::ready_promoted(id)))return {};
    const auto& offline=points[site.game].objects().objects();
    if(offline.find(id)!=offline.end())return {};
    // The existing stock ID generator reservation remains intact. A node
    // handle can restore exactly this server map row without reallocating.
    const wd::Key key{&registry,static_cast<const CSE_Abstract*>(&e),id,birth,bag,{
        static_cast<std::int32_t>(std::lround(site.point.x*100.f)),static_cast<std::int32_t>(std::lround(site.point.y*100.f)),
        static_cast<std::int32_t>(std::lround(site.point.z*100.f))},kind};
    const auto prior_flags=e.m_flags.get();const auto prior_position=e.o_Position,prior_angle=e.o_Angle,prior_ph=e.State.position;
    const auto prior_node=e.m_tNodeID;const auto prior_game=e.m_tGraphID;const float prior_distance=e.m_fDistance;
    auto* const prior_owner=e.owner;const auto prior_rp=e.s_RP;
    // Keep an ordinary generated replacement name. A refused attempt can
    // retain only that harmless same-ID naming metadata on the private CSE.
    const auto suffix=std::to_string(id);const auto generated=std::string(section)+
        std::string(suffix.size()<4?4-suffix.size():0,'0')+suffix;
    e.set_name_replace(generated.c_str());
    if(!wd::journal().begin(key,wd::Clock::now()))return {};
    auto original=server_.entities.extract(id);
    if(original.empty()||original.mapped()!=&e){
        if(!original.empty()&&!server_.entities.insert(std::move(original)).inserted)std::terminate();
        if(!wd::journal().cancel(key))std::terminate();return {};
    }
    auto rollback=[&](){
        // CSE_ALifeItem with no parent/story/group/schedule is exactly the
        // small stock set below. No global on_unregister or stock destroy,
        // which would invoke arbitrary Lua and/or free the reserved ID.
        auto* live=level.object(id,true);
        if(live){if(live!=&e)std::terminate();level.remove(&e);}
        const auto row=offline.find(id);
        if(row!=offline.end()){if(row->second!=&e)std::terminate();graph.remove(&e,site.game,false);}
        auto* registered=registry.object(id,true);
        if(registered){if(registered!=&e)std::terminate();registry.remove(id);}
        e.m_alife_simulator=nullptr;e.m_bALifeControl=false;e.m_bDirectControl=false;e.m_bOnline=false;
        e.m_flags.assign(prior_flags);e.o_Position=prior_position;e.o_Angle=prior_angle;e.State.position=prior_ph;
        e.m_tNodeID=prior_node;e.m_tGraphID=prior_game;e.m_fDistance=prior_distance;e.s_RP=prior_rp;e.owner=prior_owner;
        if(!server_.entities.insert(std::move(original)).inserted||!wd::journal().cancel(key))std::terminate();
        return std::optional<wd::Key>{};
    };
    e.owner=nullptr;e.m_bALifeControl=true;e.m_bDirectControl=true;e.m_flags.assign(flags);
    e.o_Position=site.point;e.o_Angle.set(0,0,0);e.State.position=site.point;
    e.m_tNodeID=site.node;e.m_tGraphID=site.game;e.m_fDistance=site.distance;e.s_RP=0xFE;
    if(!e.can_save()||!e.can_switch_online()||!e.used_ai_locations())return rollback();
    // Calls actual native registry insertion for this exact unparented
    // exact direct CSE_ALifeItem, CSE_ALifeItemCustomOutfit or CSE_ALifeItemDetector.
    // These types have no scheduled/group/story registration
    // or custom spawn callback. A-Life owns the item only after this check.
    try{sim.register_object(&e,true);}catch(...){return rollback();}
    const auto row=offline.find(id);
    if(registry.object(id,true)!=&e||row==offline.end()||row->second!=&e||level.object(id,true)!=&e||
       e.ID!=id||e.owner||e.ID_Parent!=UINT16_MAX||e.m_alife_simulator!=&sim||e.m_bOnline||
       e.redundant()||!e.can_save()||server_.ID_to_entity(id)||Level().Objects.net_Find(id))return rollback();
    // The Gate stops protecting this ID ONLY after all stock registries have
    // accepted the exact existing object; no FreeID/entity_Destroy here.
    if(!gate_->untrack_child(lifecycle_life_.mark(),ticket))return rollback();
    if(!wd::journal().adopted(key))std::terminate();
    return key;
}
#endif
