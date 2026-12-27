// The only ordinary host inventory transfer source currently admitted is
// one pristine, generated, non-story stock medkit. Original actor0 remains
// the canonical owner until the genuine stock destroy/reject/net_Destroy.
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace {
CSE_ALifeCreatureActor* host_ruck_anchor(){
    if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel||!Level().Server||!g_actor||g_actor->ID()!=0||
       !g_actor->Local()||!g_actor->getReady()||g_actor->getDestroy()||!g_actor->g_Alive()||Level().CurrentEntity()!=g_actor||
       Level().Objects.net_Find(0)!=g_actor||!g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized())return nullptr;
    auto& host=*Level().Server;auto* local=host.GetServerClient();auto* actor=dynamic_cast<CSE_ALifeCreatureActor*>(host.ID_to_entity(0));
    const auto& sim=ai().alife();
    if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||local->ID.value()!=1||
       !actor||actor!=sim.graph().actor()||actor!=sim.objects().object(0,true)||actor->owner!=local||local->owner!=actor||
       !actor->m_bALifeControl||!actor->m_bOnline||!actor->g_Alive())return nullptr;
    return actor;
}
std::optional<pickup::HostRuck> host_ruck_roster(CSE_ALifeCreatureActor& actor,u16 selected,const void* selected_object,bool server_removed){
    if(!selected||selected==UINT16_MAX||!selected_object||host_ruck_anchor()!=&actor)return {};
    auto& inv=g_actor->inventory();auto& list=Level().Objects;const auto& sim=ai().alife();
    if(inv.m_all.size()>1025||actor.children.size()>1025||inv.GetOwner()!=static_cast<CInventoryOwner*>(g_actor))return {};
    pickup::HostRuck roster{g_actor,&actor,g_actor->spawn_time(),g_actor->get_money(),actor.m_dwMoney,{}};
    roster.remaining.reserve(inv.m_all.size());std::set<u16> ids;unsigned local_selected=0;
    for(auto* item:inv.m_all){
        if(!item)return {};auto& obj=item->object();const auto id=obj.ID();
        if(id==selected){if(++local_selected!=1||static_cast<const CGameObject*>(&obj)!=selected_object||
           list.net_Find(id)!=&obj||obj.H_Parent()!=g_actor||item->m_pInventory!=&inv)return {};continue;}
        if(!id||id==UINT16_MAX||!ids.insert(id).second||list.net_Find(id)!=&obj||obj.H_Parent()!=g_actor||
           !obj.getReady()||obj.getDestroy()||!obj.is_spawned()||item->m_pInventory!=&inv)return {};
        auto* entity=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
        if(!entity||entity!=sim.objects().object(id,true)||entity->ID!=id||entity->ID_Parent!=0||entity->owner!=actor.owner||
           !entity->m_bALifeControl||!entity->m_bOnline||std::count(actor.children.begin(),actor.children.end(),id)!=1)return {};
        const auto place=item->CurrPlace();const auto slot=item->CurrSlot();
        if(place==eItemPlaceRuck){if(std::count(inv.m_ruck.begin(),inv.m_ruck.end(),item)!=1||std::count(inv.m_belt.begin(),inv.m_belt.end(),item))return {};}
        else if(place==eItemPlaceBelt){if(std::count(inv.m_belt.begin(),inv.m_belt.end(),item)!=1||std::count(inv.m_ruck.begin(),inv.m_ruck.end(),item))return {};}
        else if(place==eItemPlaceSlot){if(slot>inv.LastSlot()||inv.ItemFromSlot(slot)!=item||std::count(inv.m_ruck.begin(),inv.m_ruck.end(),item)||std::count(inv.m_belt.begin(),inv.m_belt.end(),item))return {};}
        else return {};
        const auto condition=personal::condition_word(item->GetCondition()),native_condition=personal::condition_word(entity->m_fCondition);
        if(!condition||!native_condition)return {};
        roster.remaining.push_back({static_cast<const CGameObject*>(&obj),static_cast<const CSE_Abstract*>(entity),id,obj.spawn_time(),*condition,*native_condition,static_cast<std::uint8_t>(place),slot});
    }
    if(!server_removed&&local_selected!=1)return {};
    const auto expect=server_removed?0:1;
    if(std::count(actor.children.begin(),actor.children.end(),selected)!=expect||actor.children.size()!=ids.size()+expect)return {};
    for(const auto id:actor.children)if(id!=selected&&!ids.count(id))return {};
    // Independently check all native parent references. A hidden or duplicated
    // item absent from one of the source inventories invalidates the offer.
    std::set<u16> alife_children;unsigned alife_selected=0;
    const auto& all=sim.objects().objects();if(all.size()>UINT16_MAX)return {};
    for(const auto& row:all){const auto* e=row.second;if(!e||e->ID!=row.first)return {};
        if(e->ID_Parent!=0)continue;
        if(e->ID==selected){if(++alife_selected>1||server_removed||Level().Server->ID_to_entity(e->ID)!=e)return {};continue;}
        if(!ids.count(e->ID)||Level().Server->ID_to_entity(e->ID)!=e||!alife_children.insert(e->ID).second)return {};
    }
    if(alife_children!=ids||alife_selected!=expect)return {};
    std::set<u16> local_children;unsigned attached_selected=0;const auto n=list.o_count();if(n>8192)return {};
    for(u32 i=0;i<n;++i){const auto* obj=list.o_get_by_iterator(i);if(!obj)return {};
        if(obj->H_Parent()!=g_actor)continue;
        if(obj->ID()==selected){if(++attached_selected!=1||smart_cast<const CGameObject*>(obj)!=selected_object||list.net_Find(selected)!=obj)return {};continue;}
        if(!ids.count(obj->ID())||list.net_Find(obj->ID())!=obj||!local_children.insert(obj->ID()).second)return {};
    }
    if(local_children!=ids||(!server_removed&&attached_selected!=1))return {};
    std::sort(roster.remaining.begin(),roster.remaining.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    return pickup::valid_host_ruck(roster)?std::optional<pickup::HostRuck>{std::move(roster)}:std::nullopt;
}
CSE_ALifeItem* host_ruck_medkit(CInventoryItem& item,CSE_ALifeCreatureActor& actor){
    const auto candidate=handoff_item::inspect(item);const auto recipe=resident_inventory::NativeSupply::private_recipe(personal::Kind::medkit);
    if(!candidate||candidate->type!=handoff::Section::medkit||!recipe||candidate->remaining!=1||candidate->maximum!=1||
       item.GetCondition()!=1.f||!g_actor->OXRMP_EmptyItemDropCallback()||host_ruck_anchor()!=&actor)return nullptr;
    auto& obj=item.object();auto& inv=g_actor->inventory();const auto id=obj.ID();
    if(!obj.Local()||!obj.is_spawned()||obj.object_removed()||obj.getVisible()||obj.getEnabled()||obj.H_Parent()!=g_actor||
       item.m_pInventory!=&inv||item.CurrPlace()!=eItemPlaceRuck||std::count(inv.m_ruck.begin(),inv.m_ruck.end(),&item)!=1||
       std::count(inv.m_all.begin(),inv.m_all.end(),&item)!=1||item.GetDropManual()||g_actor->attached(&item)||
       pSettings->line_exist(recipe->section,"attach_angle_offset")||pSettings->line_exist(recipe->section,"attach_position_offset")||
       pSettings->line_exist(recipe->section,"attach_bone_name")||ordinary_metadata(obj,item)!=section_id(recipe->section)||
       obj.GetClassId()!=recipe->cls||Level().Objects.net_Find(id)!=&obj||state().stock_edges.pending(id))return nullptr;
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
    const bool cop=recipe->cls==resident_inventory::NativeSupply::cop_food;
    if(!e||((typeid(*e)!=typeid(CSE_ALifeItem))!=cop)||!server_custody(*e,*actor.owner,sim.objects().object(id,true),&actor,id,recipe->section,0)||
       !e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||
       e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||e->RespawnTime||!e->children.empty()||e->m_ini_string.size()||
       !e->client_data.empty()||!e->m_upgrades.empty()||e->m_fCondition!=1.f||e->m_tClassID!=recipe->cls||
       (e->m_ini_file&&(!cop||!e->m_ini_file->sections().empty()))||!e->name_replace()||!handoff::generated_name(recipe->section,e->name_replace(),id)||
       e->m_fMass!=item.Weight()||e->m_dwCost!=item.Cost()||sim.graph().level().object(id,true)||pSettings->line_exist(recipe->section,"story_id"))return nullptr;
    if(cop){if(typeid(obj)!=typeid(CFoodItem)||!cop_supply::ordinary(*e)||!cop_box::no_treasure(id))return nullptr;}
    else if(typeid(obj)!=typeid(CMedkit)||!resident_inventory::NativeSupply::config(personal::Kind::medkit))return nullptr;
    const auto& points=sim.graph().objects();
    return e->can_save()&&e->match_configuration()&&e->m_tGraphID<points.size()&&!points[e->m_tGraphID].objects().objects().count(id)?e:nullptr;
}
bool host_ruck_after_server(const pickup::Key& key){
    if(!key.host_ruck||!pickup_server_absent(key))return false;
    auto* actor=host_ruck_anchor();const auto& source=*key.host_ruck;
    if(!actor||source.object!=g_actor||source.entity!=actor||g_actor->spawn_time()!=source.spawned)return false;
    const auto current=host_ruck_roster(*actor,key.id,key.object,true);
    return current&&current->money==source.money&&current->server_money==source.server_money&&current->remaining==source.remaining;
}
}
bool host_ruck_transfer_source(CInventoryItem& item)noexcept{
    try{auto* anchor=host_ruck_anchor();return anchor&&host_ruck_medkit(item,*anchor)&&
        host_ruck_roster(*anchor,item.object().ID(),static_cast<const CGameObject*>(&item.object()),false).has_value();}catch(...){return false;}
}
std::optional<pickup::Key> begin_host_ruck_transfer(CInventoryItem& item,CActor& recipient,lifetime::Mark bag)noexcept{
    try{
        if(!sync_context()||!reconcile_stock()||!bag.alive()||pickup::journal().blocked()||managed_supply::world_drop::journal().blocked()||
           &recipient==g_actor||!recipient.g_Alive()||!g_actor||!psNET_direct_connect||!OnServer())return {};
        const auto& a=g_actor->Position();const auto& b=recipient.Position();
        for(const auto x:{a.x,a.y,a.z,b.x,b.y,b.z})if(!std::isfinite(x)||std::abs(x)>100000.f)return {};
        if(a.distance_to_sqr(b)>4.f)return {};
        auto* actor=host_ruck_anchor();auto* e=actor?host_ruck_medkit(item,*actor):nullptr;if(!e)return {};
        auto& obj=item.object();auto roster=host_ruck_roster(*actor,obj.ID(),static_cast<const CGameObject*>(&obj),false);if(!roster)return {};
        pickup::Key source{g_pGameLevel,Level().Server,&ai().alife().objects(),static_cast<const CGameObject*>(&obj),static_cast<const CSE_Abstract*>(e),
            obj.ID(),e->m_tGraphID,bag,0,personal::Kind::medkit};
        source.host_ruck=std::make_shared<const pickup::HostRuck>(std::move(*roster));
        const auto key=pickup::journal().begin_host_ruck(source,pickup::Clock::now());if(!key)return {};
        // Stock server first removes the exact actual CSE and its parent
        // child row; stock local reject/DropItem and net_Destroy follow.
        // Do not write host CInventory fields, generate a generic event or
        // copy the original scripted CSE into a protected guest inventory.
        obj.DestroyObject();
        if(!pickup::journal().server_returned(*key,host_ruck_after_server(*key),pickup::Clock::now()))return {};
        gone(key->id);state().next={};return key;
    }catch(...){pickup::journal().fail();return {};}
}
#else
bool host_ruck_transfer_source(CInventoryItem&)noexcept{return false;}
std::optional<pickup::Key> begin_host_ruck_transfer(CInventoryItem&,CActor&,lifetime::Mark)noexcept{return {};}
#endif
