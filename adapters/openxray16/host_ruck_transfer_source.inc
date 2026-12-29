// Ordinary host inventory transfer uses generated non-story stock sources,
// including closed native item descriptors. Original actor0 remains
// the canonical owner until the genuine stock destroy/reject/net_Destroy.
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace {
// Trade and repair set StartTrading on the NPC. The actor flag alone
// cannot tell whether the stock UI has reserved the player's item rows.
// Consult the actual mode even while the dialog is transitioning.
CUIActorMenu* current_stock_ruck_menu(){
    if(!g_pGameLevel||!Level().pHUD)return nullptr;
    auto* ui=CurrentGameUI();
    return ui?ui->OXRMP_StockActorMenuIfLoaded():nullptr;
}
bool host_ruck_write_available(){
    auto* menu=current_stock_ruck_menu();
    if(!menu||!g_actor||g_actor->IsTrading())return false;
    const auto mode=menu->GetMenuMode();
    return mode==mmUndefined||mode==mmInventory;
}
CSE_ALifeCreatureActor* host_ruck_anchor(){
    if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel||!Level().Server||!g_actor||g_actor->ID()!=0||
       !g_actor->Local()||!g_actor->getReady()||g_actor->getDestroy()||!g_actor->g_Alive()||Level().CurrentEntity()!=g_actor||
       Level().Objects.net_Find(0)!=g_actor||!g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized())return nullptr;
    auto& host=*Level().Server;auto* local=host.GetServerClient();auto* actor=dynamic_cast<CSE_ALifeCreatureActor*>(host.ID_to_entity(0));
    const auto& sim=ai().alife();
    if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||local->ID.value()!=1||
       !actor||actor!=sim.graph().actor()||actor!=sim.objects().object(0,true)||actor->owner!=local||actor->owner->owner!=actor||
       !actor->m_bALifeControl||!actor->m_bOnline||!actor->g_Alive())return nullptr;
    return actor;
}
// Mutate only through the stock actor's registered simulator. CAI_Space
// intentionally returns a const observation view; the CSE holds the actual
// mutable pointer assigned by the simulator. Match both before dereference.
CALifeSimulator* stock_spawn_owner(const CSE_ALifeCreatureActor& actor){
    auto* owner=actor.m_alife_simulator;
    if(!owner||!g_ai_space||owner!=g_ai_space->get_alife()||!owner->initialized()||
       !owner->OXRMP_StockRegistrationOpen()||owner->graph().actor()!=&actor)return nullptr;
    return owner;
}
// Prove the physical containers are an exact partition of m_all, not merely
// that every m_all entry occurs in its expected list. A stale child in the
// opposite direction must not be dereferenced by an offer or credited.
bool exact_stock_ruck_places(const CInventory& inv){
    if(inv.m_all.size()>1025||inv.m_ruck.size()>inv.m_all.size()||
       inv.m_belt.size()>inv.m_all.size()-inv.m_ruck.size())return false;
    std::map<const CInventoryItem*,std::pair<u16,u16>> places;
    const auto add=[&](const CInventoryItem* item,u16 place,u16 slot){
        return item&&places.emplace(item,std::make_pair(place,slot)).second;
    };
    for(auto* item:inv.m_ruck)if(!add(item,eItemPlaceRuck,0))return false;
    for(auto* item:inv.m_belt)if(!add(item,eItemPlaceBelt,0))return false;
    // Slot 0 is NO_ACTIVE_SLOT and ItemFromSlot asserts on it.
    for(u32 n=inv.FirstSlot();n<=inv.LastSlot();++n){
        const auto slot=static_cast<u16>(n);
        if(auto* item=inv.ItemFromSlot(slot);item&&!add(item,eItemPlaceSlot,slot))return false;
    }
    if(places.size()!=inv.m_all.size())return false;
    for(const auto* item:inv.m_all){
        const auto it=places.find(item);
        if(it==places.end()||item->CurrPlace()!=it->second.first||
           (it->second.first==eItemPlaceSlot&&item->CurrSlot()!=it->second.second))return false;
        places.erase(it);
    }
    return places.empty();
}
std::optional<pickup::HostRuck> host_ruck_roster(CSE_ALifeCreatureActor& actor,u16 selected,const void* selected_object,bool server_removed){
    const bool full=!selected&&!selected_object&&server_removed;
    if((!full&&(!selected||selected==UINT16_MAX||!selected_object))||host_ruck_anchor()!=&actor)return {};
    auto& inv=g_actor->inventory();auto& list=Level().Objects;const auto& sim=ai().alife();
    if(inv.m_all.size()>1025||actor.children.size()>1025||!exact_stock_ruck_places(inv)||inv.GetOwner()!=static_cast<CInventoryOwner*>(g_actor))return {};
    pickup::HostRuck roster{g_actor,&actor,g_actor->spawn_time(),g_actor->get_money(),actor.m_dwMoney,{}};
    const std::set<u16> parent_ids(actor.children.begin(),actor.children.end());
    if(parent_ids.size()!=actor.children.size())return {};
    roster.remaining.reserve(inv.m_all.size());std::set<u16> ids;unsigned local_selected=0;
    for(auto* item:inv.m_all){
        if(!item)return {};auto& obj=item->object();const auto id=obj.ID();
        if(id==selected){if(++local_selected!=1||static_cast<const CGameObject*>(&obj)!=selected_object||
           list.net_Find(id)!=&obj||obj.H_Parent()!=g_actor||item->m_pInventory!=&inv)return {};continue;}
        if(!id||id==UINT16_MAX||!ids.insert(id).second||list.net_Find(id)!=&obj||obj.H_Parent()!=g_actor||
           !obj.getReady()||obj.getDestroy()||!obj.is_spawned()||item->m_pInventory!=&inv)return {};
        auto* entity=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
        if(!entity||entity!=sim.objects().object(id,true)||entity->ID!=id||entity->ID_Parent!=0||entity->owner!=actor.owner||
           !entity->m_bALifeControl||!entity->m_bOnline||!parent_ids.count(id))return {};
        const auto place=item->CurrPlace();const auto slot=item->CurrSlot();
        const auto condition=personal::condition_word(item->GetCondition()),native_condition=personal::condition_word(entity->m_fCondition);
        if(!condition||!native_condition)return {};
        pickup::HostChild retained{static_cast<const CGameObject*>(&obj),static_cast<const CSE_Abstract*>(entity),id,obj.spawn_time(),*condition,*native_condition,static_cast<std::uint8_t>(place),slot};
        // A transfer must not silently debit a second carried box or
        // change another item's loaded count while its selected child dies.
        if(const auto* stock=dynamic_cast<const CWeaponAmmo*>(&obj)){
            const auto* server=dynamic_cast<const CSE_ALifeItemAmmo*>(entity);if(!server)return {};
            retained.stock_counts=std::array<u32,4>{{stock->m_boxCurr,stock->m_boxSize,server->a_elapsed,server->m_boxSize}};
        }else if(const auto* stock=dynamic_cast<const CWeapon*>(&obj)){
            const auto* server=dynamic_cast<const CSE_ALifeItemWeapon*>(entity);
            if(!server||stock->GetAmmoElapsed()<0||stock->GetAmmoMagSize()<0)return {};
            retained.stock_counts=std::array<u32,4>{{u32(stock->GetAmmoElapsed()),u32(stock->GetAmmoMagSize()),server->a_elapsed,server->a_current}};
        }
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
CSE_ALifeItem* host_ruck_supply(CInventoryItem& item,CSE_ALifeCreatureActor& actor,personal::Kind kind){
    const auto recipe=resident_inventory::NativeSupply::private_recipe(kind);auto* eat=item.cast_eatable_item();
    if(!managed_supply::world_drop::supported(kind)||!recipe||!eat||eat->GetRemainingUses()!=1||eat->GetMaxUses()!=1||
       !item.CanTake()||!item.CanTrade()||item.GetCondition()!=1.f||!g_actor->OXRMP_EmptyItemDropCallback()||host_ruck_anchor()!=&actor||
       g_actor->OXRMP_StockMayAttach(shared_str(recipe->section)))return nullptr;
    auto& obj=item.object();auto& inv=g_actor->inventory();const auto id=obj.ID();
    if(!obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||obj.getVisible()||obj.getEnabled()||obj.H_Parent()!=g_actor||
       !obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),recipe->section)||
       item.m_pInventory!=&inv||item.CurrPlace()!=eItemPlaceRuck||std::count(inv.m_ruck.begin(),inv.m_ruck.end(),&item)!=1||
       std::count(inv.m_all.begin(),inv.m_all.end(),&item)!=1||item.GetDropManual()||g_actor->attached(&item)||
       ordinary_metadata(obj,item)!=section_id(recipe->section)||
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
    else if(kind==personal::Kind::antirad){if(!exact_antirad(obj,item,*e))return nullptr;}
    else if(managed_supply::world_drop::food(kind)){if(!exact_food(obj,item,*e,*recipe))return nullptr;}
    else if(typeid(obj)!=typeid(CMedkit)||!resident_inventory::NativeSupply::config(kind))return nullptr;
    const auto& points=sim.graph().objects();
    return e->can_save()&&e->match_configuration()&&e->m_tGraphID<points.size()&&!points[e->m_tGraphID].objects().objects().count(id)?e:nullptr;
}
// Host actor0's actual spare passive detector has a different native
// recipe and CSE class from food. Active/equipped or modded detectors are
// excluded: only exact stock pristine ruck custody can enter the ledger.
CSE_ALifeItem* host_ruck_echo(CInventoryItem& item,CSE_ALifeCreatureActor& actor){
    using namespace managed_supply;
    if(host_ruck_anchor()!=&actor||!g_actor||g_actor->IsTrading()||!g_actor->OXRMP_EmptyItemDropCallback()||
       g_actor->OXRMP_StockMayAttach(shared_str(echo_recipe::section)))return nullptr;
    auto& obj=item.object();auto& inv=g_actor->inventory();const auto id=obj.ID();const auto config=echo_native::config();
    const bool cop=config&&config->class_id==xray::make_clsid("DET_SIMP");
    if(!config||typeid(obj)!=typeid(CSimpleDetector)||!obj.Local()||!obj.is_spawned()||!obj.getReady()||
       obj.getDestroy()||obj.object_removed()||obj.getVisible()||obj.getEnabled()||obj.H_Parent()!=g_actor||!obj.Visual()||
       !obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),echo_recipe::section)||
       !obj.cName().c_str()||!handoff::generated_name(echo_recipe::section,obj.cName().c_str(),id)||
       obj.story_id()!=INVALID_STORY_ID||obj.GetScriptBinderObject()||obj.spawn_ini()||item.IsQuestItem()||
       item.is_helper_item()||item.has_any_upgrades()||item.GetDropManual()||!item.CanTake()||!item.CanTrade()||
       item.GetCondition()!=1.f||item.BaseSlot()!=DETECTOR_SLOT||item.m_pInventory!=&inv||item.CurrPlace()!=eItemPlaceRuck||
       std::count(inv.m_ruck.begin(),inv.m_ruck.end(),&item)!=1||std::count(inv.m_all.begin(),inv.m_all.end(),&item)!=1||
       g_actor->attached(&item)||obj.GetClassId()!=config->class_id||Level().Objects.net_Find(id)!=&obj||state().stock_edges.pending(id))return nullptr;
    auto* detector=dynamic_cast<const CSimpleDetector*>(&obj);
    if(!detector||!echo_native::mesh_exists(*config)||!obj.cNameVisual().c_str()||
       normalize_model(obj.cNameVisual().c_str())!=config->model||item.Weight()!=config->weight||item.Cost()!=config->cost||
       item.IsUsingCondition()!=config->use_condition||detector->ef_detector_type()!=1||
       !detector->OXRMP_StockLooseDetectorOff(config->af,config->zone,config->visible,config->decay))return nullptr;
    for(u32 n=0;n<ALife::eHitTypeMax;++n)if(detector->GetHitImmunity(static_cast<ALife::EHitType>(n))!=config->immunity[n])return nullptr;
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItemDetector*>(Level().Server->ID_to_entity(id));
    if(!e||!actor.owner||!server_custody(*e,*actor.owner,sim.objects().object(id,true),&actor,id,echo_recipe::section,0)||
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
// A distinct ordinary artifact recipe. The actual host's unbelted
// original Medusa must have a passive native physics/binder state without
// a remaining anomaly, story or stash registration. Never synthesize
// removal from an active path or reassign a belt's ongoing effects.
CSE_ALifeItem* host_ruck_medusa(CInventoryItem& item,CSE_ALifeCreatureActor& actor){
    using namespace managed_supply;
    if(host_ruck_anchor()!=&actor||!g_actor||g_actor->IsTrading()||!g_actor->OXRMP_EmptyItemDropCallback()||
       g_actor->OXRMP_StockMayAttach(shared_str(medusa_recipe::section)))return nullptr;
    auto& obj=item.object();auto& inv=g_actor->inventory();const auto id=obj.ID();const auto config=medusa_native::config();
    if(!config||(config->class_id==medusa_native::cop_class?typeid(obj)!=typeid(CGraviArtefact):typeid(obj)!=typeid(CElectricBall))||
       !obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||obj.getVisible()||obj.getEnabled()||
       obj.H_Parent()!=g_actor||!obj.Visual()||obj.GetClassId()!=config->class_id||
       !obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),medusa_recipe::section)||
       !obj.cName().c_str()||!handoff::generated_name(medusa_recipe::section,obj.cName().c_str(),id)||
       obj.story_id()!=INVALID_STORY_ID||bool(obj.GetScriptBinderObject())!=config->script_binding||obj.spawn_ini()||item.IsQuestItem()||
       item.is_helper_item()||item.has_any_upgrades()||item.GetDropManual()||!item.CanTake()||!item.CanTrade()||
       item.GetCondition()!=1.f||!item.Belt()||item.m_pInventory!=&inv||item.CurrPlace()!=eItemPlaceRuck||
       std::count(inv.m_ruck.begin(),inv.m_ruck.end(),&item)!=1||std::count(inv.m_all.begin(),inv.m_all.end(),&item)!=1||
       std::count(inv.m_belt.begin(),inv.m_belt.end(),&item)||g_actor->attached(&item)||
       Level().Objects.net_Find(id)!=&obj||state().stock_edges.pending(id))return nullptr;
    auto* a=obj.cast_artefact();
    if(!a||static_cast<CGameObject*>(a)!=&obj||!a->CanBeInvisible()||
       !a->OXRMP_PassiveLootOwner(g_actor,config->lights,config->light_range,config->color[0],config->color[1],config->color[2])||
       !medusa_native::mesh_exists(*config)||!obj.cNameVisual().c_str()||normalize_model(obj.cNameVisual().c_str())!=config->model||
       (config->particles.empty()?a->OXRMP_DetectorIdleParticles().size()!=0:a->OXRMP_DetectorIdleParticles()!=config->particles.c_str())||!medusa_native::numeric_exact(*a,*config))return nullptr;
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItemArtefact*>(Level().Server->ID_to_entity(id));
    if(!e||!actor.owner||!server_custody(*e,*actor.owner,sim.objects().object(id,true),&actor,id,medusa_recipe::section,0)||
       !medusa_native::native_entity(*e,*config)||!e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||
       e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||
       e->ID_Phantom!=UINT16_MAX||e->RespawnTime||!e->children.empty()||e->m_ini_file||e->m_ini_string.size()||!e->client_data.empty()||
       !e->name_replace()||!handoff::generated_name(medusa_recipe::section,e->name_replace(),id)||sim.graph().level().object(id,true)||
       pSettings->line_exist(medusa_recipe::section,"story_id"))return nullptr;
    if(config->script_binding&&!cop_medusa::ordinary(id,&obj))return nullptr;
    const auto& points=sim.graph().objects();
    return e->can_save()&&e->match_configuration()&&e->m_tGraphID<points.size()&&!points[e->m_tGraphID].objects().objects().count(id)?e:nullptr;
}
// Exact original spare novice or Sunrise, not arbitrary outfit/upgrade
// conversion. Both stock forms require pristine condition and all native
// protection, attachment, section and script characteristics.
CSE_ALifeItem* host_ruck_outfit(CInventoryItem& item,CSE_ALifeCreatureActor& actor,std::optional<personal::OutfitSection> variant,float wear=1.f){
    using namespace managed_supply;
    const auto* section=jacket_recipe::section_for(variant);
    if(!section||!personal::condition_word(wear)||host_ruck_anchor()!=&actor||!g_actor||g_actor->IsTrading()||!g_actor->OXRMP_EmptyItemDropCallback()||
       g_actor->OXRMP_StockMayAttach(shared_str(section)))return nullptr;
    auto& obj=item.object();auto& inv=g_actor->inventory();const auto id=obj.ID();const auto config=jacket_native::config(variant);
    const bool cop=config&&config->class_id==xray::make_clsid("E_STLK  ");
    if(!config||typeid(obj)!=typeid(CStalkerOutfit)||!obj.Local()||!obj.is_spawned()||!obj.getReady()||
       obj.getDestroy()||obj.object_removed()||obj.getVisible()||obj.getEnabled()||obj.H_Parent()!=g_actor||!obj.Visual()||
       !obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),section)||!obj.cName().c_str()||!handoff::generated_name(section,obj.cName().c_str(),id)||
       obj.story_id()!=INVALID_STORY_ID||obj.GetScriptBinderObject()||obj.spawn_ini()||item.IsQuestItem()||
       item.is_helper_item()||item.has_any_upgrades()||item.GetDropManual()||!item.CanTake()||!item.CanTrade()||
       personal::condition_word(item.GetCondition())!=personal::condition_word(wear)||!item.IsUsingCondition()||item.BaseSlot()!=OUTFIT_SLOT||item.m_pInventory!=&inv||item.CurrPlace()!=eItemPlaceRuck||
       std::count(inv.m_ruck.begin(),inv.m_ruck.end(),&item)!=1||std::count(inv.m_all.begin(),inv.m_all.end(),&item)!=1||
       inv.ItemFromSlot(OUTFIT_SLOT)==&item||g_actor->attached(&item)||obj.GetClassId()!=config->class_id||Level().Objects.net_Find(id)!=&obj||state().stock_edges.pending(id))return nullptr;
    const auto* outfit=dynamic_cast<const CStalkerOutfit*>(&obj);
    if(!outfit||g_actor->GetOutfit()==outfit||!jacket_native::mesh_exists(*config)||!obj.cNameVisual().c_str()||normalize_model(obj.cNameVisual().c_str())!=config->model||
       item.Weight()!=config->weight||item.Cost()!=config->cost||outfit->ef_equipment_type()!=config->equipment||
       outfit->get_artefact_count()!=config->artefacts)return nullptr;
    for(u32 n=0;n<ALife::eHitTypeMax;++n){const auto type=static_cast<ALife::EHitType>(n);
        if(outfit->GetDefHitTypeProtection(type)!=config->protection[n]||outfit->GetHitImmunity(type)!=config->immunity[n])return nullptr;}
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItemCustomOutfit*>(Level().Server->ID_to_entity(id));
    if(!e||!actor.owner||!server_custody(*e,*actor.owner,sim.objects().object(id,true),&actor,id,section,0)||
       !e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||e->m_story_id!=INVALID_STORY_ID||
       e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||
       e->RespawnTime||!e->children.empty()||(e->m_ini_file&&(!cop||!e->m_ini_file->sections().empty()))||
       e->m_ini_string.size()||!e->client_data.empty()||!e->name_replace()||!handoff::generated_name(section,e->name_replace(),id)||
       sim.graph().level().object(id,true)||pSettings->line_exist(section,"story_id"))return nullptr;
    if(cop){
        if(typeid(*e)==typeid(CSE_ALifeItemCustomOutfit)||e->m_tClassID!=config->class_id||personal::condition_word(e->m_fCondition)!=personal::condition_word(wear)||
           e->m_fMass!=config->weight||e->m_dwCost!=config->cost||e->m_ef_equipment_type!=config->equipment||
           !e->get_visual()||normalize_model(e->get_visual())!=config->model||!e->m_upgrades.empty()||
           !cop_equipment::ordinary(personal::Kind::jacket,*e))return nullptr;
    }else if(!jacket_native::native_entity(*e,*config,wear))return nullptr;
    const auto& points=sim.graph().objects();
    return e->can_save()&&e->match_configuration()&&e->m_tGraphID<points.size()&&!points[e->m_tGraphID].objects().objects().count(id)?e:nullptr;
}
// Only actual spare native stock carriers and nonempty original reserve
// boxes in the host's RUCK slot. The descriptor comes from the same
// independent exact local/CSE readers used for ordinary world acquisition.
struct HostTypedSource {CSE_ALifeItem* entity{};pickup::HostTransferItem item;bool alias{};};
std::optional<HostTypedSource> host_ruck_typed(CInventoryItem& supply,CSE_ALifeCreatureActor& actor){
    using namespace managed_supply;
    if(host_ruck_anchor()!=&actor||!actor.owner||!g_actor||g_actor->IsTrading()||!g_actor->OXRMP_EmptyItemDropCallback())return {};
    auto& obj=supply.object();auto& inv=g_actor->inventory();const auto id=obj.ID();const auto* section=obj.cNameSect().c_str();
    if(!id||id==UINT16_MAX||!section||!*section||!pSettings||!pSettings->section_exist(section)||pSettings->line_exist(section,"story_id")||
       g_actor->OXRMP_StockMayAttach(shared_str(section))||!obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||
       obj.getVisible()||obj.getEnabled()||obj.H_Parent()!=g_actor||!obj.Visual()||!obj.cName().c_str()||
       !handoff::generated_name(section,obj.cName().c_str(),id)||obj.story_id()!=INVALID_STORY_ID||obj.GetScriptBinderObject()||obj.spawn_ini()||
       supply.IsQuestItem()||supply.is_helper_item()||supply.has_any_upgrades()||supply.GetDropManual()||!supply.CanTake()||!supply.CanTrade()||
       supply.m_pInventory!=&inv||supply.CurrPlace()!=eItemPlaceRuck||std::count(inv.m_ruck.begin(),inv.m_ruck.end(),&supply)!=1||
       std::count(inv.m_all.begin(),inv.m_all.end(),&supply)!=1||g_actor->attached(&supply)||
       Level().Objects.net_Find(id)!=&obj||state().stock_edges.pending(id))return {};
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
    if(!e||!server_custody(*e,*actor.owner,sim.objects().object(id,true),&actor,id,section,0)||
       e->m_tClassID!=obj.GetClassId()||!e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||e->m_story_id!=INVALID_STORY_ID||
       e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||e->RespawnTime||
       !e->children.empty()||e->m_ini_string.size()||(e->m_ini_file&&!e->m_ini_file->sections().empty())||
       !e->client_data.empty()||!e->m_upgrades.empty()||!e->name_replace()||!handoff::generated_name(section,e->name_replace(),id)||
       sim.graph().level().object(id,true)||!cop_box::no_story_or_treasure(id))return {};
    const auto& points=sim.graph().objects();if(e->m_tGraphID>=points.size()||points[e->m_tGraphID].objects().objects().count(id))return {};
    HostTypedSource source;source.entity=e;
    if(auto* stock=dynamic_cast<CWeaponMagazined*>(&obj)){
        auto* native=dynamic_cast<CSE_ALifeItemWeaponMagazined*>(e);
        const auto* entry=native_weapon::find(section);const auto* spec=entry?native_weapon::private_spec(entry->section):nullptr;
        if(!spec||!native||!supply.IsUsingCondition()||stock->GetState()!=CHUDState::eHidden||
           stock->GetNextState()!=CHUDState::eHidden||native->wpn_state!=CHUDState::eHidden)return {};
        const auto cls=pm_native::weapon_class(cartridge_recipe::Reader{},section,spec->family);
        if(!cls||obj.GetClassId()!=*cls||!pm_native::class_exact(*stock,spec->family))return {};
        source.alias=*cls!=pm_native::direct_class(spec->family);
        if(!pm_native::entity_family(*native,spec->family,!source.alias)||
           (source.alias&&(pm_native::entity_family(*native,spec->family,true)||!cop_equipment::ordinary(personal::Kind::weapon,*native,spec->family==native_weapon::Family::ak74))))return {};
        const auto row=LocalPM::loose_record(*stock,*native);if(!row)return {};
        source.item={personal::Kind::weapon,{},row,{}};
    }else if(auto* stock=dynamic_cast<CWeaponAmmo*>(&obj)){
        auto* native=dynamic_cast<CSE_ALifeItemAmmo*>(e);if(!native)return {};
        const auto row=LocalAmmo::loose_record(*stock,*native);if(!row)return {};
        const auto cfg=ammo_recipe::read(*row);if(!cfg||obj.GetClassId()!=cfg->class_id)return {};
        source.alias=cfg->class_id!=CLSID_OBJECT_AMMO;
        if(source.alias?(typeid(*native)==typeid(CSE_ALifeItemAmmo)||!cop_equipment::ordinary(personal::Kind::ammo,*native)):typeid(*native)!=typeid(CSE_ALifeItemAmmo))return {};
        source.item={personal::Kind::ammo,{},{},row};
    }else return {};
    if((!source.alias&&e->m_ini_file)||!pickup::valid_host_transfer_item(source.item)||!e->can_save()||!e->match_configuration())return {};
    return source;
}
bool host_ruck_after_server(const pickup::Key& key){
    if(!key.host_ruck||key.host_ruck->parent||!pickup_server_absent(key))return false;
    auto* actor=host_ruck_anchor();const auto& source=*key.host_ruck;
    if(!actor||source.object!=g_actor||source.entity!=actor||g_actor->spawn_time()!=source.spawned)return false;
    const auto current=host_ruck_roster(*actor,key.id,key.object,true);
    return current&&current->money==source.money&&current->server_money==source.server_money&&current->remaining==source.remaining;
}
}
std::optional<pickup::HostTransferItem> host_ruck_transfer_source(CInventoryItem& item)noexcept{
    try{
        if(!host_ruck_write_available())return {};
        auto* anchor=host_ruck_anchor();const auto* section=item.object().cNameSect().c_str();if(!anchor||!section)return {};
        for(const auto& row:resident_inventory::supply_recipes)if(!std::strcmp(section,row.section)){
            if(!host_ruck_supply(item,*anchor,row.kind)||!host_ruck_roster(*anchor,item.object().ID(),static_cast<const CGameObject*>(&item.object()),false))return {};
            return pickup::HostTransferItem{row.kind};
        }
        if(!std::strcmp(section,managed_supply::echo_recipe::section)&&host_ruck_echo(item,*anchor)&&
           host_ruck_roster(*anchor,item.object().ID(),static_cast<const CGameObject*>(&item.object()),false))
            return pickup::HostTransferItem{personal::Kind::echo};
        if(!std::strcmp(section,managed_supply::medusa_recipe::section)&&host_ruck_medusa(item,*anchor)&&
           host_ruck_roster(*anchor,item.object().ID(),static_cast<const CGameObject*>(&item.object()),false))
            return pickup::HostTransferItem{personal::Kind::medusa};
        // Exact section selected from the actual original menu item, then
        // independently proved again at debit. Do not infer novice merely
        // because a candidate is not the Sunrise section.
        for(const auto variant:{std::optional<personal::OutfitSection>{},std::optional<personal::OutfitSection>{personal::OutfitSection::sunrise}}){
            const auto* name=managed_supply::jacket_recipe::section_for(variant);
            if(name&&!std::strcmp(section,name)&&host_ruck_outfit(item,*anchor,variant)&&
               host_ruck_roster(*anchor,item.object().ID(),static_cast<const CGameObject*>(&item.object()),false))
                return pickup::HostTransferItem{personal::Kind::jacket,variant};
        }
        // Preserve the exact observed game-item descriptor through the
        // original menu selection; never re-interpret a changed stack head.
        const auto typed=host_ruck_typed(item,*anchor);
        if(typed&&host_ruck_roster(*anchor,item.object().ID(),static_cast<const CGameObject*>(&item.object()),false))return typed->item;
        return {};
    }catch(...){return {};}
}
std::optional<pickup::Key> begin_host_ruck_transfer(CInventoryItem& item,CActor& recipient,lifetime::Mark bag,personal::Kind kind,std::optional<personal::OutfitSection> outfit,const std::optional<personal::Item>& weapon,const std::optional<personal::Item>& ammo)noexcept{
    try{
        if(!pickup::host_transfer_supported(kind)||!pickup::valid_host_transfer_outfit(kind,outfit)||!pickup::valid_host_transfer_item({kind,outfit,weapon,ammo})||!sync_context()||!host_ruck_write_available()||!reconcile_stock()||!bag.alive()||pickup::journal().blocked()||managed_supply::world_drop::journal().blocked()||
           &recipient==g_actor||!recipient.g_Alive()||!g_actor||!psNET_direct_connect||!OnServer())return {};
        const auto& a=g_actor->Position();const auto& b=recipient.Position();
        for(const auto x:{a.x,a.y,a.z,b.x,b.y,b.z})if(!std::isfinite(x)||std::abs(x)>100000.f)return {};
        if(a.distance_to_sqr(b)>4.f)return {};
        auto* actor=host_ruck_anchor();if(!actor)return {};
        const auto typed=(weapon||ammo)?host_ruck_typed(item,*actor):std::nullopt;
        if((weapon||ammo)&&(!typed||typed->item!=pickup::HostTransferItem{kind,outfit,weapon,ammo}))return {};
        auto* e=typed?typed->entity:(kind==personal::Kind::echo?host_ruck_echo(item,*actor):kind==personal::Kind::medusa?host_ruck_medusa(item,*actor):kind==personal::Kind::jacket?host_ruck_outfit(item,*actor,outfit):host_ruck_supply(item,*actor,kind));if(!e)return {};
        auto& obj=item.object();auto roster=host_ruck_roster(*actor,obj.ID(),static_cast<const CGameObject*>(&obj),false);if(!roster)return {};
        pickup::Key source{g_pGameLevel,Level().Server,&ai().alife().objects(),static_cast<const CGameObject*>(&obj),static_cast<const CSE_Abstract*>(e),
            obj.ID(),e->m_tGraphID,bag,0,kind};
        source.host_ruck=std::make_shared<const pickup::HostRuck>(std::move(*roster));
        source.cop_gear_alias=kind==personal::Kind::echo&&obj.GetClassId()==xray::make_clsid("DET_SIMP")||
            (kind==personal::Kind::jacket&&obj.GetClassId()==xray::make_clsid("E_STLK  "));
        source.outfit=outfit;source.weapon=weapon;source.ammo=ammo;
        if(typed)source.cop_gear_alias=typed->alias;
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
// Reverse gift into the actual original actor0 inventory. The real stock
// public object must be created by the original factory/lifecycle, not
// promoted from the guest's protected plain private CSE.
namespace {
struct HostCreditRecipe {
    const char* section{};CLASS_ID cls{};
    std::optional<managed_supply::cartridge_recipe::Recipe> box;
    std::optional<managed_supply::jacket_native::Config> outfit;
    std::optional<managed_supply::echo_native::Config> echo;
    std::optional<managed_supply::pm_native::Config> carrier;
};
std::optional<HostCreditRecipe> host_credit_recipe(personal::Kind kind,const std::optional<personal::Item>& ammo,const std::optional<personal::Item>& gear){
    using namespace managed_supply;
    if(ammo&&gear)return {};
    if(gear){
        if(gear->kind!=kind||!remote_native_gift::public_equipment_row(*gear))return {};
        if(remote_native_gift::public_carrier_row(*gear)){
            const auto config=pm_native::config(*gear);
            const auto* section=pm_recipe::section_for(*gear);
            if(!config||!section||config->class_id==pm_native::direct_class(config->family)||
               !pm_native::context()||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return {};
            string_path file;if(!FS.exist(file,"$game_meshes$",(config->model+".ogf").c_str()))return {};
            return HostCreditRecipe{section,config->class_id,{},{},{},config};
        }
        if(kind==personal::Kind::jacket){
            const auto config=jacket_native::config(gear->native_outfit);
            const auto* section=jacket_recipe::section_for(gear->native_outfit);
            if(!config||!section||config->class_id!=xray::make_clsid("E_STLK  ")||!jacket_native::mesh_exists(*config))return {};
            return HostCreditRecipe{section,config->class_id,{},config,{}};
        }
        const auto config=echo_native::config();
        if(!config||config->class_id!=xray::make_clsid("DET_SIMP")||!echo_native::mesh_exists(*config)||!echo_native::world_loader_ready())return {};
        return HostCreditRecipe{echo_recipe::section,config->class_id,{},{},config};
    }
    if(ammo){
        if(ammo->kind!=kind||!remote_native_gift::public_ammo_row(*ammo))return {};
        const auto config=managed_supply::ammo_recipe::read(*ammo);
        if(!config||config->class_id!=xray::make_clsid("AMMO_S  "))return {};
        const auto* section=native_weapon::ammo_section(config->loaded);
        if(!section)return {};
        return HostCreditRecipe{section,config->class_id,config};
    }
    const auto recipe=resident_inventory::NativeSupply::private_recipe(kind);
    if(!managed_supply::world_drop::supported(kind)||!recipe||recipe->cls!=resident_inventory::NativeSupply::cop_food)return {};
    return HostCreditRecipe{recipe->section,recipe->cls,{}};
}
// Retail stock equipment may default to its native slot. The exact
// new public gift alone receives a strict ruck placement before the real
// Take. Existing slots are not altered and no Ruck callback may mutate a
// separate item or run unknown Lua. Other stock events remain untouched.
bool host_credit_gear_placement(const HostCreditRecipe& recipe){
    if(!recipe.outfit&&!recipe.echo&&!recipe.carrier)return true;
    if(!g_actor||!IsGameTypeSingle()||!g_actor->OXRMP_NoBoundCallback(GameObject::eItemToRuck))return false;
    auto& inv=g_actor->inventory();const auto slot=recipe.carrier?u16(recipe.carrier->native_slot):u16(recipe.outfit?OUTFIT_SLOT:DETECTOR_SLOT);
    if(slot<inv.FirstSlot()||slot>inv.LastSlot())return false;
    const auto* own=inv.ItemFromSlot(slot);
    return !own||(own->m_pInventory==&inv&&own->CurrPlace()==eItemPlaceSlot&&own->CurrSlot()==slot&&
        own->object().H_Parent()==g_actor&&std::count(inv.m_all.begin(),inv.m_all.end(),own)==1);
}
// The newly created public item has its own original CSE identity. Compare
// payload, never the guest's unrelated private NETID or legacy row kind.
bool host_credit_entity(CSE_ALifeItem& e,CSE_ALifeCreatureActor& actor,const HostCreditPlan& plan,const HostCreditRecipe& recipe){
    const auto& sim=ai().alife();
    if(!e.ID||e.ID==UINT16_MAX||e.ID_Parent!=0||e.owner!=actor.owner||!actor.owner||
       Level().Server->ID_to_entity(e.ID)!=&e||sim.objects().object(e.ID,true)!=&e||
       !e.m_bALifeControl||!e.m_bOnline||e.m_alife_simulator!=&sim||e.m_story_id!=INVALID_STORY_ID||
       e.m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e.m_tSpawnID!=ALife::_SPAWN_ID(-1)||
       e.ID_Phantom!=UINT16_MAX||e.RespawnTime||!e.children.empty()||!e.client_data.empty()||
       e.m_ini_string.size()||(e.m_ini_file&&!e.m_ini_file->sections().empty())||!e.m_upgrades.empty()||
       e.m_tClassID!=recipe.cls||!e.s_name.c_str()||std::strcmp(e.s_name.c_str(),recipe.section)||
       !e.name_replace()||!handoff::generated_name(recipe.section,e.name_replace(),e.ID)||
       !cop_box::no_story_or_treasure(e.ID))return false;
    const auto wear=plan.gear?personal::condition_float(*plan.gear):std::optional<float>{1.f};
    if(!wear||personal::condition_word(e.m_fCondition)!=personal::condition_word(*wear))return false;
    // Outfit UPDATE uses q8 wear while its initial STATE is an exact float.
    // The fresh stock factory must not append a quantized update.
    if(plan.gear&&e.s_flags.is(M_SPAWN_UPDATE))return false;
    if(recipe.carrier){
        const auto* w=dynamic_cast<const CSE_ALifeItemWeaponMagazined*>(&e);
        const auto& cfg=*recipe.carrier;
        return plan.gear&&w&&managed_supply::pm_native::entity_family(*w,cfg.family,false)&&
            !managed_supply::pm_native::entity_family(*w,cfg.family,true)&&w->a_elapsed==plan.gear->rounds&&
            managed_supply::pm_recipe::public_auxiliary_default(w->a_current)&&w->ammo_type==cfg.ammo.fmj_index&&
            w->wpn_state==CHUDState::eHidden&&!w->wpn_flags&&!w->m_bZoom&&!w->m_addon_flags.get()&&
            !w->a_elapsed_grenades.grenades_count&&!w->a_elapsed_grenades.grenades_type&&
            (!w->m_u8CurFireMode||w->m_u8CurFireMode==managed_supply::pm_recipe::mode_index(*plan.gear))&&
            w->m_fMass==cfg.weight&&w->m_dwCost==cfg.cost&&w->get_visual()&&normalize_model(w->get_visual())==cfg.model&&
            cop_equipment::ordinary(personal::Kind::weapon,e,cfg.family==native_weapon::Family::ak74);
    }
    if(recipe.outfit){
        const auto* outfit=dynamic_cast<const CSE_ALifeItemCustomOutfit*>(&e);
        return plan.gear&&outfit&&typeid(*outfit)!=typeid(CSE_ALifeItemCustomOutfit)&&
            outfit->m_ef_equipment_type==recipe.outfit->equipment&&outfit->m_fMass==recipe.outfit->weight&&
            outfit->m_dwCost==recipe.outfit->cost&&outfit->get_visual()&&normalize_model(outfit->get_visual())==recipe.outfit->model&&
            cop_equipment::ordinary(personal::Kind::jacket,e);
    }
    if(recipe.echo){
        const auto* detector=dynamic_cast<const CSE_ALifeItemDetector*>(&e);
        return plan.gear&&detector&&typeid(*detector)!=typeid(CSE_ALifeItemDetector)&&
            detector->m_ef_detector_type==1&&detector->m_fMass==recipe.echo->weight&&detector->m_dwCost==recipe.echo->cost&&
            detector->get_visual()&&normalize_model(detector->get_visual())==recipe.echo->model&&cop_equipment::ordinary(personal::Kind::echo,e);
    }
    if(recipe.box){
        const auto* ammo=dynamic_cast<const CSE_ALifeItemAmmo*>(&e);
        return plan.ammo&&ammo&&typeid(*ammo)!=typeid(CSE_ALifeItemAmmo)&&
            ammo->m_boxSize==recipe.box->box_size&&ammo->a_elapsed==plan.ammo->count&&
            ammo->m_fMass==recipe.box->box_weight&&ammo->m_dwCost==recipe.box->box_cost&&cop_equipment::ordinary(personal::Kind::ammo,e);
    }
    return !plan.ammo&&!plan.gear&&recipe.cls==resident_inventory::NativeSupply::cop_food&&cop_supply::ordinary(e)&&cop_box::no_treasure(e.ID);
}
struct HostTakeWitness {
    HostCreditPlan plan;const void* entity{};const void* object{};u16 id{};u32 spawned{};
    bool before{},after{},fault{},ruck_ready{};
};
std::optional<HostTakeWitness>& host_take_witness(){static std::optional<HostTakeWitness> value;return value;}
bool same_host_credit_plan(const HostCreditPlan& a,const HostCreditPlan& b){
    return a.scene==b.scene&&a.server==b.server&&a.registry==b.registry&&a.bag.same(b.bag)&&a.kind==b.kind&&a.before==b.before&&a.ammo==b.ammo&&a.gear==b.gear;
}
bool host_take_context(const HostTakeWitness& w){
    return w.plan.bag.alive()&&w.plan.before&&g_pGameLevel==w.plan.scene&&g_pGameLevel&&
        Level().Server==w.plan.server&&g_ai_space&&g_ai_space->get_alife()&&ai().alife().initialized()&&
        &ai().alife().objects()==w.plan.registry&&g_actor==w.plan.before->object;
}
}
void stock_host_credit_place_ruck(CActor& actor,CGameObject& object)noexcept{
    auto& witness=host_take_witness();
    if(!witness||witness->fault||!witness->plan.gear||&actor!=g_actor)return;
    try{
        auto& w=*witness;
        // The native direct-connect SendTo only queues its packet. The
        // original factory has already returned the exact public CSE/ID
        // before this GE_OWNERSHIP_TAKE is processed on the owner thread.
        if(!w.id||w.id!=object.ID())return;
        if(!host_take_context(w)||w.ruck_ready||w.before||!w.entity){w.fault=true;return;}
        auto* anchor=host_ruck_anchor();auto* entity=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(w.id));
        const auto recipe=host_credit_recipe(w.plan.kind,w.plan.ammo,w.plan.gear);
        auto* item=smart_cast<CInventoryItem*>(&object);const auto wear=personal::condition_float(*w.plan.gear);
        if(!recipe||!anchor||!entity||static_cast<const CSE_Abstract*>(entity)!=w.entity||!item||!wear||
           !host_credit_gear_placement(*recipe)||!host_credit_entity(*entity,*anchor,w.plan,*recipe)||
           !object.Local()||!object.getReady()||!object.is_spawned()||object.getDestroy()||
           Level().Objects.net_Find(w.id)!=&object||object.H_Parent()!=&actor||object.GetClassId()!=recipe->cls||
           !object.cNameSect().c_str()||std::strcmp(object.cNameSect().c_str(),recipe->section)||
           object.GetScriptBinderObject()||object.spawn_ini()||object.story_id()!=INVALID_STORY_ID||
           actor.OXRMP_StockMayAttach(shared_str(recipe->section))||item->m_pInventory||
           item->CurrPlace()!=eItemPlaceUndefined||item->CurrSlot()!=NO_ACTIVE_SLOT||item->Belt()||item->IsQuestItem()||
           item->is_helper_item()||item->has_any_upgrades()||personal::condition_word(item->GetCondition())!=personal::condition_word(*wear)){
            w.fault=true;return;
        }
        // Original strict_placement=true Take chooses its ordinary Ruck
        // branch, not auto-slot or the fallback's auto-ammo-unload. This
        // does not change any current item/slot/bag; new child only.
        item->m_ItemCurrPlace.type=eItemPlaceRuck;
        w.ruck_ready=true;
    }catch(...){witness->fault=true;}
}
void stock_host_credit_take_before(CGameObject& owner,CInventoryItem& item)noexcept{
    auto& witness=host_take_witness();
    if(!witness||witness->fault||&owner!=g_actor)return;
    try{
        auto& w=*witness;auto& object=item.object();const auto id=object.ID();
        if(!host_take_context(w)){w.fault=true;return;}
        if(pickup::retained(*w.plan.before,id))return; // previously carried native item, not this new factory credit
        if(w.id&&w.id!=id)return; // unrelated item; final complete host roster catches any actual change
        auto* anchor=host_ruck_anchor();auto* entity=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
        const auto recipe=host_credit_recipe(w.plan.kind,w.plan.ammo,w.plan.gear);
        if(!recipe||w.before||!anchor||!entity||entity!=ai().alife().objects().object(id,true)||entity->ID_Parent!=0||
           entity->owner!=anchor->owner||object.GetClassId()!=recipe->cls||
           !object.cNameSect().c_str()||std::strcmp(object.cNameSect().c_str(),recipe->section)||
           !entity->s_name.c_str()||std::strcmp(entity->s_name.c_str(),recipe->section)||
           g_actor->OXRMP_StockMayAttach(shared_str(recipe->section))||
           !owner.OXRMP_OriginalMedkitTakeCallback(recipe->cls)||
           !host_credit_entity(*entity,*anchor,w.plan,*recipe)){w.fault=true;return;}
        if(w.plan.ammo){
            auto* ammo=dynamic_cast<CWeaponAmmo*>(&object);auto* native=dynamic_cast<CSE_ALifeItemAmmo*>(entity);
            const auto observed=ammo&&native?managed_supply::LocalAmmo::loose_record(*ammo,*native):std::nullopt;
            if(!observed||!remote_native_gift::matches_public_ammo(*w.plan.ammo,*observed)){w.fault=true;return;}
        }
        if(w.plan.gear){
            const auto wear=personal::condition_float(*w.plan.gear);
            if(!wear||!w.ruck_ready||!host_credit_gear_placement(*recipe)||item.CurrPlace()!=eItemPlaceRuck||
               personal::condition_word(item.GetCondition())!=personal::condition_word(*wear)){w.fault=true;return;}
        }
        if(w.entity&&w.entity!=static_cast<const CSE_Abstract*>(entity)){w.fault=true;return;}
        w.id=id;w.entity=static_cast<const CSE_Abstract*>(entity);w.object=static_cast<const CGameObject*>(&object);
        w.spawned=object.spawn_time();w.before=true;
    }catch(...){witness->fault=true;}
}
void stock_host_credit_take_after(CGameObject& owner,CInventoryItem& item)noexcept{
    auto& witness=host_take_witness();if(!witness||witness->fault||&owner!=g_actor)return;
    try{
        auto& w=*witness;auto& object=item.object();
        if(w.id!=object.ID())return;
        if(!host_take_context(w)||!w.before||w.after||w.object!=static_cast<const CGameObject*>(&object)||
           w.spawned!=object.spawn_time()){w.fault=true;return;}
        w.after=true; // actual stock callback returned; native attach/ruck proof follows separately
    }catch(...){witness->fault=true;}
}
bool host_ruck_same(const pickup::HostRuck& a,const pickup::HostRuck& b){
    return pickup::valid_host_ruck(a)&&pickup::valid_host_ruck(b)&&a.object==b.object&&a.entity==b.entity&&
        a.spawned==b.spawned&&a.money==b.money&&a.server_money==b.server_money&&a.remaining==b.remaining;
}
std::optional<HostCreditPlan> prepare_host_supply_credit(CActor& sender,lifetime::Mark bag,personal::Kind kind,const std::optional<personal::Item>& ammo,const std::optional<personal::Item>& gear)noexcept{
    try{
        auto& witness=host_take_witness();
        if(witness&&!host_take_context(*witness))witness.reset();
        if(witness)return {}; // another exact public credit is unresolved
        if(!sync_context()||!host_ruck_write_available()||!reconcile_stock()||!bag.alive()||!g_actor||&sender==g_actor||!sender.g_Alive()||
           !psNET_direct_connect||!OnServer()||pickup::journal().blocked()||managed_supply::world_drop::journal().blocked()||
           managed_supply::npc_handoff::journal().blocked()||g_actor->Position().distance_to_sqr(sender.Position())>4.f)return {};
        for(const auto x:{g_actor->Position().x,g_actor->Position().y,g_actor->Position().z,
            sender.Position().x,sender.Position().y,sender.Position().z})if(!std::isfinite(x)||std::abs(x)>100000.f)return {};
        auto* anchor=host_ruck_anchor();const auto recipe=host_credit_recipe(kind,ammo,gear);
        if(!anchor||!recipe||!host_credit_gear_placement(*recipe)||g_actor->OXRMP_StockMayAttach(shared_str(recipe->section))||
           pSettings->line_exist(recipe->section,"story_id")||pSettings->line_exist(recipe->section,"custom_data")||
           pSettings->line_exist(recipe->section,"spawn_ini")||pSettings->line_exist(recipe->section,"script_binding")||
           !g_actor->OXRMP_OriginalMedkitTakeCallback(recipe->cls))return {};
        const auto roster=host_ruck_roster(*anchor,0,nullptr,true);if(!roster||roster->remaining.size()>=1025)return {};
        float item_weight=recipe->box?recipe->box->box_weight*(float(ammo->count)/float(recipe->box->box_size)):
            pSettings->r_float(recipe->section,"inv_weight");
        if(recipe->carrier){
            const auto& config=*recipe->carrier;float loaded_weight=0.f;
            for(unsigned n=0;n<gear->rounds;++n)loaded_weight+=config.cartridge.box_weight/float(config.cartridge.box_size);
            item_weight=config.weight+loaded_weight;
        }
        const auto weight=g_actor->inventory().TotalWeight()+item_weight;
        if(!std::isfinite(weight)||!std::isfinite(g_actor->MaxCarryWeight())||weight>g_actor->MaxCarryWeight())return {};
        return HostCreditPlan{g_pGameLevel,Level().Server,&ai().alife().objects(),bag,kind,
            std::make_shared<const pickup::HostRuck>(*roster),ammo,gear};
    }catch(...){return {};}
}
namespace {
// Original stock online-parent create(reg=false) + reprocess_spawn is
// the supported native two-stage creation path. Modify ONLY the exact
// already-carried stock item payload before original STATE_Write.
// The temporary factory object is NOT a registered public or carried child.
CSE_Abstract* spawn_host_gear(CALifeSimulator* owner,CSE_ALifeCreatureActor& actor,const HostCreditPlan& plan,const HostCreditRecipe& recipe){
    if(!plan.gear||!host_credit_gear_placement(recipe))return nullptr;
    const auto wear=personal::condition_float(*plan.gear);if(!wear)return nullptr;
    if(!recipe.carrier&&(!recipe.outfit||*wear==1.f))
        return CALifeSimulator__spawn_item2(owner,recipe.section,actor.o_Position,actor.m_tNodeID,actor.m_tGraphID,0);
    if(stock_spawn_owner(actor)!=owner||!actor.m_bOnline)return nullptr;
    auto* raw=CALifeSimulator__spawn_item3(owner,recipe.section,actor.o_Position,actor.m_tNodeID,actor.m_tGraphID,0,false);
    if(!raw||!raw->ID||raw->ID==UINT16_MAX||Level().Server->ID_to_entity(raw->ID)||
       ai().alife().objects().object(raw->ID,true)||Level().Objects.net_Find(raw->ID)||
       std::count(actor.children.begin(),actor.children.end(),raw->ID))return nullptr; // unproved factory state: shared recovery
    struct Temporary {
        xrServer& server;CSE_Abstract* object;
        ~Temporary(){if(object){server.FreeID(object->ID,0);F_entity_Destroy(object);}}
        CSE_Abstract* release()noexcept{auto* value=object;object=nullptr;return value;}
    } temp{*Level().Server,raw};
    auto* base=dynamic_cast<CSE_ALifeItem*>(raw);
    if(!base||base->m_tClassID!=recipe.cls||!base->s_name.c_str()||std::strcmp(base->s_name.c_str(),recipe.section)||
       base->ID_Parent!=0||base->owner||base->ID_Phantom!=UINT16_MAX||!base->children.empty()||
       base->m_story_id!=INVALID_STORY_ID||base->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||
       base->m_tSpawnID!=ALife::_SPAWN_ID(-1)||base->RespawnTime||base->m_ini_string.size()||
       (base->m_ini_file&&!base->m_ini_file->sections().empty())||!base->m_upgrades.empty()||
       base->m_fCondition!=1.f||base->s_flags.is(M_SPAWN_UPDATE))return nullptr;
    if(recipe.carrier){
        auto* w=dynamic_cast<CSE_ALifeItemWeaponMagazined*>(base);const auto& cfg=*recipe.carrier;
        if(!w||!managed_supply::pm_native::entity_family(*w,cfg.family,false)||
           managed_supply::pm_native::entity_family(*w,cfg.family,true)||w->a_elapsed!=cfg.capacity||
           w->wpn_flags||w->m_bZoom||w->m_addon_flags.get()||w->a_elapsed_grenades.grenades_count||
           w->a_elapsed_grenades.grenades_type||w->m_u8CurFireMode||w->m_fMass!=cfg.weight||w->m_dwCost!=cfg.cost||
           !w->get_visual()||normalize_model(w->get_visual())!=cfg.model)return nullptr;
        // Exact already-owned original magazine/condition only. The stock
        // STATE does not serialize arbitrary live mode or jam; admission
        // requires its authored initial mode, no mutable addons/secondary.
        w->a_current=0;w->a_elapsed=plan.gear->rounds;w->ammo_type=u8(cfg.ammo.fmj_index);w->wpn_state=CHUDState::eHidden;
    }else{
        const auto* outfit=dynamic_cast<const CSE_ALifeItemCustomOutfit*>(base);
        if(!recipe.outfit||!outfit||typeid(*outfit)==typeid(CSE_ALifeItemCustomOutfit)||
           outfit->m_ef_equipment_type!=recipe.outfit->equipment||outfit->m_fMass!=recipe.outfit->weight||
           outfit->m_dwCost!=recipe.outfit->cost||!outfit->get_visual()||normalize_model(outfit->get_visual())!=recipe.outfit->model)return nullptr;
    }
    base->m_fCondition=*wear;
    return reprocess_spawn(owner,temp.release()); // stock owns/destroys temporary once serialization starts
}
}
HostCreditBegin begin_host_supply_credit(CActor& sender,const HostCreditPlan& plan)noexcept{
    bool invoked=false;
    try{
        const auto prior=prepare_host_supply_credit(sender,plan.bag,plan.kind,plan.ammo,plan.gear);
        if(!prior||prior->scene!=plan.scene||prior->server!=plan.server||prior->registry!=plan.registry||!plan.before||
           !(prior->ammo==plan.ammo)||!(prior->gear==plan.gear)||!host_ruck_same(*prior->before,*plan.before))return {};
        const auto recipe=host_credit_recipe(plan.kind,plan.ammo,plan.gear);
        auto* actor=host_ruck_anchor();if(!recipe||!actor||!actor->m_bOnline||!g_ai_space->get_level_graph()||!g_ai_space->get_game_graph()||
           !ai().level_graph().valid_vertex_id(actor->m_tNodeID)||!ai().game_graph().valid_vertex_id(actor->m_tGraphID))return {};
        // This is the original stock alife():create implementation for
        // an online parent. It owns original factory constructor,
        // registration/on_spawn and Process_spawn with actual parent 0.
        // No arbitrary peer stock packet or new spawn handler.
        auto* spawn_owner=stock_spawn_owner(*actor);if(!spawn_owner)return {};
        auto& witness=host_take_witness();if(witness)return {};
        witness.emplace(HostTakeWitness{plan});
        invoked=true;
        // Original spawn_ammo serializes the exact nonempty partial box
        // count BEFORE Process_spawn, never a full box followed by a debit.
        auto* created=plan.gear?spawn_host_gear(spawn_owner,*actor,plan,*recipe):
            plan.ammo?CALifeSimulator__spawn_ammo(spawn_owner,recipe->section,actor->o_Position,actor->m_tNodeID,actor->m_tGraphID,0,plan.ammo->count):
            CALifeSimulator__spawn_item2(spawn_owner,recipe->section,actor->o_Position,actor->m_tNodeID,actor->m_tGraphID,0);
        auto* item=dynamic_cast<CSE_ALifeItem*>(created);
        if(!item||!host_credit_entity(*item,*actor,plan,*recipe))return {HostCreditStatus::recovery,{}};
        if(!witness||witness->fault||!same_host_credit_plan(witness->plan,plan)||
           (witness->id&&witness->id!=item->ID)||(witness->entity&&witness->entity!=static_cast<const CSE_Abstract*>(item)))
            return {HostCreditStatus::recovery,{}};
        witness->id=item->ID;witness->entity=static_cast<const CSE_Abstract*>(item);
        return {HostCreditStatus::waiting,HostCreditKey{plan,static_cast<const CSE_Abstract*>(item),item->ID,
            std::chrono::steady_clock::now()+std::chrono::seconds(8)}};
    }catch(...){return {invoked?HostCreditStatus::recovery:HostCreditStatus::denied,{}};}
}
HostCreditStatus poll_host_supply_credit(const HostCreditKey& k)noexcept{
    try{
        if(!k.plan.bag.alive()||!k.plan.before||!k.id||k.id==UINT16_MAX||!k.entity||
           std::chrono::steady_clock::now()>=k.deadline||!g_pGameLevel||g_pGameLevel!=k.plan.scene||
           Level().Server!=k.plan.server)return HostCreditStatus::recovery;
        const auto& witness=host_take_witness();
        if(!witness||witness->fault||!same_host_credit_plan(witness->plan,k.plan)||!host_take_context(*witness)||witness->id!=k.id||witness->entity!=k.entity)
            return HostCreditStatus::recovery;
        auto* actor=host_ruck_anchor();if(!actor||actor!=k.plan.before->entity||g_actor!=k.plan.before->object||
           g_actor->spawn_time()!=k.plan.before->spawned)return HostCreditStatus::recovery;
        auto* entity=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(k.id));const auto recipe=host_credit_recipe(k.plan.kind,k.plan.ammo,k.plan.gear);
        if(!recipe||!entity||static_cast<const CSE_Abstract*>(entity)!=k.entity||entity!=ai().alife().objects().object(k.id,true)||
           !host_credit_entity(*entity,*actor,k.plan,*recipe))return HostCreditStatus::recovery;
        // Never drain/process arbitrary stock events ourselves. The actual
        // native Level spawn/Take callback must settle on its usual frame.
        auto* object=smart_cast<CGameObject*>(Level().Objects.net_Find(k.id));
        if(!object||!witness->before||!witness->after)return HostCreditStatus::waiting;
        if(witness->object!=static_cast<const CGameObject*>(object)||witness->spawned!=object->spawn_time())return HostCreditStatus::recovery;
        auto* item=smart_cast<CInventoryItem*>(object);
        if(!item)return HostCreditStatus::recovery;
        if(!object->getReady()||!object->is_spawned()||!item->m_pInventory)return HostCreditStatus::waiting;
        if(!reconcile_stock())return HostCreditStatus::recovery;
        if(k.plan.ammo){
            const auto typed=host_ruck_typed(*item,*actor);
            if(!typed||typed->entity!=entity||!typed->alias||!typed->item.ammo||
               !remote_native_gift::matches_public_ammo(*k.plan.ammo,*typed->item.ammo))return HostCreditStatus::recovery;
        }else if(k.plan.gear){
            const auto wear=personal::condition_float(*k.plan.gear);
            if(!wear||!host_credit_gear_placement(*recipe))return HostCreditStatus::recovery;
            if(recipe->carrier){
                const auto typed=host_ruck_typed(*item,*actor);
                if(!typed||typed->entity!=entity||!typed->alias||!typed->item.weapon||
                   !remote_native_gift::matches_public_carrier(*k.plan.gear,*typed->item.weapon)||
                   !std::isfinite(g_actor->inventory().TotalWeight())||g_actor->inventory().TotalWeight()>g_actor->MaxCarryWeight())return HostCreditStatus::recovery;
            }else{
                auto* exact=recipe->outfit?host_ruck_outfit(*item,*actor,k.plan.gear->native_outfit,*wear):host_ruck_echo(*item,*actor);
                if(exact!=entity)return HostCreditStatus::recovery;
            }
        }else if(host_ruck_supply(*item,*actor,k.plan.kind)!=entity)return HostCreditStatus::recovery;
        const auto after=host_ruck_roster(*actor,k.id,static_cast<const CGameObject*>(object),false);
        if(!after||!host_ruck_same(*after,*k.plan.before))return HostCreditStatus::recovery;
        return HostCreditStatus::credited;
    }catch(...){return HostCreditStatus::recovery;}
}
bool finish_host_supply_credit(const HostCreditKey& k)noexcept{
    auto& witness=host_take_witness();
    if(poll_host_supply_credit(k)!=HostCreditStatus::credited||!witness)return false;
    witness.reset();return true;
}
#else
void stock_host_credit_place_ruck(CActor&,CGameObject&)noexcept{}
void stock_host_credit_take_before(CGameObject&,CInventoryItem&)noexcept{}
void stock_host_credit_take_after(CGameObject&,CInventoryItem&)noexcept{}
bool finish_host_supply_credit(const HostCreditKey&)noexcept{return false;}
std::optional<HostCreditPlan> prepare_host_supply_credit(CActor&,lifetime::Mark,personal::Kind,const std::optional<personal::Item>&,const std::optional<personal::Item>&)noexcept{return {};}
HostCreditBegin begin_host_supply_credit(CActor&,const HostCreditPlan&)noexcept{return {};}
HostCreditStatus poll_host_supply_credit(const HostCreditKey&)noexcept{return HostCreditStatus::recovery;}
std::optional<pickup::HostTransferItem> host_ruck_transfer_source(CInventoryItem&)noexcept{return {};}
std::optional<pickup::Key> begin_host_ruck_transfer(CInventoryItem&,CActor&,lifetime::Mark,personal::Kind,std::optional<personal::OutfitSection>,const std::optional<personal::Item>&,const std::optional<personal::Item>&)noexcept{return {};}
#endif
