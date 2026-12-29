// Only actual dead ordinary canonical CAI_Stalker inventory; no living
// trade/NPC action, actor0 credit, arbitrary story body or copied corpse.
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace {
// Replicate the original ActorInput use gate for a corpse. The menu
// checks local deadbody_closed_status and the genuine death timestamp;
// the server's own stock trader status must agree that it is open.
// Unsigned half-range subtraction handles the millisecond timer wrap,
// rejecting future timestamps rather than treating them as ancient deaths.
bool corpse_stock_search_ready(CAI_Stalker& npc,const CSE_ALifeHumanStalker& native){
    if(npc.g_Alive()||native.g_Alive()||npc.deadbody_closed_status()||native.m_deadbody_closed||!npc.AlreadyDie())return false;
    const u32 age=Device.dwTimeGlobal-npc.GetLevelDeathTime();
    return age>3000u&&age<0x80000000u;
}
// The stock menu assigns its partner/mode before ShowDialog. Only admit
// a new guest extraction if that corpse is not reserved by actor0; do not
// turn a UI reset into evidence about an already removed physical object.
bool corpse_ruck_write_available(CAI_Stalker& npc,const CSE_ALifeHumanStalker& native){
    if(!corpse_stock_search_ready(npc,native))return false;
    auto* menu=current_stock_ruck_menu();
    return menu&&(menu->GetMenuMode()!=mmDeadBodySearch||menu->GetPartner()!=static_cast<CInventoryOwner*>(&npc))&&
        !stock_quest_pickup::corpse_locked(&npc);
}
// Shared quest pickup may use the same physical corpse identity proof,
// but a different, source-qualified caller separately proves the task and
// story/registry association. Ordinary private loot keeps its original
// strict story exclusions.
CSE_ALifeHumanStalker* corpse_ruck_anchor(CAI_Stalker& npc,bool shared_quest=false){
    if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel||!Level().Server||!g_actor||
       typeid(npc)!=typeid(CAI_Stalker)||!npc.ID()||npc.ID()==UINT16_MAX||npc.g_Alive()||!npc.Local()||!npc.is_spawned()||
       !npc.getReady()||npc.getDestroy()||npc.object_removed()||npc.H_Parent()||!npc.Visual()||!npc.Visual()->dcast_PKinematics()||!npc.character_physics_support()||!npc.GetCForm()||
       (!shared_quest&&npc.story_id()!=INVALID_STORY_ID)||npc.IsTalking()||npc.IsTrading()||!npc.OXRMP_NoBoundCallback(GameObject::eOnItemDrop)||
       Level().Objects.net_Find(npc.ID())!=&npc||!g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized()||!ai().get_game_graph())return nullptr;
    auto& host=*Level().Server;auto* local=host.GetServerClient();auto* actor=dynamic_cast<CSE_ALifeHumanStalker*>(host.ID_to_entity(npc.ID()));
    const auto& sim=ai().alife();
    if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||local->ID.value()!=1||
       !actor||actor->g_Alive()||actor->m_alife_simulator!=&sim||!actor->m_bALifeControl||!actor->m_bOnline||
       (!shared_quest&&(actor->m_story_id!=INVALID_STORY_ID||actor->m_spawn_story_id!=INVALID_SPAWN_STORY_ID))||
       !campaign_native::host_world_row(actor,local,sim.objects().object(npc.ID(),true),ai().game_graph(),npc.ID(),npc.cNameSect().c_str(),npc.story_id(),Level().name().c_str())||
       sim.graph().level().object(npc.ID(),true)!=actor||
       (shared_quest?!cop_box::no_treasure(npc.ID()):!cop_box::no_story_or_treasure(npc.ID())))return nullptr;
    return actor;
}
std::optional<pickup::HostRuck> corpse_ruck_roster(CAI_Stalker& npc,CSE_ALifeHumanStalker& actor,u16 selected,const void* selected_object,bool server_removed,bool shared_quest=false){
    const bool full=!selected&&!selected_object&&server_removed;
    if((!full&&(!selected||selected==UINT16_MAX||!selected_object))||corpse_ruck_anchor(npc,shared_quest)!=&actor)return {};
    auto& inv=npc.inventory();auto& list=Level().Objects;const auto& sim=ai().alife();
    if(inv.m_all.size()>1025||actor.children.size()>1025||!exact_stock_ruck_places(inv)||inv.GetOwner()!=static_cast<CInventoryOwner*>(&npc))return {};
    pickup::HostRuck roster{static_cast<const CGameObject*>(&npc),static_cast<const CSE_Abstract*>(&actor),npc.spawn_time(),npc.get_money(),actor.m_dwMoney,{},actor.ID,actor.m_tGraphID};
    const std::set<u16> parent_ids(actor.children.begin(),actor.children.end());
    if(parent_ids.size()!=actor.children.size())return {};
    roster.remaining.reserve(inv.m_all.size());std::set<u16> ids;unsigned local_selected=0;
    for(auto* item:inv.m_all){
        if(!item)return {};auto& obj=item->object();const auto id=obj.ID();
        if(id==selected){if(++local_selected!=1||static_cast<const CGameObject*>(&obj)!=selected_object||
           list.net_Find(id)!=&obj||obj.H_Parent()!=&npc||item->m_pInventory!=&inv)return {};continue;}
        if(!id||id==UINT16_MAX||!ids.insert(id).second||list.net_Find(id)!=&obj||obj.H_Parent()!=&npc||
           !obj.getReady()||obj.getDestroy()||!obj.is_spawned()||item->m_pInventory!=&inv)return {};
        auto* entity=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
        if(!entity||entity!=sim.objects().object(id,true)||entity->ID!=id||entity->ID_Parent!=actor.ID||entity->owner!=actor.owner||
           !entity->m_bALifeControl||!entity->m_bOnline||!parent_ids.count(id))return {};
        const auto place=item->CurrPlace();const auto slot=item->CurrSlot();
        const auto condition=personal::condition_word(item->GetCondition()),native_condition=personal::condition_word(entity->m_fCondition);
        if(!condition||!native_condition)return {};
        pickup::HostChild retained{static_cast<const CGameObject*>(&obj),static_cast<const CSE_Abstract*>(entity),id,obj.spawn_time(),*condition,*native_condition,static_cast<std::uint8_t>(place),slot};
        if(!retain_loot_stock_counts(retained,obj,*entity))return {};
        roster.remaining.push_back(std::move(retained));
    }
    if(!server_removed&&local_selected!=1)return {};
    const auto expect=server_removed?0:1;
    if(parent_ids.count(selected)!=static_cast<std::size_t>(expect)||parent_ids.size()!=ids.size()+expect)return {};
    for(const auto id:actor.children)if(id!=selected&&!ids.count(id))return {};
    // Independently check all native parent references. A hidden or duplicated
    // item absent from one of the source inventories invalidates the offer.
    std::set<u16> alife_children;unsigned alife_selected=0;
    const auto& all=sim.objects().objects();if(all.size()>UINT16_MAX)return {};
    for(const auto& row:all){const auto* e=row.second;if(!e||e->ID!=row.first)return {};
        if(e->ID_Parent!=actor.ID)continue;
        if(e->ID==selected){if(++alife_selected>1||server_removed||Level().Server->ID_to_entity(e->ID)!=e)return {};continue;}
        if(!ids.count(e->ID)||Level().Server->ID_to_entity(e->ID)!=e||!alife_children.insert(e->ID).second)return {};
    }
    if(alife_children!=ids||alife_selected!=expect)return {};
    std::set<u16> local_children;unsigned attached_selected=0;const auto n=list.o_count();if(n>8192)return {};
    for(u32 i=0;i<n;++i){const auto* obj=list.o_get_by_iterator(i);if(!obj)return {};
        if(obj->H_Parent()!=&npc)continue;
        if(obj->ID()==selected){if(++attached_selected!=1||smart_cast<const CGameObject*>(obj)!=selected_object||list.net_Find(selected)!=obj)return {};continue;}
        if(!ids.count(obj->ID())||list.net_Find(obj->ID())!=obj||!local_children.insert(obj->ID()).second)return {};
    }
    if(local_children!=ids||(!server_removed&&attached_selected!=1))return {};
    std::sort(roster.remaining.begin(),roster.remaining.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    return pickup::valid_host_ruck(roster)?std::optional<pickup::HostRuck>{std::move(roster)}:std::nullopt;
}
// The actual original dead-body menu calls AddAvailableItems with
// for_trade=false and bOverride=false. It includes a useful belt and
// nonpersistent slots, not just m_ruck. Do not execute live trader Lua
// policy, open the host menu, or mutate the source inventory to list it.
// A selected passive native child may be removed from those other original
// placements only if it cannot affect a currently selected/queued slot.
bool corpse_passive_loot_place(const CInventory& inv,const CInventoryItem& item){
    if(item.m_pInventory!=&inv||std::count(inv.m_all.begin(),inv.m_all.end(),&item)!=1)return false;
    switch(item.CurrPlace()){
    case eItemPlaceRuck:
        return std::count(inv.m_ruck.begin(),inv.m_ruck.end(),&item)==1;
    case eItemPlaceBelt:
        return inv.IsBeltUseful()&&std::count(inv.m_belt.begin(),inv.m_belt.end(),&item)==1;
    case eItemPlaceSlot:{
        const auto slot=item.CurrSlot();
        return inv.IsSlotsUseful()&&slot>=inv.FirstSlot()&&slot<=inv.LastSlot()&&!inv.SlotIsPersistent(slot)&&
            inv.ItemFromSlot(slot)==&item&&slot!=inv.GetActiveSlot()&&slot!=inv.GetNextActiveSlot()&&slot!=inv.GetPrevActiveSlot();
    }
    default:return false;
    }
}
std::optional<TIItemContainer> corpse_stock_available(CAI_Stalker& npc){
    if(npc.g_Alive())return {};
    const auto& inv=npc.inventory();
    if(!exact_stock_ruck_places(inv))return {};
    TIItemContainer items;
    // The pinned stock AddAvailableItems only invokes the Lua override
    // when its third parameter is true. Dead stock inventory uses false.
    inv.AddAvailableItems(items,false,false);
    if(items.size()>inv.m_all.size())return {};
    std::set<const CInventoryItem*> seen;
    for(const auto* item:items)if(!item||!seen.insert(item).second||
        std::count(inv.m_all.begin(),inv.m_all.end(),item)!=1)return {};
    return items;
}
CSE_ALifeItem* corpse_ruck_supply(CAI_Stalker& npc,CInventoryItem& item,CSE_ALifeHumanStalker& actor,personal::Kind kind){
    const auto recipe=resident_inventory::NativeSupply::private_recipe(kind);auto* eat=item.cast_eatable_item();
    if(!managed_supply::world_drop::supported(kind)||!recipe||!eat||eat->GetRemainingUses()!=1||eat->GetMaxUses()!=1||
       !item.CanTake()||!item.CanTrade()||item.GetCondition()!=1.f||!npc.OXRMP_NoBoundCallback(GameObject::eOnItemDrop)||npc.g_Alive()||actor.g_Alive()||npc.ID()!=actor.ID)return nullptr;
    auto& obj=item.object();auto& inv=npc.inventory();const auto id=obj.ID();
    if(!obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||obj.getVisible()||obj.getEnabled()||obj.H_Parent()!=&npc||
       !obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),recipe->section)||
       !corpse_passive_loot_place(inv,item)||item.GetDropManual()||npc.attached(&item)||
       ordinary_metadata(obj,item)!=section_id(recipe->section)||
       obj.GetClassId()!=recipe->cls||Level().Objects.net_Find(id)!=&obj||state().stock_edges.pending(id))return nullptr;
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
    const bool cop=recipe->cls==resident_inventory::NativeSupply::cop_food;
    if(!e||((typeid(*e)!=typeid(CSE_ALifeItem))!=cop)||!server_custody(*e,*actor.owner,sim.objects().object(id,true),&actor,id,recipe->section,actor.ID)||
       !e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||
       e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||e->RespawnTime||!e->children.empty()||e->m_ini_string.size()||
       !e->client_data.empty()||!e->m_upgrades.empty()||e->m_fCondition!=1.f||e->m_tClassID!=recipe->cls||
       (e->m_ini_file&&(!cop||!e->m_ini_file->sections().empty()))||!e->name_replace()||!handoff::generated_name(recipe->section,e->name_replace(),id)||
       e->m_fMass!=item.Weight()||e->m_dwCost!=item.Cost()||sim.graph().level().object(id,true)||pSettings->line_exist(recipe->section,"story_id"))return nullptr;
    if(cop){if(typeid(obj)!=typeid(CFoodItem)||!cop_supply::ordinary(*e)||!cop_box::no_treasure(id))return nullptr;}
    else if(kind==personal::Kind::antirad){if(!exact_antirad(obj,item,*e))return nullptr;}
    else if(managed_supply::world_drop::food(kind)){if(!exact_food(obj,item,*e,*recipe))return nullptr;}
    else if(typeid(obj)!=typeid(CMedkit)||!resident_inventory::NativeSupply::config(kind))return nullptr;
    const auto& points=sim.graph().objects();
    return e->can_save()&&e->match_configuration()&&e->m_tGraphID<points.size()&&!points[e->m_tGraphID].objects().objects().count(id)?e:nullptr;
}
// Actual inactive stock Echo in the dead ordinary owner's *ruck*.
// A slot/working detector, unknown alias, named item or script-owned
// detector never enters this distinct corpse-only custody lane.
CSE_ALifeItem* corpse_ruck_echo(CAI_Stalker& npc,CInventoryItem& item,CSE_ALifeHumanStalker& actor){
    using namespace managed_supply;
    auto& obj=item.object();auto& inv=npc.inventory();const auto id=obj.ID();const auto config=echo_native::config();
    const bool cop=config&&config->class_id==xray::make_clsid("DET_SIMP");
    if(!config||typeid(obj)!=typeid(CSimpleDetector)||npc.g_Alive()||actor.g_Alive()||npc.ID()!=actor.ID||
       !npc.OXRMP_NoBoundCallback(GameObject::eOnItemDrop)||!obj.Local()||!obj.is_spawned()||!obj.getReady()||
       obj.getDestroy()||obj.object_removed()||obj.getVisible()||obj.getEnabled()||obj.H_Parent()!=&npc||!obj.Visual()||
       !obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),echo_recipe::section)||
       !obj.cName().c_str()||!handoff::generated_name(echo_recipe::section,obj.cName().c_str(),id)||
       obj.story_id()!=INVALID_STORY_ID||obj.GetScriptBinderObject()||obj.spawn_ini()||item.IsQuestItem()||
       item.is_helper_item()||item.has_any_upgrades()||item.GetDropManual()||!item.CanTake()||!item.CanTrade()||
       item.GetCondition()!=1.f||item.BaseSlot()!=DETECTOR_SLOT||item.m_pInventory!=&inv||item.CurrPlace()!=eItemPlaceRuck||
       std::count(inv.m_ruck.begin(),inv.m_ruck.end(),&item)!=1||std::count(inv.m_all.begin(),inv.m_all.end(),&item)!=1||
       npc.attached(&item)||obj.GetClassId()!=config->class_id||Level().Objects.net_Find(id)!=&obj||state().stock_edges.pending(id))return nullptr;
    auto* detector=dynamic_cast<const CSimpleDetector*>(&obj);
    if(!detector||!echo_native::mesh_exists(*config)||!obj.cNameVisual().c_str()||
       normalize_model(obj.cNameVisual().c_str())!=config->model||item.Weight()!=config->weight||item.Cost()!=config->cost||
       item.IsUsingCondition()!=config->use_condition||detector->ef_detector_type()!=1||
       !detector->OXRMP_StockLooseDetectorOff(config->af,config->zone,config->visible,config->decay))return nullptr;
    for(u32 n=0;n<ALife::eHitTypeMax;++n)if(detector->GetHitImmunity(static_cast<ALife::EHitType>(n))!=config->immunity[n])return nullptr;
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItemDetector*>(Level().Server->ID_to_entity(id));
    if(!e||!actor.owner||!server_custody(*e,*actor.owner,sim.objects().object(id,true),&actor,id,echo_recipe::section,actor.ID)||
       !e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||e->m_story_id!=INVALID_STORY_ID||
       e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||
       e->RespawnTime||!e->children.empty()||(e->m_ini_file&&(!cop||!e->m_ini_file->sections().empty()))||
       e->m_ini_string.size()||!e->client_data.empty()||!e->name_replace()||
       !handoff::generated_name(echo_recipe::section,e->name_replace(),id)||sim.graph().level().object(id,true)||
       pSettings->line_exist(echo_recipe::section,"story_id"))return nullptr;
    if(cop){
        if(typeid(*e)==typeid(CSE_ALifeItemDetector)||e->m_tClassID!=config->class_id||e->m_fCondition!=1.f||
           e->m_fMass!=config->weight||e->m_dwCost!=config->cost||e->m_ef_detector_type!=1||
           !e->get_visual()||normalize_model(e->get_visual())!=config->model||!e->m_upgrades.empty()||
           !cop_equipment::ordinary(personal::Kind::echo,*e))return nullptr;
    }else if(!echo_native::native_entity(*e,*config))return nullptr;
    const auto& points=sim.graph().objects();
    return e->can_save()&&e->match_configuration()&&e->m_tGraphID<points.size()&&!points[e->m_tGraphID].objects().objects().count(id)?e:nullptr;
}
// Actual pristine artifact-capable Sunrise in an ordinary dead stock
// ruck, never the NPC's live body skin, an equipped slot, a quest asset
// or a novice outfit reinterpreted as the different stock section.
CSE_ALifeItem* corpse_ruck_sunrise(CAI_Stalker& npc,CInventoryItem& item,CSE_ALifeHumanStalker& actor){
    using namespace managed_supply;
    const auto* section=jacket_recipe::sunrise_section;
    auto& obj=item.object();auto& inv=npc.inventory();const auto id=obj.ID();const auto config=jacket_native::config(personal::OutfitSection::sunrise);
    const bool cop=config&&config->class_id==xray::make_clsid("E_STLK  ");
    if(!config||typeid(obj)!=typeid(CStalkerOutfit)||npc.g_Alive()||actor.g_Alive()||npc.ID()!=actor.ID||
       !npc.OXRMP_NoBoundCallback(GameObject::eOnItemDrop)||!obj.Local()||!obj.is_spawned()||!obj.getReady()||
       obj.getDestroy()||obj.object_removed()||obj.getVisible()||obj.getEnabled()||obj.H_Parent()!=&npc||!obj.Visual()||
       !obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),section)||!obj.cName().c_str()||!handoff::generated_name(section,obj.cName().c_str(),id)||
       obj.story_id()!=INVALID_STORY_ID||obj.GetScriptBinderObject()||obj.spawn_ini()||item.IsQuestItem()||
       item.is_helper_item()||item.has_any_upgrades()||item.GetDropManual()||!item.CanTake()||!item.CanTrade()||
       item.GetCondition()!=1.f||!item.IsUsingCondition()||item.BaseSlot()!=OUTFIT_SLOT||item.m_pInventory!=&inv||item.CurrPlace()!=eItemPlaceRuck||
       std::count(inv.m_ruck.begin(),inv.m_ruck.end(),&item)!=1||std::count(inv.m_all.begin(),inv.m_all.end(),&item)!=1||
       npc.attached(&item)||obj.GetClassId()!=config->class_id||Level().Objects.net_Find(id)!=&obj||state().stock_edges.pending(id))return nullptr;
    const auto* outfit=dynamic_cast<const CStalkerOutfit*>(&obj);
    if(!outfit||!jacket_native::mesh_exists(*config)||!obj.cNameVisual().c_str()||normalize_model(obj.cNameVisual().c_str())!=config->model||
       item.Weight()!=config->weight||item.Cost()!=config->cost||outfit->ef_equipment_type()!=config->equipment||
       outfit->get_artefact_count()!=config->artefacts)return nullptr;
    for(u32 n=0;n<ALife::eHitTypeMax;++n){const auto type=static_cast<ALife::EHitType>(n);
        if(outfit->GetDefHitTypeProtection(type)!=config->protection[n]||outfit->GetHitImmunity(type)!=config->immunity[n])return nullptr;}
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItemCustomOutfit*>(Level().Server->ID_to_entity(id));
    if(!e||!actor.owner||!server_custody(*e,*actor.owner,sim.objects().object(id,true),&actor,id,section,actor.ID)||
       !e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||e->m_story_id!=INVALID_STORY_ID||
       e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||
       e->RespawnTime||!e->children.empty()||(e->m_ini_file&&(!cop||!e->m_ini_file->sections().empty()))||
       e->m_ini_string.size()||!e->client_data.empty()||!e->name_replace()||!handoff::generated_name(section,e->name_replace(),id)||
       sim.graph().level().object(id,true)||pSettings->line_exist(section,"story_id"))return nullptr;
    if(cop){
        if(typeid(*e)==typeid(CSE_ALifeItemCustomOutfit)||e->m_tClassID!=config->class_id||e->m_fCondition!=1.f||
           e->m_fMass!=config->weight||e->m_dwCost!=config->cost||e->m_ef_equipment_type!=config->equipment||
           !e->get_visual()||normalize_model(e->get_visual())!=config->model||!e->m_upgrades.empty()||
           !cop_equipment::ordinary(personal::Kind::jacket,*e))return nullptr;
    }else if(!jacket_native::native_entity(*e,*config))return nullptr;
    const auto& points=sim.graph().objects();
    return e->can_save()&&e->match_configuration()&&e->m_tGraphID<points.size()&&!points[e->m_tGraphID].objects().objects().count(id)?e:nullptr;
}
// A real passive carried original Medusa, not a revealed loose object
// or an artifact still associated with an anomaly, script, active belt
// or special story. Normal native detach and original binder destruction
// remain the sole source loss path.
CSE_ALifeItem* corpse_ruck_medusa(CAI_Stalker& npc,CInventoryItem& item,CSE_ALifeHumanStalker& actor){
    using namespace managed_supply;
    auto& obj=item.object();auto& inv=npc.inventory();const auto id=obj.ID();const auto config=medusa_native::config();
    if(!config||(config->class_id==medusa_native::cop_class?typeid(obj)!=typeid(CGraviArtefact):typeid(obj)!=typeid(CElectricBall))||
       npc.g_Alive()||actor.g_Alive()||npc.ID()!=actor.ID||!npc.OXRMP_NoBoundCallback(GameObject::eOnItemDrop)||
       !obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||obj.getVisible()||obj.getEnabled()||
       obj.H_Parent()!=&npc||!obj.Visual()||obj.GetClassId()!=config->class_id||
       !obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),medusa_recipe::section)||
       !obj.cName().c_str()||!handoff::generated_name(medusa_recipe::section,obj.cName().c_str(),id)||
       obj.story_id()!=INVALID_STORY_ID||bool(obj.GetScriptBinderObject())!=config->script_binding||obj.spawn_ini()||item.IsQuestItem()||
       item.is_helper_item()||item.has_any_upgrades()||item.GetDropManual()||!item.CanTake()||!item.CanTrade()||
       item.GetCondition()!=1.f||!item.Belt()||item.m_pInventory!=&inv||item.CurrPlace()!=eItemPlaceRuck||
       std::count(inv.m_ruck.begin(),inv.m_ruck.end(),&item)!=1||std::count(inv.m_all.begin(),inv.m_all.end(),&item)!=1||
       std::count(inv.m_belt.begin(),inv.m_belt.end(),&item)||npc.attached(&item)||
       Level().Objects.net_Find(id)!=&obj||state().stock_edges.pending(id))return nullptr;
    auto* a=obj.cast_artefact();
    if(!a||static_cast<CGameObject*>(a)!=&obj||!a->CanBeInvisible()||
       !a->OXRMP_PassiveLootOwner(&npc,config->lights,config->light_range,config->color[0],config->color[1],config->color[2])||
       !medusa_native::mesh_exists(*config)||!obj.cNameVisual().c_str()||normalize_model(obj.cNameVisual().c_str())!=config->model||
       (config->particles.empty()?a->OXRMP_DetectorIdleParticles().size()!=0:a->OXRMP_DetectorIdleParticles()!=config->particles.c_str())||!medusa_native::numeric_exact(*a,*config))return nullptr;
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItemArtefact*>(Level().Server->ID_to_entity(id));
    if(!e||!actor.owner||!server_custody(*e,*actor.owner,sim.objects().object(id,true),&actor,id,medusa_recipe::section,actor.ID)||
       !medusa_native::native_entity(*e,*config)||!e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||
       e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||
       e->ID_Phantom!=UINT16_MAX||e->RespawnTime||!e->children.empty()||e->m_ini_file||e->m_ini_string.size()||!e->client_data.empty()||
       !e->name_replace()||!handoff::generated_name(medusa_recipe::section,e->name_replace(),id)||sim.graph().level().object(id,true)||
       pSettings->line_exist(medusa_recipe::section,"story_id"))return nullptr;
    if(config->script_binding&&!cop_medusa::ordinary(id,&obj))return nullptr;
    const auto& points=sim.graph().objects();
    return e->can_save()&&e->match_configuration()&&e->m_tGraphID<points.size()&&!points[e->m_tGraphID].objects().objects().count(id)?e:nullptr;
}
CAI_Stalker* corpse_ruck_after_server(const pickup::Key& k){
    if(!k.host_ruck||!k.host_ruck->parent||!pickup_server_absent(k))return nullptr;
    auto* npc=smart_cast<CAI_Stalker*>(Level().Objects.net_Find(k.host_ruck->parent));
    if(!npc||static_cast<CGameObject*>(npc)!=k.host_ruck->object)return nullptr;
    auto* native=corpse_ruck_anchor(*npc);if(!native||static_cast<const CSE_Abstract*>(native)!=k.host_ruck->entity||native->m_tGraphID!=k.host_ruck->graph)return nullptr;
    const auto actual=corpse_ruck_roster(*npc,*native,k.id,k.object,true);
    return actual&&pickup::same_host_ruck(*actual,*k.host_ruck)?npc:nullptr;
}
std::optional<HostTypedSource> corpse_ruck_typed(CAI_Stalker& npc,CInventoryItem& item,CSE_ALifeHumanStalker& actor){
    auto& inv=npc.inventory();
    if(npc.g_Alive()||actor.g_Alive()||npc.ID()!=actor.ID||!npc.OXRMP_NoBoundCallback(GameObject::eOnItemDrop)||
       !corpse_passive_loot_place(inv,item)||npc.attached(&item))return {};
    return parented_loot_typed(item,npc,actor);
}
std::optional<BoxOffer> corpse_loot_offer(CAI_Stalker& npc,CSE_ALifeHumanStalker& entity){
    if(!corpse_ruck_write_available(npc,entity))return {};
    const auto roster=corpse_ruck_roster(npc,entity,0,nullptr,true);if(!roster)return {};
    // The complete owner roster above is already bounded and verified independently
    // of guest capacity. A dead NPC with many supplies can still yield one unit.
    const auto available=corpse_stock_available(npc);if(!available||available->size()>roster->remaining.size())return {};
    std::vector<pickup::BoxChild> children;children.reserve(available->size());
    for(auto* item:*available){
        if(!item) return {};
        auto& obj=item->object();const auto* section=obj.cNameSect().c_str();if(!section)continue;
        if(!std::strcmp(section,managed_supply::echo_recipe::section)){
            auto* native=corpse_ruck_echo(npc,*item,entity);
            if(native)children.push_back({static_cast<CGameObject*>(&obj),static_cast<const CSE_Abstract*>(native),obj.ID(),obj.spawn_time(),personal::Kind::echo});
            if(children.size()>roster->remaining.size())return {};
            continue;
        }
        if(!std::strcmp(section,managed_supply::jacket_recipe::sunrise_section)){
            auto* native=corpse_ruck_sunrise(npc,*item,entity);
            if(native)children.push_back({static_cast<CGameObject*>(&obj),static_cast<const CSE_Abstract*>(native),obj.ID(),obj.spawn_time(),personal::Kind::jacket});
            if(children.size()>roster->remaining.size())return {};
            continue;
        }
        if(!std::strcmp(section,managed_supply::medusa_recipe::section)){
            auto* native=corpse_ruck_medusa(npc,*item,entity);
            if(native)children.push_back({static_cast<CGameObject*>(&obj),static_cast<const CSE_Abstract*>(native),obj.ID(),obj.spawn_time(),personal::Kind::medusa});
            if(children.size()>roster->remaining.size())return {};
            continue;
        }
        const auto typed=corpse_ruck_typed(npc,*item,entity);
        if(typed){
            children.push_back({static_cast<CGameObject*>(&obj),static_cast<const CSE_Abstract*>(typed->entity),obj.ID(),obj.spawn_time(),
                typed->item.kind,{},typed->item.weapon?typed->item.weapon:typed->item.ammo,typed->alias});
            if(children.size()>roster->remaining.size())return {};
            continue;
        }
        for(const auto& row:resident_inventory::supply_recipes)if(!std::strcmp(section,row.section)){
            auto* native=corpse_ruck_supply(npc,*item,entity,row.kind);if(!native)break;
            children.push_back({static_cast<CGameObject*>(&obj),static_cast<const CSE_Abstract*>(native),obj.ID(),obj.spawn_time(),row.kind});
            if(children.size()>roster->remaining.size())return {};
            break;
        }
    }
    if(children.empty())return {};
    std::sort(children.begin(),children.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    return BoxOffer{g_pGameLevel,Level().Server,&ai().alife().objects(),{},std::move(children),*roster};
}
std::optional<pickup::Key> begin_corpse_loot(const BoxOffer& offer,const pickup::BoxChild& chosen,CGameObject& item,CSE_ALifeItem& entity,lifetime::Mark bag){
    if(!offer.corpse||!offer.corpse->parent)return {};
    auto* npc=smart_cast<CAI_Stalker*>(Level().Objects.net_Find(offer.corpse->parent));
    auto* native=npc?corpse_ruck_anchor(*npc):nullptr;auto* supply=smart_cast<CInventoryItem*>(&item);
    if(!npc||!native||!corpse_ruck_write_available(*npc,*native)||static_cast<CGameObject*>(npc)!=offer.corpse->object||static_cast<const CSE_Abstract*>(native)!=offer.corpse->entity||!supply||
       !pickup::valid_typed_child(chosen)||
       (!pickup::box_typed_supported(chosen.kind)&&
       (chosen.kind==personal::Kind::echo?corpse_ruck_echo(*npc,*supply,*native):chosen.kind==personal::Kind::jacket?corpse_ruck_sunrise(*npc,*supply,*native):chosen.kind==personal::Kind::medusa?corpse_ruck_medusa(*npc,*supply,*native):corpse_ruck_supply(*npc,*supply,*native,chosen.kind))!=&entity))return {};
    const auto available=corpse_stock_available(*npc);
    if(!available||std::count(available->begin(),available->end(),supply)!=1)return {};
    if(pickup::box_typed_supported(chosen.kind)){
        const auto typed=corpse_ruck_typed(*npc,*supply,*native);
        if(!typed||typed->entity!=&entity||typed->item.kind!=chosen.kind||typed->alias!=chosen.native_alias||
           !((typed->item.weapon?typed->item.weapon:typed->item.ammo)==chosen.native_item))return {};
    }
    auto before=corpse_ruck_roster(*npc,*native,item.ID(),&item,false);if(!before)return {};
    auto expected=*offer.corpse;
    const auto row=std::find_if(expected.remaining.begin(),expected.remaining.end(),[&](const auto& r){return r.id==item.ID();});
    if(row==expected.remaining.end()||row->object!=&item||row->entity!=static_cast<const CSE_Abstract*>(&entity))return {};
    expected.remaining.erase(row);
    if(!pickup::same_host_ruck(expected,*before))return {};
    pickup::Key source{offer.scene,offer.server,offer.registry,&item,static_cast<const CSE_Abstract*>(&entity),item.ID(),entity.m_tGraphID,bag,0,chosen.kind};
    source.host_ruck=std::make_shared<const pickup::HostRuck>(std::move(*before));
    source.cop_gear_alias=(chosen.kind==personal::Kind::echo&&item.GetClassId()==xray::make_clsid("DET_SIMP"))||
        (chosen.kind==personal::Kind::jacket&&item.GetClassId()==xray::make_clsid("E_STLK  "));
    if(chosen.kind==personal::Kind::jacket)source.outfit=personal::OutfitSection::sunrise;
    if(pickup::box_typed_supported(chosen.kind)){
        source.cop_gear_alias=chosen.native_alias;
        source.weapon=chosen.kind==personal::Kind::weapon?chosen.native_item:std::nullopt;
        source.ammo=chosen.kind==personal::Kind::ammo?chosen.native_item:std::nullopt;
    }
    const auto key=pickup::journal().begin_corpse_ruck(source,pickup::Clock::now());if(!key)return {};
    // Original stock server reject -> dead CAI_Stalker DropItem -> actual
    // planner/OnItemDrop -> local net_Destroy. Never copy a corpse CSE.
    item.DestroyObject();
    if(!pickup::journal().server_returned(*key,corpse_ruck_after_server(*key)!=nullptr,pickup::Clock::now()))return {};
    return key;
}
}
#endif
