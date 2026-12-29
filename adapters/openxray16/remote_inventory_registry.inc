// Actual authenticated remote inventory provider. This path does not use
// the loopback fixture's Runtime, environment opt-in or an observer bag.
// Every admitted action resolves the same live NativeReceipt, managed
// CActor, exact StockRuck child tickets and owner's immutable Handoff.
std::optional<checkpoint_transfer::NativeReceipt> remote_inventory_receipt(Row& r){
    if(!r.managed||!r.managed->remote_active||!remote_receipt_current(handle(r),r.lease,r.member,r.managed->exact))return {};
    const auto role=r.managed->role_life.mark();const auto& pending=r.managed->remote_active->pending;
    std::optional<checkpoint_transfer::NativeReceipt> found;
    for(const auto& receipt:endpoint_.checkpoint_native_host_receipts())if(receipt.live()&&
        receipt.side()==checkpoint_transfer::NativeSide::host&&receipt.link_lifetime().same(r.lease.control_lifetime())&&
        receipt.owner_lifetime().same(role)&&observer_action::same(receipt.member(),r.member)&&
        receipt.request_serial()==pending.request_serial()&&bootstrap::same(receipt.offer(),pending.offer())&&
        receipt.digest()==pending.digest()&&receipt.content_digest()==pending.content_digest()){
        if(found)return {};found=receipt;
    }
    return found;
}
bool remote_inventory_world(Row& r,bool require_frame=true)const{
    if(!remote_pending_mode_||(require_frame&&!frame_active_)||thread_!=std::this_thread::get_id()||!gate_ready()||
       !g_pGameLevel||&Level()!=scope_.scene||Level().Server!=&server_||!r.managed||!r.managed->remote_active||
       r.managed->closing||!r.participant||!r.managed->ruck||r.participant->ruck_!=r.managed->ruck.get())return false;
    const auto& active=*r.managed->remote_active;const auto writer=party_rollback::host_writer_scope();
    const auto authority=native::companion_authority();const auto load=managed_scripted_emission::native_load_serial();
    return active.world.valid()&&active.custody.owns(r.managed->role_life.mark())&&
        observer_action::same(active.durable.member.key,r.member)&&
        writer.valid()&&writer.epoch==active.world.epoch&&writer.actor==active.world.actor&&
        writer.level==active.durable.checkpoint.level&&writer.world==active.world.world&&
        authority.open()&&authority.endpoint==&endpoint_&&authority.session==scope_.session&&authority.world==scope_.world&&
        private_route_native::scene_serial(&Level())==active.world.scene_birth&&load==active.world.stock_load&&
        (!remote_fault_load_||load>remote_fault_load_);
}
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
// Exact attached active condition owner, not the partial read-only visual
// cohort. The outer Registry frame protects private row/Handoff lifetimes.
std::optional<std::vector<Endpoint::NativePartyMember>> remote_condition_members(){
    if(thread_!=std::this_thread::get_id()||!frame_active_||!remote_pending_mode_||!gate_ready()||!open()||staging_||
       !prepared_clients_exact()||Device.Paused()||g_bRendering||party_rollback::actions_blocked()||!party_rollback::native_custody_clear())return {};
    const auto party=endpoint_.checkpoint_native_condition_party();
    if(!party||party->empty()||party->size()>bootstrap::max_managed_guests||
       std::size_t(std::count_if(rows_.begin(),rows_.end(),[](const auto& row){return bool(row);}))!=party->size())return {};
    for(const auto& member:*party){
        Row* r=nullptr;for(auto& row:rows_)if(row&&row->lease.same_lifetime(member.lease)){
            if(r)return {};r=&*row;
        }
        if(!r||!r->actor||!observer_action::same(r->member,member.binding)||!r->managed||!r->managed->solved||
           !r->managed->story||!r->participant||!remote_inventory_world(*r)||!remote_inventory_receipt(*r)||
           !acknowledged_motion(handle(*r),member.lease,member.binding,r->managed->exact))return {};
    }
    return party;
}
Row* remote_condition_row(const Lease& lease){
    const auto party=remote_condition_members();if(!party)return nullptr;
    for(const auto& member:*party)if(member.lease.same_lifetime(lease))for(auto& slot:rows_)
        if(slot&&slot->lease.same_lifetime(lease)&&slot->managed&&slot->managed->remote_active){
            const auto h=handle(*slot);const auto exact=slot->managed->exact;const auto role=slot->managed->role_life.mark();
            const auto sample=solved_body_observation(h,lease,member.binding,exact);
            const auto motion=guest_story::native::verified_managed_motion_scope(*slot->managed->story,controller_witness(h,lease,member.binding));
            auto* r=find(h);if(!sample||!motion||!guest_story::same_owner_scope(*motion,exact)||!r||!r->managed||!r->participant||
               !r->participant->actor_||!r->participant->actor_->g_Alive()||!r->managed->solved||!r->managed->role_life.mark().same(role))return nullptr;
            const auto pose=native_observation(*r);const auto& solved=*r->managed->solved;
            if(!pose||!pose->body.health||guest_motion::living_health(r->participant->actor_->GetfHealth())!=std::optional<u16>{pose->body.health}||
               !(pose->body==sample->sample.body)||pose->pitch!=sample->sample.pitch||
               !(native_guest_actor::game_identity(*pose)==member.acknowledged.scope.identity)||
               sample->solved.role!=member.acknowledged.solved.role||sample->solved.step<member.acknowledged.solved.step||
               sample->solved.step!=solved.step||solved.step!=r->managed->applied_step)return nullptr;
            return r;
        }
    return nullptr;
}
#endif
bool remote_inventory_context()const{
    return !Device.Paused()&&!g_bRendering&&!Device.dwPrecacheFrame&&!staging_&&prepared_clients_exact()&&
        !managed_sleep::busy()&&!managed_clock_change::checkpoint_blocked()&&!party_rollback::actions_blocked()&&
        !pending_inventory::managed_checkpoint_faulted()&&!pending_inventory::managed_world_drop_blocked()&&party_rollback::native_custody_clear()
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        &&!typed_stock_quest::native::transaction_active()
#endif
        ;
}
std::optional<personal::State> remote_inventory_capture(Row& r,u64 step,bool require_frame=true){
    if(!remote_inventory_world(r,require_frame)||!remote_inventory_receipt(r)||!r.managed->started||!r.managed->held||
       !r.managed->story||r.managed->wound_capture_fault||r.managed->medkit_fault||!r.participant->checkpoint_resources_clear()||
       !r.participant->actor_||r.participant->actor_==g_actor||!r.participant->actor_->g_Alive()||!complete_supply_scene(r))return {};
    u64 physical{};if(!r.participant->body_native_exact(physical)||physical!=step||
       (r.managed->wound_known&&!r.participant->wound_clock_current(step)))return {};
    const auto state=r.managed->ruck->capture([&](const auto& e){return exact_supply(r,e);});
    auto& active=*r.managed->remote_active;
    if(!state||!pending_inventory::managed_checkpoint_state(*state)||
       !active.custody.snapshot_live(active.durable,r.managed->role_life.mark(),*state))return {};
    return state;
}
bool remote_inventory_ack(Row& r,const native_guest_action::Accepted& accepted,u64 step,bool solved){
    namespace nr=native_guest_role;
    if(!remote_inventory_world(r)||!remote_inventory_receipt(r)||!r.managed->exact.managed||!r.managed->solved||
       !accepted.lease().same_lifetime(r.lease)||!accepted.live(managed_action_now()))return false;
    const auto ack=endpoint_.native_guest_role_current(r.lease);const auto& req=accepted.request().ack;
    const auto& m=*r.managed;const auto& scope=*m.exact.managed;
    if(!ack||!nr::follows(req.scope,ack->scope)||req.sequence>ack->sequence||req.solved.role!=ack->solved.role||
       req.solved.step>ack->solved.step||ack->scope.identity.id!=m.exact.native_actor||
       ack->scope.identity.native_client!=m.exact.native_client||ack->scope.identity.birth!=scope.birth||
       ack->scope.identity.member!=r.member.player()||ack->scope.grant!=scope.grant||ack->scope.world!=m.exact.generation||
       !(ack->scope.token==r.lease.offer().token)||ack->solved.role!=scope.role||ack->solved.step>m.solved->step)return false;
    if(solved)return m.solved->step==step&&acknowledged_motion(handle(r),r.lease,r.member,m.exact);
    // On the next physical step the previous private solved ACK remains the
    // exact admission input; do not mint a new role before sampling HP.
    return m.solved->step==m.applied_step&&step>m.applied_step;
}
// Raw native inventories of other physical owners are independently read
// without advancing their physiology before their own frame. The exclusive
// transaction may not alter their real bags, resource identity or slots.
std::optional<std::vector<IndependentEquipmentPeer>> remote_inventory_peers(const Row& selected,u64 step){
    std::vector<IndependentEquipmentPeer> peers;peers.reserve(bootstrap::max_managed_guests);
    std::size_t active_count=0;
    for(auto& row:rows_)if(row){
        if(!row->managed||!row->managed->remote_active||!row->participant||!remote_inventory_world(*row)||
           !remote_inventory_receipt(*row)||!complete_supply_scene(*row)||!row->managed->ruck||
           row->managed->wound_capture_fault||row->managed->medkit_fault)return {};
        ++active_count;if(&*row==&selected)continue;
        const auto mark=row->managed->role_life.mark(),bag=row->managed->ruck->pickup_bag();
        u64 physical{};if(!row->participant->body_native_exact(physical)||physical!=step||!row->participant->checkpoint_resources_clear()||
           row->managed->remote_active->inventory_medkit||row->managed->remote_active->inventory_pickup||row->managed->remote_active->inventory_drop||row->managed->remote_active->inventory_receipt)return {};
        const auto exact=[&](const auto& e){return exact_supply(*row,e);};
        auto state=row->managed->ruck->capture_inventory(exact);
        if(state&&state->outfit)state->native_worn=row->managed->ruck->capture_worn_identity(exact);
        if(!state||(!state->outfit&&!pending_inventory::managed_state(*state))||
           (state->outfit&&(!state->native_worn||state->native_worn->logical!=state->outfit))||
           !row->managed->role_life.mark().same(mark)||!row->managed->ruck->pickup_bag().same(bag))return {};
        peers.push_back({row->lease,mark,bag,*state,row->participant->actor_->Visual(),row->participant->actor_->GetCForm()});
    }
    return active_count==peers.size()+1u&&active_count<=bootstrap::max_managed_guests?
        std::optional<std::vector<IndependentEquipmentPeer>>{std::move(peers)}:std::nullopt;
}
bool remote_inventory_new_writes_allowed()const{
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
    // New native stock mutation is refused for the exact shared-load vote
    // roster. Already-paid removal settlement and read-only capture still
    // run under their original lifetime and journal.
    if(endpoint_.checkpoint_native_load_vote_active())return false;
#endif
    return true;
}
bool remote_condition_mutation_ready(Row& r,const personal::State& state,u64 step){
    const auto& m=*r.managed;auto& p=*r.participant;
    return remote_inventory_context()&&remote_inventory_new_writes_allowed()&&m.wound_known&&m.metabolism_known&&m.psy_known&&state.wounds&&state.metabolism&&state.psy_health_bits&&
        !m.medkit.active()&&!m.medkit_request&&!m.drop_pending&&!m.independent_ground&&
        !m.projectiles.pending()&&!m.melee.pending()&&!m.zones.pending()&&!m.controller.zone_pull_pending()&&
        p.wound_clock_current(step)&&p.damage_wound_owner(p.committed_jacket())&&bool(state.native_worn)==bool(p.committed_jacket());
}
// Inventory mutations remain blocked while the original detector is in its
// separate stock slot. Its own exact inverse and genuine condition effects
// are independent of this ordinary action gate.
bool remote_inventory_mutation_ready(Row& r,const personal::State& state,u64 step){
    return !state.detector&&remote_condition_mutation_ready(r,state,step);
}
bool remote_echo_ready(Row& r,const personal::State& state,u64 step,bool equip){
    if(!remote_condition_mutation_ready(r,state,step)||state.outfit||state.native_worn||state.hand||
       !r.managed||!r.managed->remote_active||!r.managed->ruck||!r.participant||r.participant->wound_medicine_.active())return false;
    const auto& active=*r.managed->remote_active;
    if(active.host_menu_transfer||active.inventory_medkit||active.inventory_pickup||active.inventory_drop||active.inventory_receipt)return false;
    const auto role=r.managed->role_life.mark();
    return active.custody.echo_activation_source(role,state,equip)&&
        (!equip||managed_supply::echo_scan::provider_ready())&&r.managed->ruck->can_change_echo(state,equip,
            [&](const auto& e){return exact_supply(r,e);},[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);});
}
bool remote_medusa_belt_ready(Row& r,const personal::State& state,u64 step,bool equip){
    if(!remote_inventory_mutation_ready(r,state,step)||!state.native_worn||!r.managed||!r.managed->remote_active||!r.managed->ruck||
       !r.participant||!r.participant->committed_jacket()||r.participant->wound_medicine_.active()||GodMode())return false;
    const auto& active=*r.managed->remote_active;
    if(active.host_menu_transfer||active.host_credit||active.inventory_medkit||active.inventory_pickup||active.inventory_drop||active.inventory_receipt)return false;
    const auto role=r.managed->role_life.mark();
    return active.custody.medusa_belt_source(role,state,equip)&&r.managed->ruck->can_change_medusa_belt(state,equip,
        [&](const auto& e){return exact_supply(r,e);},[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);});
}
// Only an actually aimed and registered original mechanic may issue an
// owner-specific repair quote. A remote caption/ID, another mechanic, host
// open trade, hostile/closed contact, or ambiguous stock identity fails.
std::optional<stock_repair_native::Contact> remote_repair_contact(Row& r){
    if(!managed_pickup_origin(r)||!g_actor||!g_pGamePersistent||!Level().name().c_str()||
       !r.participant||!r.participant->actor_)return {};
    const auto area=std::string_view(Level().name().c_str());
    if(area!="zaton"&&area!="jupiter"&&area!="pripyat")return {};
    auto& a=*r.participant->actor_;auto* physics=a.character_physics_support();auto* mv=physics?physics->movement():nullptr;
    if(a.IsTalking()||a.IsTrading()||!a.cam_FirstEye()||a.cam_FirstEye()!=a.cam_Active()||!mv||mv->BoxID()>=3||
       !pSettings||!pSettings->line_exist("actor","camera_height_factor"))return {};
    Fvector extent;mv->Box().getsize(extent);const auto* raw=pSettings->r_string("actor","camera_height_factor");
    const auto height=raw?guest_actor::view_contract::height_config(raw,extent.y,cammera_into_collision_shift):std::nullopt;
    if(!height||pSettings->r_float("actor","camera_height_factor")!=height->factor)return {};
    namespace geom=resident::reach_geometry;geom::Eye eye;eye.origin=eye.foot=a.Position();eye.origin.y+=height->height;
    eye.direction=a.cam_FirstEye()->Direction();const auto len=eye.direction.magnitude();if(!std::isfinite(len)||len<.01f)return {};eye.direction.mul(1.f/len);
    collide::rq_result ray{};
    if(!Level().ObjectSpace.RayPick(eye.origin,eye.direction,3.f,collide::rqtBoth,ray,&a)||!ray.O||
       !std::isfinite(ray.range)||ray.range<0.f||ray.range>3.f)return {};
    auto* npc=smart_cast<CAI_Stalker*>(ray.O);
    if(!npc||typeid(*npc)!=typeid(CAI_Stalker)||!npc->cNameSect().c_str()||
       !npc->ID()||npc->ID()==UINT16_MAX||
       !npc->Local()||!npc->getReady()||!npc->is_spawned()||!npc->getEnabled()||npc->getDestroy()||npc->object_removed()||npc->H_Parent()||
       !npc->g_Alive()||!npc->IsTalkEnabled()||npc->IsTalking()||npc->IsTrading()||!npc->IsTradeEnabled()||!npc->SpecificCharacter().upgrade_mechanic()||
       Level().Objects.net_Find(npc->ID())!=npc||npc->Position().distance_to_sqr(a.Position())>4.f)return {};
    const auto* mechanic=stock_repair_native::mechanic_at(Level().name().c_str(),npc->cNameSect().c_str());
    const auto specific=npc->CharacterInfo().OXRMP_SpecificCharacterId();
    if(!mechanic||!specific.c_str()||std::strcmp(specific.c_str(),mechanic->section))return {};
    const auto relation=npc->tfGetRelationType(&a);if(relation!=ALife::eRelationTypeFriend&&relation!=ALife::eRelationTypeNeutral)return {};
    auto* local=server_.GetServerClient();auto* stock=dynamic_cast<const CSE_ALifeHumanStalker*>(server_.ID_to_entity(npc->ID()));
    const auto& sim=ai().alife();
    if(!local||!local->flags.bLocal||!local->flags.bConnected||server_.ID_to_client(local->ID)!=local||!stock||
       !campaign_native::host_world_row(stock,local,sim.objects().object(npc->ID(),true),ai().game_graph(),npc->ID(),npc->cNameSect().c_str(),npc->story_id(),Level().name().c_str())||
       stock->m_alife_simulator!=&sim||!stock->g_Alive()||stock->ID_Phantom!=UINT16_MAX||sim.graph().level().object(npc->ID(),true)!=stock||
       stock->o_Position.distance_to_sqr(npc->Position())>1.f||!npc->CharacterInfo().Profile().c_str()||
       std::strcmp(npc->CharacterInfo().Profile().c_str(),mechanic->section)||
       npc->Community()!=stock->m_community_index||npc->Rank()!=stock->CSE_ALifeTraderAbstract::m_rank||npc->Reputation()!=stock->m_reputation)return {};
    Fvector center;npc->Center(center);const auto* mesh=Level().ObjectSpace.GetStaticModel();
    if(!mesh||!geom::visible(*mesh,Level().ObjectSpace.GetBoundingVolume(),g_pGamePersistent->SpatialSpace,eye,npc->Position(),center,
       [&](ISpatial& row){auto* obj=row.dcast_GameObject();return obj!=npc&&obj!=&a&&resident::dynamic_walk::stock_blocker(row);}))return {};
    const auto identity=stock_registered_contact::review(*npc,*npc,*stock);if(!identity)return {};
    const auto discount=stock_repair_native::current_discount(*g_actor,*mechanic);if(!discount)return {};
    return stock_repair_native::Contact{static_cast<const CGameObject*>(npc),static_cast<const CSE_Abstract*>(stock),*identity,npc->ID(),npc->spawn_time(),mechanic->provider,*discount};
}
std::optional<stock_repair_native::Offer> remote_repair_offer(Row& r,const personal::State& prior,u64 step){
    if(!r.participant||!r.managed||!r.managed->ruck||!remote_inventory_mutation_ready(r,prior,step)||
       r.participant->wound_medicine_.active())return {};
    // Repair may retain the real native worn/held item, but not a pending
    // wound/gear transition or an unverified belt dose. All stock custody,
    // actual body and original condition clocks remain independently proved.
    if(prior.native_worn){
        const auto* armor=r.participant->committed_jacket();auto& stock=*r.managed->ruck;
        if(!armor||stock.exact_worn_jacket([&](const auto& e){return exact_supply(r,e);},
           [&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);})!=armor||
           (prior.belt&&stock.exact_active_medusa_belt()!=std::optional<u16>{prior.belt}))return {};
    }else if(prior.outfit||prior.belt)return {};
    const auto contact=remote_repair_contact(r);if(!contact)return {};
    const auto quote=r.managed->ruck->repair_quote(prior,contact->discount,contact->provider,[&](const auto& e){return exact_supply(r,e);},
        [&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);});
    return quote?std::optional<stock_repair_native::Offer>{stock_repair_native::Offer{*contact,*quote}}:std::nullopt;
}
void remote_repair_readiness(Row& r,const personal::State& prior,u64 step,native_guest_action::Outcome& value){
    auto& active=*r.managed->remote_active;
    if(!managed_pickup_origin(r)||prior.detector){
        active.repair_offer.reset();active.repair_probe_at=0;return;
    }
    const auto now=managed_action_now();
    if(!active.repair_probe_at||now<active.repair_probe_at||now-active.repair_probe_at>=350){
        const auto offered=remote_repair_offer(r,prior,step);
        if(!offered||!active.repair_offer||!(*offered==*active.repair_offer)){
            active.repair_offer.reset();
            if(offered&&active.box_edition!=UINT64_MAX){++active.box_edition;active.repair_offer=offered;}
        }
        active.repair_probe_at=now;
    }
    if(active.repair_offer&&native_repair::project(prior,active.repair_offer->quote))value.repair_quote=active.repair_offer->quote;
}
// Passive ordinary Echo/Jellyfish pickup uses the stock installed recipe
// and actual native actor origin. A working Echo is retained unchanged
// during the Jellyfish credit; unrelated active gear is still fenced.
bool remote_artifact_pickup_ready(Row& r,const personal::State& state,u64 step,personal::Kind kind){
    namespace wp=managed_supply::world_pickup;
    if((kind!=personal::Kind::echo&&kind!=personal::Kind::medusa)||state.outfit||state.native_worn||
       !remote_condition_mutation_ready(r,state,step)||!managed_pickup_origin(r)||!wp::project(state,kind))return false;
    const auto& active=*r.managed->remote_active;const auto role=r.managed->role_life.mark();
    if(active.host_menu_transfer||active.host_credit||active.inventory_medkit||active.inventory_pickup||active.inventory_drop||active.inventory_receipt)return false;
    if(kind==personal::Kind::echo){
        const auto recipe=managed_supply::echo_native::config();
        return !state.detector&&recipe&&managed_supply::echo_native::mesh_exists(*recipe)&&active.custody.echo_pickup_source(role,state);
    }
    const auto recipe=managed_supply::medusa_native::config();
    return recipe&&managed_supply::medusa_native::mesh_exists(*recipe)&&active.custody.medusa_pickup_source(role,state);
}
// Host-witnessed ordinary/typed private ruck acquisition while an actual
// native outfit remains equipped. The existing condition/ownership gate
// and real rig/table/child readbacks are prerequisites, not mutable gear
// permissions. An active Echo stays fenced by the ordinary action gate.
bool remote_ruck_pickup_ready(Row& r,const personal::State& state,u64 step){
    if(!remote_inventory_mutation_ready(r,state,step)||!managed_pickup_origin(r)||
       !r.participant||!r.managed||!r.managed->ruck)return false;
    if(!state.native_worn)return true;
    const auto* armor=r.participant->committed_jacket();
    auto& stock=*r.managed->ruck;
    return !r.participant->wound_medicine_.active()&&armor&&
        stock.exact_worn_jacket([&](const auto& e){return exact_supply(r,e);},
            [&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);})==armor&&
        (!state.belt||stock.exact_active_medusa_belt()==std::optional<u16>{state.belt});
}
// First exact admissible native child in the immutable sorted host offer.
// No guest-supplied NETID or claimed count. Duplicate reserve type/full
// private bag is skipped; an unavailable row cannot become another source.
const managed_supply::world_pickup::BoxChild* remote_typed_loot_choice(const ground_native::BoxOffer& offer,const personal::State& state,personal::Kind kind){
    namespace wp=managed_supply::world_pickup;
    for(const auto& row:offer.children)if(row.kind==kind&&row.native_item&&wp::valid_typed_child(row)&&
        wp::project_ruck_pickup(state,kind,kind==personal::Kind::weapon?row.native_item:std::nullopt,{},kind==personal::Kind::ammo?row.native_item:std::nullopt))return &row;
    return nullptr;
}
void remote_box_readiness(Row& r,const personal::State& actual,u64 step,native_guest_action::Outcome& value){
    namespace na=native_guest_action;namespace wp=managed_supply::world_pickup;
    auto& active=*r.managed->remote_active;
    if(!remote_ruck_pickup_ready(r,actual,step)||pending_inventory::managed_carry_units(actual)>=personal::capacity){
        active.box_offer.reset();active.box_probe_at=0;return;
    }
    const auto now=managed_action_now(); // bounded full native/Lua readback per role
    if(!active.box_probe_at||now<active.box_probe_at||now-active.box_probe_at>=200){
        const auto observed=ground_native::box_offer(*r.participant->actor_,true);
        if(!observed||!active.box_offer||!active.box_offer->same(*observed)){
            active.box_offer.reset();
            if(observed&&active.box_edition!=UINT64_MAX){++active.box_edition;active.box_offer=*observed;}
        }
        active.box_probe_at=now;
    }
    if(!active.box_offer||!active.box_edition)return;
    if(const auto* chosen=value.weapon_pickup_available?remote_typed_loot_choice(*active.box_offer,actual,personal::Kind::weapon):nullptr){
        value.box_weapon_available=true;
        value.box_weapon_section=chosen->native_item->native_weapon->section;
    }
    if(const auto* chosen=value.ammo_pickup_available?remote_typed_loot_choice(*active.box_offer,actual,personal::Kind::ammo):nullptr){
        value.box_ammo_available=true;value.box_ammo_type=*chosen->native_item->native_ammo;value.box_ammo_count=chosen->native_item->count;
    }
    if(std::any_of(active.box_offer->children.begin(),active.box_offer->children.end(),[](const auto& item){return item.kind==personal::Kind::echo;})&&
       remote_artifact_pickup_ready(r,actual,step,personal::Kind::echo))value.box_mask|=na::corpse_echo_bit;
    if(std::any_of(active.box_offer->children.begin(),active.box_offer->children.end(),[](const auto& item){return item.kind==personal::Kind::medusa;})&&
       remote_artifact_pickup_ready(r,actual,step,personal::Kind::medusa))value.box_mask|=na::corpse_medusa_bit;
    if(std::any_of(active.box_offer->children.begin(),active.box_offer->children.end(),[](const auto& item){return item.kind==personal::Kind::jacket;})){
        const auto sunrise=managed_supply::jacket_native::config(personal::OutfitSection::sunrise);
        if(sunrise&&managed_supply::jacket_native::mesh_exists(*sunrise)&&
           active.custody.sunrise_pickup_source(r.managed->role_life.mark(),actual)&&wp::project(actual,personal::Kind::jacket,{},personal::OutfitSection::sunrise))
            value.box_mask|=na::corpse_sunrise_bit;
    }
    for(const auto kind:resident_inventory::supplies){
        if(std::none_of(active.box_offer->children.begin(),active.box_offer->children.end(),[kind](const auto& item){return item.kind==kind;})||!wp::project_ruck_pickup(actual,kind))continue;
        if(kind==personal::Kind::medkit)value.capabilities|=na::take_box_medkit_cap;
        else if(kind==personal::Kind::bandage)value.capabilities|=na::take_box_bandage_cap;
        else for(unsigned n=0;n<na::extended_kinds.size();++n)if(na::extended_kinds[n]==kind)value.box_mask|=std::uint8_t(1u<<n);
    }
}
// A worn treatment is the exact current protected native outfit and
// complete child roster, not a way to relax the general passive bag gate.
// Exact active belt treatment preserves the independent pending artifact
// dose; an unknown condition or unproved stock armor remains closed.
bool remote_worn_medicine_ready(Row& r,const personal::State& state,u64 step,personal::Kind kind){
    if(!state.native_worn||state.detector||!r.managed||!r.managed->remote_active||!r.managed->ruck||
       !r.participant||!remote_inventory_mutation_ready(r,state,step)||(!state.belt&&r.managed->ruck->medusa_delta_pending()))return false;
    const auto role=r.managed->role_life.mark();auto& active=*r.managed->remote_active;
    const auto* armor=r.participant->committed_jacket();
    if(!armor||(state.belt?(!active.custody.belt_consumable_source(role,state)||
       r.managed->ruck->exact_active_medusa_belt()!=std::optional<u16>{state.belt}):!active.custody.worn_medicine_source(role,state))||
       r.managed->ruck->exact_worn_jacket([&](const auto& e){return exact_supply(r,e);},
          [&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);})!=armor)return false;
    const auto recipe=managed_medkit::installed_recipe(kind,true);
    return recipe&&(state.belt?(managed_supply::debit::project_belt_medicine(state,kind,1)&&managed_medkit::belt_medicine_recipe(kind,*recipe)):
       managed_supply::debit::project_worn_medicine(state,kind,1).has_value())&&
       (kind!=personal::Kind::bandage||(state.wounds&&!state.wounds->rows.empty()))&&
       r.participant->medkit_treatment_ready(*recipe,armor)&&managed_medkit::can_use(*recipe,r.participant->actor_->GetfHealth(),
          r.participant->actor_->conditions().GetMaxHealth(),state.wounds&&!state.wounds->rows.empty());
}
// Exact actual ordinary native food/antirad recipe and current personal
// condition. This is a read-only readiness probe; never debits stock.
bool remote_consumption_ready(Row& r,const personal::State& state,u64 step,personal::Kind kind){
    namespace debit=managed_supply::debit;
    if(!managed_consumable::supported(kind)||state.detector||
       !r.managed||!r.managed->ruck||!r.participant||!r.managed->metabolism_known||!state.metabolism||
       !remote_inventory_mutation_ready(r,state,step)||(!state.belt&&r.managed->ruck->medusa_delta_pending()))return false;
    const auto* armor=r.participant->committed_jacket();const auto role=r.managed->role_life.mark();
    const auto& custody=r.managed->remote_active->custody;
    if(bool(armor)!=bool(state.native_worn))return false;
    if(state.belt&&(!armor||!custody.belt_consumable_source(role,state)||
       r.managed->ruck->exact_active_medusa_belt()!=std::optional<u16>{state.belt}))return false;
    if(armor&&((!state.belt&&!custody.worn_medicine_source(role,state))||
       r.managed->ruck->exact_worn_jacket([&](const auto& e){return exact_supply(r,e);},
          [&](const auto& e,const auto& t,const auto& birth){return owned_supply(r,e,t,birth);})!=armor))return false;
    const auto recipe=managed_consumable::installed_recipe(kind);
    return recipe&&(state.belt?(managed_consumable::belt_consumable_recipe(*recipe)&&
        (kind==personal::Kind::antirad?debit::project_belt_antirad(state,kind,1):debit::project_belt_food(state,kind,1)).has_value()):
        (armor?debit::project_worn_consumable(state,kind,1):debit::project(state,kind,1)).has_value())&&
        r.participant->preview_metabolism_supply(step,*recipe,armor).has_value();
}
native_guest_action::Outcome remote_inventory_outcome(Row& r,const personal::State& actual,u64 step,native_guest_action::Status status){
    namespace na=native_guest_action;
    auto value=known_supply_outcome(status,actual,na::refresh_weapon_cap);
    // The authenticated remote lane always reports the exact full reserve
    // table, even when only the old legacy box exists. Older local OV
    // providers preserve their existing representation until V12 is used.
    if(value.weapon.known&&!value.weapon.reserves_known){
        value.weapon.reserves=na::reserve_counts(value.weapon);value.weapon.reserves_known=true;
        value.weapon.reserve=value.weapon.reserves[na::reserve_channel(value.weapon)];
    }
    if(remote_echo_ready(r,actual,step,!actual.detector)&&remote_inventory_peers(r,step))value.echo_activation_available=true;
    if(remote_inventory_peers(r,step)){
        value.echo_pickup_available=remote_artifact_pickup_ready(r,actual,step,personal::Kind::echo);
        value.medusa_pickup_available=remote_artifact_pickup_ready(r,actual,step,personal::Kind::medusa);
        value.medusa_belt_available=remote_medusa_belt_ready(r,actual,step,!actual.belt);
    }
    if(!remote_inventory_mutation_ready(r,actual,step)||!remote_inventory_peers(r,step))return na::valid(value)?value:na::Outcome{na::Status::recovery};
    const auto role=r.managed->role_life.mark();auto& active=*r.managed->remote_active;auto& p=*r.participant;
    const bool worn=actual.native_worn.has_value();
    if(!p.wound_medicine_.active()){
        if((!worn||active.custody.worn_pm_source(role,actual))&&
           (worn?managed_supply::hand::project_worn(actual,!actual.hand):managed_supply::hand::project(actual,!actual.hand)))
            value.capabilities|=actual.hand?na::holster_pm_cap:na::equip_pm_cap;
        value.jacket_activation_available=active.custody.jacket_activation_source(role,actual,!worn);
        // Original private PM and ammunition custody only; active armour
        // and unsupported stock weapon recipes remain unavailable.
        if(!worn&&managed_supply::reload::project(actual))value.capabilities|=na::reload_pm_cap;
        if(!worn&&managed_combat_ready(handle(r),r.lease,r.member,true,true))value.capabilities|=na::flight_pm_cap;
    }
    if(actual.belt||!r.managed->ruck->medusa_delta_pending())for(const auto kind:{personal::Kind::medkit,personal::Kind::bandage}){
        if(!managed_supply::world_drop::count_kind(actual,kind)||(kind==personal::Kind::bandage&&actual.wounds->rows.empty()))continue;
        const auto recipe=managed_medkit::installed_recipe(kind,true);
        if(worn?remote_worn_medicine_ready(r,actual,step,kind):
           (recipe&&p.medkit_treatment_ready(*recipe)&&managed_medkit::can_use(*recipe,p.actor_->GetfHealth(),
             p.actor_->conditions().GetMaxHealth(),!actual.wounds->rows.empty())))
            value.capabilities|=kind==personal::Kind::medkit?na::use_medkit_cap:na::use_bandage_cap;
    }
    for(unsigned n=0;n<na::extended_kinds.size();++n)
        if(remote_consumption_ready(r,actual,step,na::extended_kinds[n]))value.consume_mask|=na::consume_bit(na::consume_action(n));
    // Cheap capacity and original interaction-origin proof at each stamp;
    // exact detached native unit trial, eye ray and CSE removal on request.
    const bool ruck_pickup=remote_ruck_pickup_ready(r,actual,step);
    {
        // The very same independently audited native armor/belt and origin
        // permit ordinary ruck withdrawal, not removal of an active slot.
        const bool site=ruck_pickup&&managed_drop_site(r).has_value();const bool pickup=ruck_pickup;
        if(site&&!p.wound_medicine_.active())for(const auto kind:{personal::Kind::jacket,personal::Kind::echo}){
            const auto row=std::find_if(actual.items.begin(),actual.items.end(),[&](const auto& v){return v.kind==kind;});
            if(row==actual.items.end()||!managed_supply::world_drop::project_passive_gear_drop(actual,kind)||
                !ground_native::cop_gear_drop_ready(*row))continue;
            if(kind==personal::Kind::jacket)value.jacket_drop_available=true;
            else value.echo_drop_available=true;
        }
        for(const auto kind:resident_inventory::supplies){
            const auto recipe=resident_inventory::NativeSupply::private_recipe(kind);if(!recipe)continue;
            const bool can_drop=site&&!p.wound_medicine_.active()&&recipe->cls==resident_inventory::NativeSupply::cop_food&&bool(managed_supply::world_drop::project_ruck_drop(actual,kind));
            const bool can_pickup=pickup&&bool(managed_supply::world_pickup::project_ruck_pickup(actual,kind));
            if(kind==personal::Kind::medkit){if(can_drop)value.capabilities|=na::drop_medkit_cap;if(can_pickup)value.capabilities|=na::pickup_medkit_cap;}
            else if(kind==personal::Kind::bandage){if(can_drop)value.capabilities|=na::drop_bandage_cap;if(can_pickup)value.capabilities|=na::pickup_bandage_cap;}
            else if(can_drop||can_pickup){
                value.extended_mask|=na::extended_bit(na::extended_action(kind,true));
                if(can_drop)value.capabilities|=na::drop_extended_cap;
                if(can_pickup)value.capabilities|=na::pickup_extended_cap;
            }
        }
    }
    const auto sunrise=managed_supply::jacket_native::config(personal::OutfitSection::sunrise);
    const auto novice=managed_supply::jacket_native::config();
    value.jacket_pickup_available=!worn&&
        ((sunrise&&managed_supply::jacket_native::mesh_exists(*sunrise))||(novice&&managed_supply::jacket_native::mesh_exists(*novice)))&&
        active.custody.sunrise_pickup_source(role,actual)&&managed_pickup_origin(r)&&
        managed_supply::world_pickup::project(actual,personal::Kind::jacket).has_value();
    value.weapon_pickup_available=ruck_pickup&&na::weapon_count(value.weapon)<native_weapon::max_private_sidearms&&value.weapon.known&&
        pending_inventory::managed_carry_units(actual)<personal::capacity;
    value.ammo_pickup_available=ruck_pickup&&!actual.detector&&value.weapon.reserves_known&&
        na::reserve_boxes(value.weapon)<native_weapon::private_cartridges.size()&&pending_inventory::managed_carry_units(actual)<personal::capacity;
    value.weapon_cycle_available=!worn&&!p.wound_medicine_.active()&&bool(managed_supply::hand::project_cycle(actual));
    value.weapon_mode_available=!worn&&!p.wound_medicine_.active()&&r.managed->ruck->can_cycle_weapon_mode(actual,
        [&](const auto& e){return exact_supply(r,e);},[&](const auto& e,const auto& t,const auto& birth){return owned_supply(r,e,t,birth);});
    if(!p.wound_medicine_.active()){
        remote_box_readiness(r,actual,step,value);
        remote_repair_readiness(r,actual,step,value);
    }
    if(!active.inventory_medkit&&!active.inventory_drop&&!active.inventory_pickup&&!active.host_menu_transfer&&!active.host_credit&&managed_pickup_origin(r)){
        // The original Lua identity/marker witness is intentionally bounded.
        // On press, begin() re-borrows the exact current offered object.
        const auto now=managed_action_now();
        if(!active.shared_quest_probe_at||now<active.shared_quest_probe_at||now-active.shared_quest_probe_at>=200){
            const auto quest=stock_quest_pickup::offer(*r.participant->actor_);
            if(!quest||!active.shared_quest_offer||!active.shared_quest_offer->same(*quest)){
                active.shared_quest_offer.reset();
                if(quest&&active.box_edition!=UINT64_MAX){++active.box_edition;active.shared_quest_offer=*quest;}
            }
            active.shared_quest_probe_at=now;
        }
    }else{active.shared_quest_offer.reset();active.shared_quest_probe_at=0;}
    value.shared_quest_pickup_available=bool(active.shared_quest_offer);
    return na::valid(value)?value:na::Outcome{na::Status::recovery};
}
native_guest_action::Outcome remote_inventory_fault(Row& r){
    namespace na=native_guest_action;
    if(r.managed){
        (void)managed_supply::reload::journal().fault_after(r.managed->role_life.mark());
        r.managed->medkit_fault=true;r.managed->wound_capture_fault=true;
        const auto load=managed_scripted_emission::native_load_serial();remote_fault_load_=load?load:UINT64_MAX;
        party_rollback::managed_condition_fault(r.lease.offer().base.epoch,r.lease.offer().base.level,scope_.world,r.member.campaign(),r.managed->exact.world);
    }
    return {na::Status::recovery};
}
native_guest_action::Outcome remote_inventory_repair(Row& r,const personal::State& before,u64 step,const native_guest_action::Outcome& readiness){
    namespace na=native_guest_action;namespace gear=managed_supply::reload;
    const auto denied=remote_inventory_outcome(r,before,step,na::Status::denied);
    auto& active=*r.managed->remote_active;const auto offer=active.repair_offer;
    if(!offer||!readiness.repair_quote||!denied.repair_quote||!(offer->quote==*readiness.repair_quote)||!(offer->quote==*denied.repair_quote)||
       !remote_inventory_mutation_ready(r,before,step)||!remote_native_inventory::available(na::Verb::repair_passive,denied))return denied;
    const auto live=remote_repair_offer(r,before,step);const auto peers=remote_inventory_peers(r,step);
    if(!live||!(*live==*offer)||!peers)return denied;
    auto* stock=dynamic_cast<const CSE_ALifeCreatureActor*>(server_.ID_to_entity(0));
    auto* merchant=smart_cast<CAI_Stalker*>(Level().Objects.net_Find(offer->contact.id));
    auto* npc=dynamic_cast<const CSE_ALifeHumanStalker*>(server_.ID_to_entity(offer->contact.id));
    if(!stock||!merchant||!npc||static_cast<const CGameObject*>(merchant)!=offer->contact.object||
       static_cast<const CSE_Abstract*>(npc)!=offer->contact.entity||!g_actor||g_actor->get_money()!=stock->m_dwMoney||
       merchant->get_money()!=npc->m_dwMoney)return denied;
    const auto host_money=stock->m_dwMoney,npc_money=npc->m_dwMoney;
    const auto role=r.managed->role_life.mark();auto& bag=*r.managed->ruck;const auto birth=bag.pickup_bag();
    auto& participant=*r.participant;auto* visual=participant.actor_->Visual();auto* form=participant.actor_->GetCForm();
    const auto exact=[&](const auto& e){return exact_supply(r,e);};
    const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
    const auto source=bag.private_bag_edition(before,exact,owned);if(!source)return denied;
    // Independently compare the same exact native child birth/precise OH
    // data before and after repair. No replacement can masquerade as a
    // repaired object, even if its displayed row and ID are identical.
    auto expected_source=*source;
    const auto target=std::find_if(expected_source.image.rows.begin(),expected_source.image.rows.end(),
        [&](const auto& row){return row.id==offer->quote.logical;});
    if(target==expected_source.image.rows.end()||!native_repair::matches(offer->quote,*target,source->image.money)||
       !(target->kind==personal::Kind::jacket?personal::exact_jacket_condition(*target,1.f):personal::exact_pm_condition(*target,1.f)))return denied;
    expected_source.image.money=offer->quote.money-offer->quote.price;
    if(!expected_source.valid()||!gear::journal().begin(role))return denied;
    try{
        const auto result=bag.repair_passive(before,offer->quote,offer->contact.discount,exact,owned);
        const auto others=remote_inventory_peers(r,step);
        if((result.status!=gear::Status::applied&&result.status!=gear::Status::denied)||!result.state||!gear::journal().owns(role)||!bag.pickup_bag().same(birth)||
           !complete_supply_scene(r)||!r.managed->role_life.mark().same(role)||!others||!same_independent_equipment_peers(*peers,*others)||
           participant.actor_->Visual()!=visual||participant.actor_->GetCForm()!=form||server_.ID_to_entity(0)!=stock||!g_actor||g_actor->get_money()!=host_money||stock->m_dwMoney!=host_money||
           Level().Objects.net_Find(offer->contact.id)!=merchant||server_.ID_to_entity(offer->contact.id)!=npc||
           merchant->get_money()!=npc_money||npc->m_dwMoney!=npc_money)return remote_inventory_fault(r);
        const auto unit_proof=bag.private_bag_edition(*result.state,exact,owned);
        if(!unit_proof||!(result.status==gear::Status::applied?expected_source.same(*unit_proof):source->same(*unit_proof)))return remote_inventory_fault(r);
        if(result.status==gear::Status::applied&&!active.custody.note_repair(role,before,offer->quote,*result.state))return remote_inventory_fault(r);
        const auto after=remote_inventory_capture(r,step);
        if(!after||!(*after==*result.state)||(result.status==gear::Status::denied&&!(*after==before))||!gear::journal().finish(role))return remote_inventory_fault(r);
        if(result.status==gear::Status::denied)return remote_inventory_outcome(r,before,step,na::Status::denied);
        active.repair_offer.reset();active.repair_probe_at=0;
        auto reply=remote_inventory_outcome(r,*after,step,na::Status::applied);
        reply.native_repair_paid=offer->quote;reply.repair_money_after=*after->money;
        return na::matches_verb(na::Verb::repair_passive,reply)?reply:remote_inventory_fault(r);
    }catch(...){return remote_inventory_fault(r);}
}
// Reuse the same native stock jacket slot/retained original skin inverse
// and complete readback as the local provider. The remote Handoff is the
// owner, never the loopback pending_inventory Runtime.
managed_supply::reload::Outcome remote_jacket_slot(Row& r,const personal::State& before,bool equip,u64 step){
    namespace gear=managed_supply::reload;
    auto& m=*r.managed;auto& p=*r.participant;auto& stock=*m.ruck;const auto role=m.role_life.mark();
    if(!gear::journal().owns(role)||!m.remote_active->custody.jacket_activation_source(role,before,equip))return {gear::Status::denied,before};
    const auto source=[&](const auto& e){return exact_supply(r,e);};
    const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
    const auto prior=stock.capture(source);if(!prior||!(*prior==before)||!p.wound_clock_current(step))return {gear::Status::recovery,{}};
    auto projected=before;bool inverse_fault=false,applied=false;
    if(equip){
        applied=stock.visit_passive_jacket(source,owned,[&](auto& jacket,const auto& child,u16 logical,const auto& slot){
            return p.jacket_skin_preflight(jacket,child,logical,slot,inverse_fault,[&](const personal::NativeWornOutfit& identity){
                if(!gear::journal().owns(role)||!complete_supply_scene(r)||stock.exact_worn_jacket(source,owned)!=&jacket||!p.wound_clock_current(step))return false;
                auto actual=stock.capture_inventory(source);const auto wounds=p.capture_wounds(step,&jacket);
                const auto metabolism=p.capture_metabolism(step,&jacket);const auto psyche=p.capture_psy(step,&jacket);const auto survival=profile_survival(r);const auto clock=stock.capture_medusa_clock();
                auto item=std::find_if(projected.items.begin(),projected.items.end(),[&](const auto& i){return i.id==logical&&i.kind==personal::Kind::jacket;});
                if(!actual||!wounds||!metabolism||!psyche||!survival||!clock||item==projected.items.end()||
                   personal::condition_word(jacket.GetCondition())!=identity.condition_bits||!personal::exact_jacket_condition(*item,jacket.GetCondition()))return false;
                projected.outfit=logical;projected.native_worn=identity;
                auto native=std::find_if(actual->items.begin(),actual->items.end(),[&](const auto& i){return i.id==logical&&i.kind==personal::Kind::jacket;});
                if(native==actual->items.end()||!personal::exact_jacket_condition(*native,jacket.GetCondition()))return false;
                actual->native_worn=identity;actual->wounds=*wounds;actual->metabolism=*metabolism;actual->psy_health_bits=*psyche;actual->survival=*survival;actual->medusa_clock=*clock;
                return *actual==projected&&pending_inventory::managed_worn_checkpoint_state(*actual);
            },true);
        },true,role);
    }else{
        projected.outfit=0;projected.native_worn.reset();
        applied=stock.visit_worn_jacket(source,owned,[&](auto& jacket,const auto& child,u16 logical,const auto& slot){
            return p.jacket_skin_remove(jacket,child,logical,slot,inverse_fault,[&]{
                const auto actual=stock.capture(source);return actual&&*actual==projected&&complete_supply_scene(r)&&gear::journal().owns(role);
            });
        },role);
    }
    const auto after=stock.capture(source);
    if(inverse_fault||!after||!complete_supply_scene(r)||!gear::journal().owns(role))return {gear::Status::recovery,{}};
    if(!applied)return *after==before?gear::Outcome{gear::Status::denied,after}:gear::Outcome{gear::Status::recovery,{}};
    if(!(*after==projected)||!m.remote_active->custody.note_jacket_activation(role,before,*after,equip))return {gear::Status::recovery,{}};
    return {gear::Status::applied,after};
}
managed_supply::reload::Outcome remote_echo_slot(Row& r,const personal::State& before,bool equip,u64 step){
    namespace gear=managed_supply::reload;
    auto& m=*r.managed;auto& active=*m.remote_active;const auto role=m.role_life.mark();
    // The global journal is intentionally already active. Recheck the
    // exact selected private slot/owner, not the ordinary idle-action gate
    // which must reject any active journal.
    const auto actual=[&](const auto& e){return exact_supply(r,e);};
    const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
    if(!gear::journal().owns(role)||!active.custody.echo_activation_source(role,before,equip)||
       !complete_supply_scene(r)||!r.participant->wound_clock_current(step)||
       (equip&&!managed_supply::echo_scan::provider_ready())||!m.ruck->can_change_echo(before,equip,actual,owned))return {gear::Status::denied,before};
    const auto projected=managed_supply::echo_active::project(before,equip);
    if(!projected)return {gear::Status::denied,before};
    const auto result=m.ruck->set_carried_echo_active(before,equip,actual,owned);
    if(!gear::journal().owns(role)||!m.role_life.mark().same(role)||!complete_supply_scene(r)||
       !result.state||result.status==gear::Status::recovery)return {gear::Status::recovery,{}};
    // Actual stock detector slot and native working state are read back by
    // StockRuck. Settle the durable owner marker before the next Handoff read.
    if(result.status==gear::Status::applied&&(!(*result.state==*projected)||
       !active.custody.note_echo_activation(role,before,*result.state,equip)))return {gear::Status::recovery,{}};
    if(result.status==gear::Status::denied&&!(*result.state==before))return {gear::Status::recovery,{}};
    return result;
}
managed_supply::reload::Outcome remote_medusa_belt_slot(Row& r,const personal::State& before,bool equip,u64 step){
    namespace gear=managed_supply::reload;
    auto& m=*r.managed;auto& active=*m.remote_active;const auto role=m.role_life.mark();
    const auto actual=[&](const auto& e){return exact_supply(r,e);};
    const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
    if(!gear::journal().owns(role)||!active.custody.medusa_belt_source(role,before,equip)||
       !complete_supply_scene(r)||!r.participant->wound_clock_current(step)||
       !m.ruck->can_change_medusa_belt(before,equip,actual,owned))return {gear::Status::denied,before};
    const auto result=m.ruck->set_medusa_belt(before,equip,actual,owned);
    if(!gear::journal().owns(role)||!m.role_life.mark().same(role)||!complete_supply_scene(r)||
       !result.state||result.status==gear::Status::recovery)return {gear::Status::recovery,{}};
    if(result.status==gear::Status::applied&&!active.custody.note_medusa_belt(role,before,*result.state,equip))return {gear::Status::recovery,{}};
    if(result.status==gear::Status::denied&&!(*result.state==before))return {gear::Status::recovery,{}};
    return result;
}
native_guest_action::Outcome remote_inventory_gear(Row& r,const personal::State& before,u64 step,native_guest_action::Verb verb){
    namespace na=native_guest_action;namespace gear=managed_supply::reload;
    auto denied=remote_inventory_outcome(r,before,step,na::Status::denied);
    const bool echo=na::echo_active_verb(verb),echo_equip=verb==na::Verb::activate_echo;
    const bool belt=na::medusa_belt_verb(verb),belt_equip=verb==na::Verb::belt_medusa;
    if(!remote_native_inventory::available(verb,denied)||
       (belt?!remote_medusa_belt_ready(r,before,step,belt_equip):echo?!remote_echo_ready(r,before,step,echo_equip):!remote_inventory_mutation_ready(r,before,step)))return denied;
    const auto peers=remote_inventory_peers(r,step);if(!peers)return denied;
    const auto role=r.managed->role_life.mark();const auto bag=r.managed->ruck->pickup_bag();
    const bool jacket=na::jacket_active_verb(verb),equip=verb==na::Verb::activate_jacket||verb==na::Verb::equip_pm;
    const bool reload=verb==na::Verb::reload_pm,cycle=verb==na::Verb::cycle_weapon,mode=na::weapon_mode_verb(verb);
    if(!belt&&!echo&&!jacket&&!reload&&!cycle&&!mode&&verb!=na::Verb::equip_pm&&verb!=na::Verb::holster_pm)return denied;
    if((reload||cycle||mode)&&before.native_worn)return denied;
    const auto prior=remote_inventory_capture(r,step);if(!prior||!(*prior==before)||!gear::journal().begin(role))return denied;
    try{
        auto& stock=*r.managed->ruck;auto* visual=r.participant->actor_->Visual();auto* form=r.participant->actor_->GetCForm();
        const auto result=belt?remote_medusa_belt_slot(r,before,belt_equip,step):echo?remote_echo_slot(r,before,echo_equip,step):jacket?remote_jacket_slot(r,before,equip,step):mode?stock.cycle_carried_weapon_mode(before,
            [&](const auto& e){return exact_supply(r,e);},[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);}):cycle?stock.cycle_carried_weapon(before,
            [&](const auto& e){return exact_supply(r,e);},[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);}):reload?stock.reload_carried_pm(before,
            [&](const auto& e){return exact_supply(r,e);},[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);},
            [&](auto& e,const auto& t){return remove_supply(r,e,t);}):stock.set_carried_pm_hand(before,equip,
            [&](const auto& e){return exact_supply(r,e);},[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);});
        if(result.status==gear::Status::recovery||!result.state||!gear::journal().owns(role)||!r.managed->role_life.mark().same(role)||
           !r.managed->ruck->pickup_bag().same(bag)||(!jacket&&(r.participant->actor_->Visual()!=visual||r.participant->actor_->GetCForm()!=form)))return remote_inventory_fault(r);
        if(mode&&result.status==gear::Status::applied&&!r.managed->remote_active->custody.note_weapon_mode(role,before,*result.state))return remote_inventory_fault(r);
        const auto after=remote_inventory_capture(r,step);const auto others=remote_inventory_peers(r,step);
        if(!after||!(*after==*result.state)||!others||!same_independent_equipment_peers(*peers,*others)||
           (result.status==gear::Status::denied&&!(*after==before))||!gear::journal().finish(role))return remote_inventory_fault(r);
        if(result.status==gear::Status::denied)return remote_inventory_outcome(r,*after,step,na::Status::denied);
        auto reply=remote_inventory_outcome(r,*after,step,na::Status::applied);
        if(jacket){reply.native_jacket_activate=equip;reply.native_jacket_deactivate=!equip;}
        else if(belt){reply.native_medusa_belt=belt_equip;reply.native_medusa_unbelt=!belt_equip;}
        else if(echo){reply.native_echo_activate=echo_equip;reply.native_echo_deactivate=!echo_equip;}
        else{if(cycle)reply.native_weapon_cycle=true;if(mode)reply.native_weapon_mode=true;if(!na::weapon_follows(verb,denied,reply))return remote_inventory_fault(r);}
        if(!na::matches_verb(verb,reply))return remote_inventory_fault(r);
        if(reload)r.participant->note_paid_pm(step,true,denied.weapon.rounds==0);
        return reply;
    }catch(...){return remote_inventory_fault(r);}
}
// Genuine remote role one-shot: reuse the existing stock projectile
// receiver, not a local hit or synthetic inventory change. The per-owner
// whole private bag and its independent peer bags must all settle exactly.
native_guest_action::Outcome remote_pm_discharge(Row& r,const personal::State& before,u64 step,
        const native_guest_action::Accepted& accepted){
    namespace na=native_guest_action;
    const auto denied=remote_inventory_outcome(r,before,step,na::Status::denied);
    if(before.native_worn||!accepted.allows_flight()||!remote_inventory_ack(r,accepted,step,true)||
       !remote_native_inventory::available(na::Verb::fire_pm_flight,denied)||
       !remote_inventory_mutation_ready(r,before,step))return denied;
    const auto peers=remote_inventory_peers(r,step);if(!peers)return denied;
    const auto h=handle(r);const auto lease=r.lease;const auto member=r.member;const auto exact=r.managed->exact;
    const auto role=r.managed->role_life.mark();const auto bag=r.managed->ruck->pickup_bag();
    const auto result=consume_managed_discharge(h,lease,member,exact,accepted,before,true);
    auto* row=find(h);
    if(row!=&r||!row->managed||!row->managed->role_life.mark().same(role))return {na::Status::recovery};
    if(result.status==na::Status::recovery)return remote_inventory_fault(r);
    const auto after=remote_inventory_capture(r,step);const auto others=remote_inventory_peers(r,step);
    if(!after||!others||!same_independent_equipment_peers(*peers,*others)||!r.managed->ruck->pickup_bag().same(bag))return remote_inventory_fault(r);
    if(result.status==na::Status::denied)return *after==before?remote_inventory_outcome(r,*after,step,na::Status::denied):remote_inventory_fault(r);
    if(result.status!=na::Status::applied||!result.native_discharge)return remote_inventory_fault(r);
    auto value=remote_inventory_outcome(r,*after,step,na::Status::applied);
    value.native_discharge=result.native_discharge;value.native_discharge_flight=result.native_discharge_flight;
    if(!na::weapon_follows(accepted.request().verb,denied,value)||!na::matches_verb(accepted.request().verb,value))return remote_inventory_fault(r);
    r.participant->note_paid_pm(step,false,false);
    return value;
}
// Host chose the recipient through the ORIGINAL stock inventory context
// menu. Require both real native body and a clear actual two-metre path;
// do not consult a rendered peer marker or accept a remote target ID.
bool remote_host_transfer_target(Row& r,u64 step,bool require_frame,personal::Kind kind,std::optional<personal::OutfitSection> outfit,const std::optional<personal::Item>& weapon,const std::optional<personal::Item>& ammo){
    if(!managed_supply::world_pickup::host_transfer_supported(kind)||!managed_supply::world_pickup::valid_host_transfer_outfit(kind,outfit)||!managed_supply::world_pickup::valid_host_transfer_item({kind,outfit,weapon,ammo})||!remote_inventory_context()||!g_actor||!r.participant||!r.participant->actor_||!r.managed||!r.managed->remote_active||
       !acknowledged_motion(handle(r),r.lease,r.member,r.managed->exact))return false;
    auto& active=*r.managed->remote_active;if(active.inventory_medkit||active.inventory_pickup||active.inventory_drop||active.inventory_receipt)return false;
    const auto state=remote_inventory_capture(r,step,require_frame);
    if(!state||(state->native_worn&&(!managed_supply::world_pickup::closed_ruck_pickup(kind)||!remote_ruck_pickup_ready(r,*state,step)))||
       ((kind==personal::Kind::echo||kind==personal::Kind::medusa)?!remote_artifact_pickup_ready(r,*state,step,kind):!remote_inventory_mutation_ready(r,*state,step)))return false;
    if(kind==personal::Kind::jacket){
        const auto recipe=managed_supply::jacket_native::config(outfit);
        if(!recipe||!managed_supply::jacket_native::mesh_exists(*recipe)||
           !active.custody.sunrise_pickup_source(r.managed->role_life.mark(),*state))return false;
    }
    const auto projected=managed_supply::world_pickup::project_ruck_pickup(*state,kind,weapon,outfit,ammo);
    if(!projected||!active.custody.gift_condition_continuity(*projected)||!managed_pickup_origin(r))return false;
    auto* target=r.participant->actor_;auto* camera=g_actor->cam_FirstEye();
    if(target==g_actor||!camera||g_actor->cam_Active()!=camera||!g_pGamePersistent||!Level().ObjectSpace.GetStaticModel())return false;
    namespace reach=resident::reach_geometry;reach::Eye eye;eye.foot=g_actor->Position();eye.origin=camera->Position();
    Fvector point;target->Center(point);eye.direction.sub(point,eye.origin);
    const auto length=eye.direction.magnitude();if(!std::isfinite(length)||length<.025f)return false;eye.direction.mul(1.f/length);
    return reach::visible(*Level().ObjectSpace.GetStaticModel(),Level().ObjectSpace.GetBoundingVolume(),g_pGamePersistent->SpatialSpace,eye,target->Position(),point,
        [&](ISpatial& row){const auto* object=row.dcast_GameObject();return object!=target&&object!=g_actor&&resident::dynamic_walk::stock_blocker(row);});
}
void remote_host_transfer_notice(bool ru,bool complete){
    native::talk_local(complete?journal_view::tr(ru,"Item transferred to player.",u8"Предмет передан игроку."):
                                journal_view::tr(ru,"Transfer unavailable. Item not moved.",u8"Передача недоступна. Предмет не перемещён."));
}
void remote_host_transfer_fault_notice(bool ru){
    native::talk_local(journal_view::tr(ru,"Transfer interrupted. Restore the shared checkpoint.",u8"Передача прервана. Восстановите общее сохранение."));
}
void remote_host_transfer_begin(Row& r,u64 step){
    namespace wp=managed_supply::world_pickup;
    auto& active=*r.managed->remote_active;if(!active.host_menu_transfer)return;
    const auto intent=*active.host_menu_transfer;active.host_menu_transfer.reset();
    const auto deny=[&]{remote_host_transfer_notice(intent.russian,false);};
    if(managed_action_now()>intent.expires||!r.managed->role_life.mark().same(intent.role)||!r.managed->ruck->pickup_bag().same(intent.bag)||
       endpoint_.checkpoint_native_member_slot(r.lease,r.member)!=std::optional<std::uint8_t>{intent.slot}||
       !remote_host_transfer_target(r,step,true,intent.kind,intent.outfit,intent.weapon,intent.ammo)||!remote_inventory_peers(r,step)){deny();return;}
    auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(intent.item));auto* item=obj?smart_cast<CInventoryItem*>(obj):nullptr;
    const auto before=remote_inventory_capture(r,step);auto& bag=*r.managed->ruck;
    const auto outfit=intent.outfit;
    if(!obj||!item||obj->spawn_time()!=intent.spawned||!native::handoff_same_item(intent.item,intent.cookie)||!before||
       ground_native::host_ruck_transfer_source(*item)!=std::optional<wp::HostTransferItem>{wp::HostTransferItem{intent.kind,outfit,intent.weapon,intent.ammo}}||!bag.can_pickup(*before,[&](const auto& e){return exact_supply(r,e);},intent.kind,intent.weapon,outfit,intent.ammo)){deny();return;}
    try{
        const auto key=ground_native::begin_host_ruck_transfer(*item,*r.participant->actor_,intent.bag,intent.kind,outfit,intent.weapon,intent.ammo);
        if(!key){if(!wp::journal().blocked()){deny();return;}wp::journal().fail();remote_host_transfer_fault_notice(intent.russian);(void)remote_inventory_fault(r);return;}
        if(!key->host_ruck||key->kind!=intent.kind||key->outfit!=outfit||!(key->weapon==intent.weapon)||!(key->ammo==intent.ammo)||!key->bag.same(intent.bag)||key->id!=intent.item){wp::journal().fail();remote_host_transfer_fault_notice(intent.russian);(void)remote_inventory_fault(r);return;}
        active.inventory_pickup.emplace(RemoteActive::InventoryPickup{*key,*before,intent.russian,
            r.participant->actor_->Visual(),r.participant->actor_->GetCForm()});
    }catch(...){if(!wp::journal().blocked())deny();else{wp::journal().fail();remote_host_transfer_fault_notice(intent.russian);(void)remote_inventory_fault(r);}}
}
// F removes one actual verified ordinary public medkit, including the
// original pristine CoP S_FOOD alias through the stock DestroyObject path.
// A private unit is credited only after exact public CSE and local net_Destroy
// witnesses; no peer supplies the item ID, world location or private metadata.
native_guest_action::Outcome remote_inventory_pickup_begin(Row& r,const personal::State& before,u64 step,native_guest_action::Verb verb=native_guest_action::Verb::pickup_medkit){
    namespace na=native_guest_action;namespace wp=managed_supply::world_pickup;
    const bool box=remote_native_inventory::box_action(verb);
    auto& owner=*r.managed->remote_active;const auto offered=box?owner.box_offer:std::nullopt;
    const auto denied=remote_inventory_outcome(r,before,step,na::Status::denied);
    const bool weapon=verb==na::Verb::pickup_weapon||na::typed_box_weapon_verb(verb),ammo=verb==na::Verb::pickup_ammo||na::typed_box_ammo_verb(verb),echo=na::echo_verb(verb)||na::corpse_echo_verb(verb),medusa=na::medusa_verb(verb)||na::corpse_medusa_verb(verb),jacket=na::jacket_verb(verb)||na::corpse_sunrise_verb(verb);
    const auto kind=box?remote_native_inventory::box_kind(verb):weapon?personal::Kind::weapon:ammo?personal::Kind::ammo:echo?personal::Kind::echo:medusa?personal::Kind::medusa:jacket?personal::Kind::jacket:remote_native_inventory::supply_kind(verb);
    auto outfit=jacket?std::optional<personal::OutfitSection>{personal::OutfitSection::sunrise}:std::nullopt;
    if((box&&(!offered||!owner.box_offer||!offered->same(*owner.box_offer)))||(!box&&!weapon&&!ammo&&!echo&&!medusa&&!jacket&&!remote_native_inventory::pickup_supply(verb))||!remote_native_inventory::available(verb,denied)||
       ((echo||medusa)?!remote_artifact_pickup_ready(r,before,step,kind):!remote_inventory_mutation_ready(r,before,step))||
       (before.native_worn&&(!wp::closed_ruck_pickup(kind)||!remote_ruck_pickup_ready(r,before,step)))||
       !managed_pickup_origin(r)||!remote_inventory_peers(r,step))return denied;
    auto& active=*r.managed->remote_active;auto& bag=*r.managed->ruck;const auto mark=bag.pickup_bag();
    bool either_outfit=false;
    if(jacket&&!box){
        // Preflight both native private unit and full Handoff condition
        // projections before the exact physical reach selector can remove
        // either variant. If only one qualifies, keep that exact section.
        const auto candidate=[&](std::optional<personal::OutfitSection> variant){
            const auto projected=wp::project_ruck_pickup(before,kind,{},variant);
            return projected&&active.custody.gift_condition_continuity(*projected)&&
                bag.can_pickup(before,[&](const auto& e){return exact_supply(r,e);},kind,{},variant);
        };
        const bool sunrise=candidate(personal::OutfitSection::sunrise),novice=candidate({});
        if(!sunrise&&!novice)return denied;
        either_outfit=sunrise&&novice;
        if(novice)outfit.reset();
    }
    if(active.inventory_pickup||active.inventory_drop||(jacket&&!active.custody.sunrise_pickup_source(r.managed->role_life.mark(),before))||(!weapon&&!ammo&&!bag.can_pickup(before,[&](const auto& e){return exact_supply(r,e);},kind,{},outfit)))return denied;
    if(!weapon&&!ammo){
        const auto projected=wp::project_ruck_pickup(before,kind,{},outfit);
        if(!projected||!active.custody.gift_condition_continuity(*projected))return denied;
    }
    try{
        const auto typed_preflight=[&](const personal::Item& actual){
            const auto one_weapon=weapon?std::optional<personal::Item>(actual):std::nullopt;
            const auto one_ammo=ammo?std::optional<personal::Item>(actual):std::nullopt;
            const auto projected=wp::project_ruck_pickup(before,kind,one_weapon,{},one_ammo);
            return projected&&active.custody.gift_condition_continuity(*projected)&&
                bag.can_pickup(before,[&](const auto& e){return exact_supply(r,e);},kind,one_weapon,{},one_ammo);
        };
        std::optional<wp::Key> key;
        if(box){
            if(weapon||ammo){
                const auto* chosen=remote_typed_loot_choice(*offered,before,kind);if(!chosen)return denied;
                if(weapon?chosen->native_item->native_weapon->section!=denied.box_weapon_section:
                   *chosen->native_item->native_ammo!=denied.box_ammo_type||chosen->native_item->count!=denied.box_ammo_count)return denied;
                key=ground_native::begin_box_pickup(*r.participant->actor_,mark,kind,&*offered,chosen->id,typed_preflight);
            }else key=ground_native::begin_box_pickup(*r.participant->actor_,mark,kind,&*offered);
        }else if(weapon||ammo)key=ground_native::begin_pickup(*r.participant->actor_,mark,kind,typed_preflight);
        else key=ground_native::begin_pickup(*r.participant->actor_,mark,kind,{},outfit,either_outfit);
        if(!key){if(!wp::journal().blocked())return denied;wp::journal().fail();return remote_inventory_fault(r);}
        if(key->kind!=kind||bool(key->weapon)!=weapon||bool(key->ammo)!=ammo||(!either_outfit&&key->outfit!=outfit)||(bool(key->box)||bool(key->host_ruck&&key->host_ruck->parent))!=box||
           (box&&(bool(offered->corpse)!=bool(key->host_ruck&&key->host_ruck->parent)))||!key->bag.same(mark)||!wp::journal().blocked()){
            wp::journal().fail();return remote_inventory_fault(r);
        }
        active.inventory_pickup.emplace(RemoteActive::InventoryPickup{*key,before,false,
            r.participant->actor_->Visual(),r.participant->actor_->GetCForm()});return {na::Status::pending};
    }catch(...){if(!wp::journal().blocked())return denied;wp::journal().fail();return remote_inventory_fault(r);}
}
bool remote_inventory_pickup_step(Row& r,u64 step){
    namespace na=native_guest_action;namespace wp=managed_supply::world_pickup;using S=managed_supply::world_drop::Status;
    auto& active=*r.managed->remote_active;if(!active.inventory_pickup)return true;
    const auto key=active.inventory_pickup->key;const auto& before=active.inventory_pickup->before;
    const auto fault=[&](){wp::journal().fail();
        if(key.host_ruck&&!key.host_ruck->parent){remote_host_transfer_fault_notice(active.inventory_pickup->russian);(void)remote_inventory_fault(r);}
        else active.inventory_receipt=remote_inventory_fault(r);
        return false;
    };
    const auto& mark=r.managed->role_life.mark();
    const auto same_rig=[&]{return r.participant&&r.participant->actor_&&active.inventory_pickup->visual&&active.inventory_pickup->form&&
        r.participant->actor_->Visual()==active.inventory_pickup->visual&&r.participant->actor_->GetCForm()==active.inventory_pickup->form;};
    if(wp::journal().state(key,wp::Clock::now())!=S::pending||!r.managed->ruck->pickup_bag().same(key.bag)||
       !active.custody.owns(mark)||!same_rig())return fault();
    // An ordinary pending removal must not close the live role: the global
    // journal blocks a NEW mutation/save, not exact already-paid settlement.
    const auto current=remote_inventory_capture(r,step);const auto peers=remote_inventory_peers(r,step);
    if(!current||!peers)return true; // bounded wait until same exact bag/body proof, never borrow another guest
    if(current->items!=before.items||current->money!=before.money||current->hand!=before.hand||
       current->outfit!=before.outfit||current->detector!=before.detector||current->belt!=before.belt||current->native_worn!=before.native_worn)return fault();
    const auto expected=wp::project_ruck_pickup(*current,key);if(!expected||!active.custody.gift_condition_continuity(*expected))return fault();
    try{
        const auto result=ground_native::poll_pickup(key);
        if(result==S::pending)return true;
        if(result!=S::applied)return fault();
        auto& bag=*r.managed->ruck;
        if(!bag.grant_removed_supply(key,*current,[&](const auto& e){return exact_supply(r,e);},
           [&](auto& e,const auto& birth,auto& ticket){return assign_supply(r,e,birth,ticket);},
           [&](auto& e,const auto& ticket){return remove_supply(r,e,ticket);})||!complete_supply_scene(r)||!same_rig())return fault();
        // The acquired generic row is not a passive capture permission.
        // Observe the actual new child independently, settle the exclusive
        // removal credit, then advance only this Handoff's continuity base.
        if(key.weapon||key.ammo){
            const auto actual=bag.capture([&](const auto& e){return exact_supply(r,e);});
            const auto others=remote_inventory_peers(r,step);
            if(!actual||!(*actual==*expected)||!others||!same_independent_equipment_peers(*peers,*others)||
               !wp::journal().credited(key,wp::Clock::now())||!(key.weapon?active.custody.note_weapon_pickup(mark,key,*current,*actual):active.custody.note_ammo_pickup(mark,key,*current,*actual)))return fault();
            const auto after=remote_inventory_capture(r,step);if(!after||!(*after==*actual))return fault();
            // The original actor0 menu does not have a guest OI request
            // ordinal. Publish the exact changed native bag on its normal
            // stamp; never fabricate a guest pickup receipt.
            if(key.host_ruck&&!key.host_ruck->parent){
                const bool ru=active.inventory_pickup->russian;
                active.inventory_pickup.reset();remote_host_transfer_notice(ru,true);return true;
            }
            const bool contained=key.box||(key.host_ruck&&key.host_ruck->parent);
            if(contained){active.box_offer.reset();active.box_probe_at=0;}
            auto value=remote_inventory_outcome(r,*after,step,na::Status::applied);value.native_weapon_pickup=bool(key.weapon);
            if(key.ammo){value.native_ammo_pickup=personal::ammo_type(*key.ammo);value.native_ammo_count=key.ammo->count;}
            if(contained){
                value.native_box_code=key.weapon?na::box_weapon_code:na::box_ammo_code;
                if(key.weapon)value.native_box_weapon_section=key.weapon->native_weapon->section;
            }
            if(!na::valid(value))return fault();active.inventory_pickup.reset();active.inventory_receipt=value;return true;
        }
        if(key.kind==personal::Kind::jacket){
            const auto actual=bag.capture([&](const auto& e){return exact_supply(r,e);});const auto others=remote_inventory_peers(r,step);
            if(!actual||!(*actual==*expected)||!others||!same_independent_equipment_peers(*peers,*others)||
               !wp::journal().credited(key,wp::Clock::now()))return fault();
            const bool corpse=key.host_ruck&&key.host_ruck->parent;
            const bool host_menu=key.host_ruck&&!key.host_ruck->parent;
            if(!(host_menu?active.custody.note_host_ruck_jacket_pickup(mark,key,*current,*actual):
                key.box?active.custody.note_sunrise_box_pickup(mark,key,*current,*actual):
                corpse?active.custody.note_sunrise_corpse_pickup(mark,key,*current,*actual):key.outfit?active.custody.note_sunrise_pickup(mark,key,*current,*actual):
                active.custody.note_novice_pickup(mark,key,*current,*actual)))return fault();
            const auto after=remote_inventory_capture(r,step);if(!after||!(*after==*actual))return fault();
            if(host_menu){const bool ru=active.inventory_pickup->russian;active.inventory_pickup.reset();remote_host_transfer_notice(ru,true);return true;}
            if(corpse||key.box){active.box_offer.reset();active.box_probe_at=0;}
            auto value=remote_inventory_outcome(r,*after,step,na::Status::applied);value.native_jacket_pickup=true;
            if(corpse||key.box)value.native_box_code=na::corpse_sunrise_code;
            if(!na::valid(value))return fault();active.inventory_pickup.reset();active.inventory_receipt=value;return true;
        }
        if(key.kind==personal::Kind::echo||key.kind==personal::Kind::medusa){
            // Exact credit of ONE actual removed visible ordinary stock
            // object. Observe the complete real native child/bag before
            // advancing the retained private Handoff identity.
            const auto actual=bag.capture([&](const auto& e){return exact_supply(r,e);});
            const auto others=remote_inventory_peers(r,step);
            if(!actual||!(*actual==*expected)||!others||!same_independent_equipment_peers(*peers,*others))return fault();
            if(key.host_ruck&&!key.host_ruck->parent){
                const bool echo=key.kind==personal::Kind::echo;
                if(!wp::journal().credited(key,wp::Clock::now())||
                   !(echo?active.custody.note_echo_host_ruck_pickup(mark,key,*current,*actual):active.custody.note_medusa_host_ruck_pickup(mark,key,*current,*actual)))return fault();
                const auto after=remote_inventory_capture(r,step);if(!after||!(*after==*actual))return fault();
                // This was an ORIGINAL host menu command, not the
                // recipient's OI action. Report only to the actual host.
                const bool ru=active.inventory_pickup->russian;
                active.inventory_pickup.reset();remote_host_transfer_notice(ru,true);return true;
            }
            if(key.box||(key.host_ruck&&key.host_ruck->parent)){
                const bool echo=key.kind==personal::Kind::echo;
                if(!wp::journal().credited(key,wp::Clock::now())||
                   !(key.box?(echo?active.custody.note_echo_box_pickup(mark,key,*current,*actual):active.custody.note_medusa_box_pickup(mark,key,*current,*actual)):
                   (echo?active.custody.note_echo_corpse_pickup(mark,key,*current,*actual):active.custody.note_medusa_corpse_pickup(mark,key,*current,*actual))))return fault();
                const auto after=remote_inventory_capture(r,step);if(!after||!(*after==*actual))return fault();
                active.box_offer.reset();active.box_probe_at=0;
                auto value=remote_inventory_outcome(r,*after,step,na::Status::applied);
                value.native_echo_pickup=echo;value.native_medusa_pickup=!echo;
                value.native_box_code=echo?na::corpse_echo_code:na::corpse_medusa_code;
                if(!na::valid(value))return fault();active.inventory_pickup.reset();active.inventory_receipt=value;return true;
            }
            const auto received=managed_supply::world_drop::movement_receipt(*actual,key.kind,
                managed_supply::world_drop::count_kind(*current,key.kind),false);
            if(received.status!=S::applied||!wp::journal().credited(key,wp::Clock::now()))return fault();
            const bool echo=key.kind==personal::Kind::echo;
            if(!(echo?active.custody.note_echo_pickup(mark,*actual,received):active.custody.note_medusa_pickup(mark,*actual,received)))return fault();
            const auto after=remote_inventory_capture(r,step);if(!after||!(*after==*actual))return fault();
            auto value=remote_inventory_outcome(r,*after,step,na::Status::applied);
            value.native_echo_pickup=echo;value.native_medusa_pickup=!echo;
            if(!na::valid(value))return fault();active.inventory_pickup.reset();active.inventory_receipt=value;return true;
        }
        const auto after=remote_inventory_capture(r,step);const auto others=remote_inventory_peers(r,step);
        if(!after||!(*after==*expected)||!others||!same_independent_equipment_peers(*peers,*others)||
           !wp::journal().credited(key,wp::Clock::now()))return fault();
        const bool host_menu=key.host_ruck&&!key.host_ruck->parent;const bool ru=active.inventory_pickup->russian;
        if(host_menu){active.inventory_pickup.reset();remote_host_transfer_notice(ru,true);} // actual completed host debit + private credit, not a consent-only event
        else{
            auto value=remote_inventory_outcome(r,*after,step,na::Status::applied);
            if(key.box||(key.host_ruck&&key.host_ruck->parent)){
                for(unsigned n=0;n<na::extended_kinds.size();++n)if(na::extended_kinds[n]==key.kind){
                    value.native_box_code=na::expanded_box_code(na::expanded_box_action(n));
                    value.native_box_before=std::uint8_t(managed_supply::world_drop::count_kind(*current,key.kind));
                }
                active.box_offer.reset();active.box_probe_at=0;
            }else if(na::extended_verb(na::extended_action(key.kind,false))){
                value.native_extended_code=na::extended_code(na::extended_action(key.kind,false));
                value.native_extended_before=static_cast<u8>(managed_supply::world_drop::count_kind(*current,key.kind));
            }
            if(!na::valid(value))return fault();
            active.inventory_pickup.reset();active.inventory_receipt=value;
        }
        return true;
    }catch(...){return fault();}
}
// Stage H on the actual owner frame and debit on the NEXT real solved step,
// after all queued terminal damage and before new physical HP publication.
// No stale ACK can spend a medkit, and no paid request can be executed twice.
// Actual one-unit private native CSE debit while the same exact stock
// armor/rig remains committed. This is not the passive quest debit lane.
native_guest_action::Outcome consume_remote_worn_medicine(Row& r,const personal::State& before,u64 step,personal::Kind kind){
    namespace na=native_guest_action;namespace debit=managed_supply::debit;
    const auto denied=known_supply_outcome(na::Status::denied,before);auto& p=*r.participant;auto& bag=*r.managed->ruck;
    const auto* armor=p.committed_jacket();const auto role=r.managed->role_life.mark();
    // General readiness is checked before opening the exclusive journal.
    // Reborrowing it here would see our OWN journal as busy and deny every
    // real payment. The exact already admitted owner is the only scope.
    const auto& custody=r.managed->remote_active->custody;
    if(!armor||!managed_supply::reload::journal().owns(role)||!before.native_worn||before.detector||
       (before.belt?(!custody.belt_consumable_source(role,before)||bag.exact_active_medusa_belt()!=std::optional<u16>{before.belt}):
       (bag.medusa_delta_pending()||!custody.worn_medicine_source(role,before))))return denied;
    const auto current=remote_inventory_capture(r,step);if(!current||!(*current==before))return denied;
    const auto count=managed_supply::world_drop::count_kind(before,kind);
    const auto exact=[&](const auto& e){return exact_supply(r,e);};
    const auto owned=[&](const auto& e,const auto& t,const auto& birth){return owned_supply(r,e,t,birth);};
    const auto remove=[&](auto& e,const auto& t){return remove_supply(r,e,t);};
    bool paid=false;
    try{
        const auto mode=before.belt?debit::Mode::belt_medicine:debit::Mode::worn_medicine;
        const auto plan=bag.debit_plan(before,kind,1,exact,owned,mode);
        if(!plan||plan->units.size()!=1)return denied;
        auto* object=const_cast<CPhysicsShellHolder*>(static_cast<const CPhysicsShellHolder*>(plan->units.front().object));
        auto* item=managed_medkit::selected_medicine(object,kind);
        if(!item||&item->CInventoryItem::object()!=object||object->H_Parent()!=p.actor_||item->m_pInventory!=&p.actor_->inventory()||
           object->ID()!=plan->units.front().native)return denied;
        const auto medicine=managed_medkit::recipe(*item,true,kind);
        if(!medicine||(before.belt&&!managed_medkit::belt_medicine_recipe(kind,*medicine))||
           !managed_medkit::can_use(*medicine,p.actor_->GetfHealth(),p.actor_->conditions().GetMaxHealth(),!before.wounds->rows.empty())||
           !p.medkit_treatment_ready(*medicine,armor)||bag.exact_worn_jacket(exact,owned)!=armor)return denied;
        const auto initial_hp=managed_wound::bits(p.actor_->GetfHealth());
        paid=true;
        if(!bag.commit_debit(*plan,exact,owned,remove,mode)){
            const auto still=remote_inventory_capture(r,step);if(still&&*still==before)return denied;
            return remote_inventory_fault(r);
        }
        if(!p.apply_medkit_treatment(*medicine,armor)||
           (before.belt&&managed_wound::bits(p.actor_->GetfHealth())!=initial_hp))return remote_inventory_fault(r);
        r.actor->set_health(p.actor_->GetfHealth());
        const auto after=remote_inventory_capture(r,step);const auto wounds=p.capture_wounds(step,armor);
        const auto health=guest_motion::living_health(p.actor_->GetfHealth());
        if(!after||!health||!wounds||p.committed_jacket()!=armor||bag.exact_worn_jacket(exact,owned)!=armor)return remote_inventory_fault(r);
        auto expected=plan->after;expected.health=*health;expected.wounds=*wounds;
        if(!(*after==expected)||managed_supply::world_drop::count_kind(*after,kind)+1u!=count)return remote_inventory_fault(r);
        auto value=known_supply_outcome(na::Status::applied,*after);
        if(kind==personal::Kind::bandage)value.native_bandage_before=static_cast<std::uint8_t>(count);
        return na::valid(value)?value:remote_inventory_fault(r);
    }catch(...){return paid?remote_inventory_fault(r):denied;}
}
// Paid actual original private food/anti-rad under the exact signed
// owner. The existing original native condition preview/commit and
// WoundRestore clock are reused, never a requested or fabricated HP.
native_guest_action::Outcome consume_remote_metabolism_supply(Row& r,const personal::State& before,u64 step,native_guest_action::Verb verb){
    namespace na=native_guest_action;namespace debit=managed_supply::debit;
    const auto denied=known_supply_outcome(na::Status::denied,before);auto& p=*r.participant;auto& bag=*r.managed->ruck;
    const auto role=r.managed->role_life.mark();const auto* armor=p.committed_jacket();
    const auto& custody=r.managed->remote_active->custody;
    if(!na::consume_verb(verb)||!managed_supply::reload::journal().owns(role)||bool(before.native_worn)!=bool(armor)||before.detector||
       !before.metabolism||!before.wounds||(!before.belt&&bag.medusa_delta_pending())||
       (armor&&!before.belt&&!custody.worn_medicine_source(role,before)))return denied;
    if(before.belt&&(!armor||!custody.belt_consumable_source(role,before)||
       bag.exact_active_medusa_belt()!=std::optional<u16>{before.belt}))return denied;
    const auto current=remote_inventory_capture(r,step);if(!current||!(*current==before))return denied;
    const auto kind=na::extended_kinds[na::consume_index(verb)];const auto count=managed_supply::world_drop::count_kind(before,kind);
    if(!count||count>UINT8_MAX)return denied;
    const auto exact=[&](const auto& e){return exact_supply(r,e);};
    const auto owned=[&](const auto& e,const auto& t,const auto& birth){return owned_supply(r,e,t,birth);};
    const auto remove=[&](auto& e,const auto& t){return remove_supply(r,e,t);};
    const auto mode=before.belt?(kind==personal::Kind::antirad?debit::Mode::belt_antirad:debit::Mode::belt_food):armor?debit::Mode::worn_consumable:debit::Mode::ordinary;
    bool paid=false;
    try{
        if(armor&&bag.exact_worn_jacket(exact,owned)!=armor)return denied;
        const auto plan=bag.debit_plan(before,kind,1,exact,owned,mode);if(!plan||plan->units.size()!=1)return denied;
        auto* object=const_cast<CPhysicsShellHolder*>(static_cast<const CPhysicsShellHolder*>(plan->units.front().object));
        auto* item=object?smart_cast<CInventoryItem*>(object):nullptr;
        if(!item||&item->object()!=object||object->ID()!=plan->units.front().native||object->H_Parent()!=p.actor_||
           item->m_pInventory!=&p.actor_->inventory())return denied;
        const auto recipe=managed_consumable::selected_recipe(*object,kind);if(!recipe||(before.belt&&!managed_consumable::belt_consumable_recipe(*recipe)))return denied;
        const auto effect=p.preview_metabolism_supply(step,*recipe,armor);if(!effect)return denied;
        const auto hp=guest_motion::living_health(managed_wound::value(effect->health_bits));if(!hp)return denied;
        auto expected=plan->after;expected.health=*hp;expected.metabolism=effect->metabolism;expected.wounds=effect->wounds;
        if(armor?!pending_inventory::managed_worn_checkpoint_state(expected):!pending_inventory::managed_state(expected))return denied;
        paid=true;
        if(!bag.commit_debit(*plan,exact,owned,remove,mode)){
            const auto still=remote_inventory_capture(r,step);if(still&&*still==before)return denied;
            return remote_inventory_fault(r);
        }
        if(!p.apply_metabolism_supply(step,*recipe,*effect,armor))return remote_inventory_fault(r);
        r.actor->set_health(p.actor_->GetfHealth());
        const auto after=remote_inventory_capture(r,step);
        if(!after||(armor&&(p.committed_jacket()!=armor||bag.exact_worn_jacket(exact,owned)!=armor))||!(*after==expected)||managed_supply::world_drop::count_kind(*after,kind)+1u!=count)return remote_inventory_fault(r);
        auto value=known_supply_outcome(na::Status::applied,*after);
        value.native_consumed_code=na::consume_code(verb);value.native_consumed_before=static_cast<std::uint8_t>(count);
        return na::valid(value)?value:remote_inventory_fault(r);
    }catch(...){return paid?remote_inventory_fault(r):denied;}
}
// New public original S_FOOD has a distinct stock CSE. The private
// selected child remains inaccessible in one protected escrow until that
// very public child has a real unparented host scene / placement receipt.
native_guest_action::Outcome remote_inventory_drop_begin(Row& r,const personal::State& before,u64 step,native_guest_action::Verb verb){
    namespace na=native_guest_action;namespace wd=managed_supply::world_drop;namespace gear=managed_supply::reload;
    auto& active=*r.managed->remote_active;auto& bag=*r.managed->ruck;auto& p=*r.participant;
    const auto denied=remote_inventory_outcome(r,before,step,na::Status::denied);
    const bool equipment=remote_native_inventory::drop_equipment(verb);
    if((!remote_native_inventory::drop_supply(verb)&&!equipment)||!remote_native_inventory::available(verb,denied)||active.inventory_drop||
       before.detector||p.wound_medicine_.active()||!remote_ruck_pickup_ready(r,before,step))return denied;
    const auto kind=equipment?(na::jacket_drop_verb(verb)?personal::Kind::jacket:personal::Kind::echo):remote_native_inventory::supply_kind(verb);
    const auto site=managed_drop_site(r);const auto peers=remote_inventory_peers(r,step);
    const auto role=r.managed->role_life.mark(),mark=bag.pickup_bag();
    const auto exact=[&](const auto& e){return exact_supply(r,e);};
    const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
    const auto recipe=resident_inventory::NativeSupply::private_recipe(kind);
    auto expected=equipment?wd::project_passive_gear_drop(before,kind):wd::project_ruck_drop(before,kind);
    const auto item=std::find_if(before.items.begin(),before.items.end(),[&](const auto& row){return row.kind==kind;});
    auto* const armor=p.committed_jacket();auto* const visual=p.actor_->Visual();auto* const form=p.actor_->GetCForm();
    if(!site||!peers||!expected||item==before.items.end()||bool(armor)!=bool(before.native_worn)||!visual||!form||
       (equipment?!ground_native::cop_gear_drop_ready(*item):(!recipe||recipe->cls!=resident_inventory::NativeSupply::cop_food)))return denied;
    const auto gear_row=equipment?std::optional<personal::Item>{*item}:std::nullopt;
    const auto logical=item->id;
    const auto source=bag.private_bag_edition(before,exact,owned);if(!source)return denied;
    const auto unit=std::find_if(source->units.begin(),source->units.end(),[&](const auto& v){return v.logical==logical;});
    if(unit==source->units.end()||!unit->born.alive())return denied;const auto born=unit->born;
    std::vector<RemoteActive::InventoryDropPeer> others;others.reserve(peers->size());
    for(const auto& peer:*peers)others.push_back({peer.lease,peer.role,peer.bag,peer.inventory,peer.visual,peer.form});
    if(!gear::journal().begin(role))return denied;
    const auto fault=[&](){wd::journal().fail();return remote_inventory_fault(r);};
    try{
        const auto withdrawal=gear_row?bag.begin_host_gear_withdrawal(*gear_row,exact):bag.begin_withdrawal(logical,kind,exact);
        if(!withdrawal){const auto current=remote_inventory_capture(r,step);
            if(!current||!(*current==before)||!gear::journal().finish(role))return fault();return denied;}
        if(!(gear_row?bag.host_gear_escrow_matches(*withdrawal,*gear_row,born,exact,owned):bag.host_supply_escrow_matches(*withdrawal,logical,kind,born,exact,owned))||
           !complete_supply_scene(r)||p.committed_jacket()!=armor||p.actor_->Visual()!=visual||p.actor_->GetCForm()!=form)return fault();
        const auto result=gear_row?ground_native::begin_cop_gear_drop(*p.actor_,mark,born,*gear_row,site->node,site->game):
            ground_native::begin_cop_drop(*p.actor_,mark,born,kind,site->node,site->game);
        if(result.status==wd::Status::denied){
            // No stock factory invoked. Restore the exact same original
            // private CSE, local item, birth and full Handoff bag.
            if(!bag.restore_withdrawal(*withdrawal,exact))return fault();
            const auto current=remote_inventory_capture(r,step);const auto proof=current?bag.private_bag_edition(*current,exact,owned):std::nullopt;
            const auto after=remote_inventory_peers(r,step);
            if(!current||!(*current==before)||!proof||!source->same(*proof)||!after||!same_independent_equipment_peers(*peers,*after)||!gear::journal().finish(role))return fault();
            return denied;
        }
        if(result.status!=wd::Status::pending||!result.key||!result.key->bag.same(mark)||!result.key->birth.same(born)||result.key->kind!=kind||
           !(gear_row?bag.distinct_public_gear(*withdrawal,*gear_row,born,*result.key,exact,owned):
               bag.distinct_public_supply(*withdrawal,logical,kind,born,*result.key,exact,owned)))return fault();
        active.inventory_drop.emplace(RemoteActive::InventoryDrop{*result.key,*withdrawal,*source,std::move(expected->items),std::move(others),
            role,mark,born,logical,visual,form,before.native_worn,armor,verb,gear_row});
        return {na::Status::pending};
    }catch(...){return fault();}
}
bool remote_inventory_drop_step(Row& r,u64 step){
    namespace na=native_guest_action;namespace wd=managed_supply::world_drop;namespace gear=managed_supply::reload;
    auto& active=*r.managed->remote_active;auto& pending=*active.inventory_drop;auto& bag=*r.managed->ruck;auto& p=*r.participant;
    const auto fault=[&](){wd::journal().fail();active.inventory_drop.reset();active.inventory_receipt=remote_inventory_fault(r);return false;};
    try{
        if(!remote_inventory_receipt(r)||!remote_inventory_world(r,false)||!pending.role.same(r.managed->role_life.mark())||
           !pending.bag.same(bag.pickup_bag())||!gear::journal().owns(pending.role)||!pending.born.alive()||
           p.actor_->Visual()!=pending.visual||p.actor_->GetCForm()!=pending.form||p.committed_jacket()!=pending.armor)return fault();
        const auto exact=[&](const auto& e){return exact_supply(r,e);};
        const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
        if(!(pending.gear?bag.distinct_public_gear(pending.withdrawal,*pending.gear,pending.born,pending.key,exact,owned):
            bag.distinct_public_supply(pending.withdrawal,pending.logical,pending.key.kind,pending.born,pending.key,exact,owned)))return fault();
        const auto result=pending.gear?ground_native::poll_cop_gear_drop(pending.key,*pending.gear):ground_native::poll_cop_drop(pending.key);
        if(result==wd::Status::pending)return true;
        if(result!=wd::Status::applied)return fault();
        // Both actual owners are distinct CSEs. The native public object
        // receipt opens the private retirement phase, but taking the new
        // public stock item remains blocked through the entire native debit
        // and exact bag/slot/peer verification (no grant or repeat spawn).
        if(!wd::journal().begin_escrow_retirement(pending.key,wd::Clock::now()))return fault();
        const auto remove=[&](auto& e,const auto& t){return remove_supply(r,e,t);};
        if(pending.gear){
            if(!bag.commit_host_gear_escrow(pending.withdrawal,*pending.gear,pending.born,exact,owned,remove)||!complete_supply_scene(r))return fault();
            // The old exact passive identity is intentionally absent.
            // Advance Handoff only after the actual source birth is retired
            // and the independent private bag has its expected row loss.
            const auto actual=bag.capture(exact);const auto observed=actual?bag.private_bag_edition(*actual,exact,owned):std::nullopt;
            if(!observed||pending.born.alive()||!remote_native_bag::matches_captured_rows(observed->image.rows,pending.expected)||
               !active.custody.note_host_gear_credit(pending.role,*pending.gear,pending.before.image,*actual))return fault();
        }else if(!bag.commit_host_supply_escrow(pending.withdrawal,pending.logical,pending.key.kind,pending.born,exact,owned,remove))return fault();
        const auto after=remote_inventory_capture(r,step);const auto source=after?bag.private_bag_edition(*after,exact,owned):std::nullopt;
        const auto peers=remote_inventory_peers(r,step);
        if(!after||!source||!peers||peers->size()!=pending.others.size()||pending.born.alive()||!source->bag.same(pending.bag)||
           source->units.size()+1!=pending.before.units.size()||!remote_native_bag::matches_captured_rows(source->image.rows,pending.expected)||source->image.money!=pending.before.image.money||
           source->image.hand!=pending.before.image.hand||source->image.outfit!=pending.before.image.outfit||source->image.detector!=pending.before.image.detector||source->image.belt!=pending.before.image.belt||
           !(after->native_worn==pending.worn)||p.committed_jacket()!=pending.armor||
           (pending.armor&&bag.exact_worn_jacket(exact,owned)!=pending.armor)||
           (after->belt&&bag.exact_active_medusa_belt()!=std::optional<u16>{after->belt}))return fault();
        std::size_t n=0;bool removed=false;
        for(const auto& unit:pending.before.units){
            if(unit.born.same_retirement_origin(pending.born)){if(removed||unit.logical!=pending.logical)return fault();removed=true;continue;}
            if(n>=source->units.size()||unit.logical!=source->units[n].logical||!unit.born.same(source->units[n].born))return fault();++n;
        }
        if(!removed||n!=source->units.size())return fault();
        for(std::size_t i=0;i<peers->size();++i){const auto& old=pending.others[i];const auto& now=(*peers)[i];
            auto old_bag=old.inventory;old_bag.health=now.inventory.health; // real independent condition clocks may advance
            if(!old.lease.same_lifetime(now.lease)||!old.role.same(now.role)||!old.bag.same(now.bag)||
               old.visual!=now.visual||old.form!=now.form||!(old_bag==now.inventory))return fault();
        }
        const auto verb=pending.verb;const auto kind=pending.key.kind;
        unsigned before_count=0;for(const auto& row:pending.before.image.rows)if(row.kind==kind)before_count+=row.count;
        if(!before_count||wd::count_kind(*after,kind)+1u!=before_count||
           !wd::journal().finish_escrow_retirement(pending.key,wd::Clock::now())||!gear::journal().finish(pending.role))return fault();
        active.inventory_drop.reset();
        auto value=remote_inventory_outcome(r,*after,step,na::Status::applied);
        if(na::extended_verb(verb)){value.native_extended_code=na::extended_code(verb);value.native_extended_before=static_cast<u8>(before_count);}
        value.native_jacket_drop=na::jacket_drop_verb(verb);value.native_echo_drop=na::echo_drop_verb(verb);
        if(!na::valid(value))return fault();active.inventory_receipt=value;return true;
    }catch(...){return fault();}
}
bool remote_inventory_step(Row& r,u64 step){
    namespace na=native_guest_action;namespace gear=managed_supply::reload;
    auto& active=*r.managed->remote_active;
    if(active.inventory_drop)return remote_inventory_drop_step(r,step);
    if(active.inventory_pickup)return remote_inventory_pickup_step(r,step);
    if(!active.inventory_medkit)return true;
    auto pending=std::move(*active.inventory_medkit);active.inventory_medkit.reset();
    active.inventory_receipt=na::Outcome{na::Status::stale};
    if(step<=pending.step||!remote_inventory_ack(r,pending.accepted,step,false)||!remote_inventory_context())return true;
    const auto verb=pending.accepted.request().verb;
    const bool consumption=na::consume_verb(verb);
    if(!na::treatment_verb(verb)&&!consumption)return true;
    const auto kind=consumption?na::extended_kinds[na::consume_index(verb)]:na::bandage_treatment(verb)?personal::Kind::bandage:personal::Kind::medkit;
    const auto before=remote_inventory_capture(r,step);
    if(!before||!remote_inventory_mutation_ready(r,*before,step)||
       (!before->belt&&r.managed->ruck->medusa_delta_pending())||
       (consumption?!remote_consumption_ready(r,*before,step,kind):(before->native_worn&&!remote_worn_medicine_ready(r,*before,step,kind))))return true;
    const auto current=remote_inventory_outcome(r,*before,step,na::Status::idle);
    const auto peers=remote_inventory_peers(r,step);const auto role=r.managed->role_life.mark();const auto bag=r.managed->ruck->pickup_bag();
    if(!peers||!remote_native_inventory::same_bag(pending.before,current)||!remote_native_inventory::available(verb,current)||
       !gear::journal().begin(role))return true;
    try{
        auto result=consumption?consume_remote_metabolism_supply(r,*before,step,verb):
            before->native_worn?consume_remote_worn_medicine(r,*before,step,kind):consume_managed_medkit(r,kind);
        // Actual verified native selected CSE debit and stock condition; one ordinary unit only.
        const auto after=remote_inventory_capture(r,step);const auto others=remote_inventory_peers(r,step);
        const bool applied=result.status==na::Status::applied;
        if(!after||!others||!same_independent_equipment_peers(*peers,*others)||!r.managed->ruck->pickup_bag().same(bag)||
           !gear::journal().owns(role)||(!applied&&(result.status!=na::Status::denied||!(*after==*before)))||
           (applied&&managed_supply::world_drop::count_kind(*after,kind)+1u!=managed_supply::world_drop::count_kind(*before,kind))||!gear::journal().finish(role)){
            active.inventory_receipt=remote_inventory_fault(r);return false;
        }
        auto value=remote_inventory_outcome(r,*after,step,result.status);
        if(applied&&kind==personal::Kind::bandage){
            if(result.native_bandage_before!=managed_supply::world_drop::count_kind(*before,kind)){active.inventory_receipt=remote_inventory_fault(r);return false;}
            value.native_bandage_before=result.native_bandage_before;
        }
        if(applied&&consumption){
            if(result.native_consumed_code!=na::consume_code(verb)||result.native_consumed_before!=managed_supply::world_drop::count_kind(*before,kind)){
                active.inventory_receipt=remote_inventory_fault(r);return false;
            }
            value.native_consumed_code=result.native_consumed_code;value.native_consumed_before=result.native_consumed_before;
        }
        if(!na::valid(value)){active.inventory_receipt=remote_inventory_fault(r);return false;}
        active.inventory_receipt=value;return true;
    }catch(...){active.inventory_receipt=remote_inventory_fault(r);return false;}
}
void remote_inventory_frame(Row& r,u64 step){
    namespace na=native_guest_action;
    auto receipt=remote_inventory_receipt(r);if(!receipt)return;
    auto& active=*r.managed->remote_active;
    const auto role=r.managed->role_life.mark();
    // The global stock custody gate is closed until the exact original
    // actor0 ownership event settles. Poll this owner before the ordinary
    // context fence; no second guest can start an acquisition while held.
    if(stock_quest_pickup::owns(role)){
        const auto status=stock_quest_pickup::observe(role);
        if(status==stock_quest_pickup::Result::pending)return;
        const auto after=status==stock_quest_pickup::Result::delivered?remote_inventory_capture(r,step):std::nullopt;
        if(!after||!active.shared_quest_before||!typed_stock_quest::same_visit_assets(*active.shared_quest_before,*after,true)||
           after->belt!=active.shared_quest_before->belt){
            active.inventory_receipt=remote_inventory_fault(r);
        }else{
            auto value=remote_inventory_outcome(r,*after,step,na::Status::applied);
            value.native_shared_quest_pickup=true;active.inventory_receipt=na::valid(value)?value:remote_inventory_fault(r);
        }
        active.shared_quest_before.reset();
        if(endpoint_.complete_checkpoint_native_inventory(*receipt,r.lease,*active.inventory_receipt))active.inventory_receipt.reset();
        return;
    }
    const auto before=remote_inventory_context()?remote_inventory_capture(r,step):std::nullopt;
    if(!before||!acknowledged_motion(handle(r),r.lease,r.member,r.managed->exact)){
        // Revoke the old provider stamp, not an already completed outcome.
        active.box_offer.reset();active.box_probe_at=0;active.shared_quest_offer.reset();active.shared_quest_probe_at=0;
        (void)endpoint_.stamp_checkpoint_native_inventory_host(*receipt,r.lease,{na::Status::denied});return;
    }
    const auto readiness=remote_inventory_outcome(r,*before,step,na::Status::idle);
    if(!endpoint_.stamp_checkpoint_native_inventory_host(*receipt,r.lease,readiness,
        remote_native_inventory::source_ready(readiness)?active.box_edition:0))return;
    if(active.inventory_receipt){
        if(endpoint_.complete_checkpoint_native_inventory(*receipt,r.lease,*active.inventory_receipt))active.inventory_receipt.reset();
        return;
    }
    if(active.inventory_medkit||active.inventory_pickup||active.inventory_drop)return;
    const bool handled=endpoint_.handle_checkpoint_native_inventory(*receipt,r.lease,[&](const na::Accepted& accepted)->na::Outcome{
        if(!r.managed->role_life.mark().same(role)||!remote_inventory_ack(r,accepted,step,true)||!remote_inventory_context())return {na::Status::stale};
        const auto now=remote_inventory_capture(r,step);if(!now||!(*now==*before))return {na::Status::stale};
        const auto verb=accepted.request().verb;
        if(verb==na::Verb::subscribe)return readiness;
        if(verb==na::Verb::refresh_weapon)return remote_inventory_outcome(r,*now,step,na::Status::applied);
        if(!remote_native_inventory::available(verb,readiness))return remote_inventory_outcome(r,*now,step,na::Status::denied);
        if(na::shared_quest_pickup_verb(verb)){
            if(!remote_inventory_peers(r,step)||!managed_pickup_origin(r)||!active.shared_quest_offer||!stock_quest_pickup::begin(*r.participant->actor_,role,*active.shared_quest_offer))
                return remote_inventory_outcome(r,*now,step,na::Status::denied);
            active.shared_quest_before=*now;active.shared_quest_offer.reset();active.shared_quest_probe_at=0;
            return {na::Status::pending};
        }
        if(na::repair_verb(verb))return remote_inventory_repair(r,*now,step,readiness);
        if(verb==na::Verb::fire_pm_flight)return remote_pm_discharge(r,*now,step,accepted);
        if(verb==na::Verb::reload_pm||verb==na::Verb::equip_pm||verb==na::Verb::holster_pm||verb==na::Verb::cycle_weapon||na::weapon_mode_verb(verb)||na::jacket_active_verb(verb)||na::echo_active_verb(verb)||na::medusa_belt_verb(verb))return remote_inventory_gear(r,*now,step,verb);
        if(remote_native_inventory::drop_supply(verb)||remote_native_inventory::drop_equipment(verb))return remote_inventory_drop_begin(r,*now,step,verb);
        if(remote_native_inventory::pickup_supply(verb))return remote_inventory_pickup_begin(r,*now,step,verb);
        if(verb==na::Verb::pickup_weapon||verb==na::Verb::pickup_ammo)return remote_inventory_pickup_begin(r,*now,step,verb);
        if(na::echo_verb(verb)||na::medusa_verb(verb)||remote_native_inventory::box_action(verb))return remote_inventory_pickup_begin(r,*now,step,verb);
        if(na::jacket_verb(verb))return remote_inventory_pickup_begin(r,*now,step,verb);
        if(na::treatment_verb(verb)||na::consume_verb(verb)){active.inventory_medkit.emplace(RemoteActive::InventoryMedication{accepted,readiness,step});return {na::Status::pending};}
        return {na::Status::denied};
    });
    if(!handled&&!active.inventory_medkit&&!active.inventory_pickup&&!active.inventory_drop&&!active.inventory_receipt)remote_host_transfer_begin(r,step);
}

// Only the actual protected remote Echo slot can run the pinned detector's
// original class/rank/range scan and stock artefact reveal. No local guessed
// scan, second detector, forced visibility or fabricated sound/particle.
void remote_echo_scan(Row& r,u64 step){
    if(!r.managed||!r.managed->remote_active||!r.participant||!r.participant->actor_||!remote_inventory_context()||
       !remote_inventory_new_writes_allowed()||!managed_supply::echo_scan::provider_ready())return;
    auto& m=*r.managed;auto& active=*m.remote_active;
    const auto now=managed_action_now();if(m.echo_scan_at&&(now<m.echo_scan_at||now-m.echo_scan_at<200))return;
    if(active.inventory_medkit||active.inventory_pickup||active.inventory_drop||active.inventory_receipt||active.host_menu_transfer||
       !acknowledged_motion(handle(r),r.lease,r.member,m.exact))return;
    const auto party=remote_condition_members();
    const auto before=remote_inventory_capture(r,step);
    if(!party||!before||!before->detector||!remote_echo_ready(r,*before,step,false))return;
    const auto peers=remote_inventory_peers(r,step);if(!peers)return;
    const auto role=m.role_life.mark();const auto bag=m.ruck->pickup_bag();
    m.echo_scan_at=now;bool attempted=false,ok=false;
    try{
        ok=m.ruck->visit_active_echo([&](const auto& e){return exact_supply(r,e);},
            [&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);},
            [&](auto& echo,const auto& child,u16 logical){
                return managed_supply::echo_scan::scan(echo,child,logical,*r.participant->actor_,attempted);
            });
        if(!attempted)return; // no world effect was entered
        const auto after=remote_inventory_capture(r,step);const auto actual_party=remote_condition_members();
        const auto others=remote_inventory_peers(r,step);
        bool same=actual_party&&actual_party->size()==party->size();
        if(same)for(std::size_t n=0;n<party->size();++n){const auto& a=(*party)[n];const auto& b=(*actual_party)[n];
            if(!a.lease.same_lifetime(b.lease)||!observer_action::same(a.binding,b.binding)||
               !remote_live_scene::same_grant(a.acknowledged,b.acknowledged)){same=false;break;}}
        if(!ok||!same||!after||!(*after==*before)||!others||!same_independent_equipment_peers(*peers,*others)||
           !m.role_life.mark().same(role)||!m.ruck->pickup_bag().same(bag))(void)remote_inventory_fault(r);
    }catch(...){if(attempted)(void)remote_inventory_fault(r);}
}

// Publish only the owner-specific actual native bag, not the original
// actor0 save state nor the previous aggregate OI outcome. This runs AFTER
// the existing native action/host gift frame; pending custody withdraws.
void remote_inventory_bag_stamp(Row& r,u64 step){
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
    const auto receipt=remote_inventory_receipt(r);if(!receipt)return;
    (void)endpoint_.stamp_checkpoint_native_bag_host(*receipt,r.lease,{});
    if(!endpoint_.checkpoint_native_bag_read_pending(*receipt,r.lease))return;
    const auto& active=*r.managed->remote_active;
    if(active.inventory_medkit||active.inventory_pickup||active.inventory_drop||active.inventory_receipt||active.host_menu_transfer||active.host_credit||
       !remote_inventory_context()||!acknowledged_motion(handle(r),r.lease,r.member,r.managed->exact))return;
    const auto actual=remote_inventory_capture(r,step);if(!actual)return;
    const auto source=r.managed->ruck->private_bag_edition(*actual,
        [&](const auto& e){return exact_supply(r,e);},
        [&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);});
    if(source)(void)endpoint_.stamp_checkpoint_native_bag_host(*receipt,r.lease,source);
#endif
}
