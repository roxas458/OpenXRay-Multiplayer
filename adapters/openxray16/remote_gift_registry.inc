// One closed ordinary medkit gift between two actually admitted private
// stock rucks. No public spawn, stock actor0 copy, player-supplied native ID,
// Lua callback or mediated ledger-only mutation. The actual CSE, local
// CFoodItem/CMedkit and birth move together with a fresh Gate child ticket.
struct GiftBag {
    Row* row{};u64 step{};lifetime::Mark role,bag;
    personal::State state;remote_native_bag::Source source;
    const void* visual{};const void* form{};
};
std::optional<std::vector<GiftBag>> remote_gift_party(bool ready){
    if(frame_active_||!gate_ready()||!remote_pending_mode_||thread_!=std::this_thread::get_id())return {};
    std::vector<GiftBag> party;party.reserve(bootstrap::max_managed_guests);
    for(auto& row:rows_)if(row){
        auto& r=*row;
        if(!r.managed||!r.managed->remote_active||!r.participant||!r.managed->ruck||!r.row_ticket||
           !remote_inventory_receipt(r)||!acknowledged_motion(handle(r),r.lease,r.member,r.managed->exact))return {};
        const auto& active=*r.managed->remote_active;
        if(active.inventory_medkit||active.inventory_pickup||active.inventory_receipt||active.host_menu_transfer||
           r.managed->wound_capture_fault||r.managed->medkit_fault)return {};
        u64 step{};if(!r.participant->body_native_exact(step)||step!=r.managed->applied_step)return {};
        const auto state=remote_inventory_capture(r,step,false);
        if(!state||state->native_worn||!pending_inventory::managed_state(*state)||
           (ready&&!remote_inventory_mutation_ready(r,*state,step)))return {};
        const auto proof=r.managed->ruck->private_bag_edition(*state,
            [&](const auto& e){return exact_supply(r,e);},[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);});
        if(!proof||(!party.empty()&&step!=party.front().step))return {};
        if(!party.empty()){
            const auto& base=*party.front().row->managed->remote_active;
            if(!managed_supply::same_stock_world(base.world,active.world)||base.world.epoch!=active.world.epoch||
               !resident_inventory::same_checkpoint(base.durable.checkpoint,active.durable.checkpoint)||
               !pending_inventory::same_members(base.durable.group,active.durable.group))return {};
        }
        party.push_back({&r,step,r.managed->role_life.mark(),proof->bag,*state,*proof,
            r.participant->actor_->Visual(),r.participant->actor_->GetCForm()});
    }
    return party.size()>=2&&party.size()<=bootstrap::max_managed_guests?std::optional<std::vector<GiftBag>>{std::move(party)}:std::nullopt;
}
bool remote_gift_reach(Row& from,Row& to)const{
    if(&from==&to||!managed_pickup_origin(from)||!managed_pickup_origin(to)||!g_pGamePersistent||
       !Level().ObjectSpace.GetStaticModel()||!from.participant||!to.participant)return false;
    auto* a=from.participant->actor_;auto* b=to.participant->actor_;
    if(!a||!b||a==b||a==g_actor||b==g_actor||!a->g_Alive()||!b->g_Alive())return false;
    namespace reach=resident::reach_geometry;reach::Eye eye;eye.foot=a->Position();a->Center(eye.origin);
    Fvector point;b->Center(point);eye.direction.sub(point,eye.origin);const float distance=eye.direction.magnitude();
    if(!std::isfinite(distance)||distance<.025f)return false;eye.direction.mul(1.f/distance);
    return reach::visible(*Level().ObjectSpace.GetStaticModel(),Level().ObjectSpace.GetBoundingVolume(),
        g_pGamePersistent->SpatialSpace,eye,b->Position(),point,[&](ISpatial& row){
            const auto* object=row.dcast_GameObject();return object!=a&&object!=b&&resident::dynamic_walk::stock_blocker(row);});
}
static bool remote_gift_same_owner(const GiftBag& a,const GiftBag& b){
    return a.row==b.row&&a.step==b.step&&a.role.same(b.role)&&a.bag.same(b.bag)&&a.visual==b.visual&&a.form==b.form;
}
static bool remote_gift_same_party(const std::vector<GiftBag>& before,const std::vector<GiftBag>& after){
    if(before.size()!=after.size())return false;
    for(std::size_t n=0;n<before.size();++n)if(!remote_gift_same_owner(before[n],after[n])||
       !(before[n].state==after[n].state)||!before[n].source.same(after[n].source))return false;
    return true;
}
static bool remote_gift_moved_units(const remote_native_bag::Source& before,const remote_native_bag::Source& after,
        const lifetime::Mark& moved,std::uint16_t logical,bool receive){
    if(!before.bag.same(after.bag)||!moved.alive()||
       (receive?after.units.size()!=before.units.size()+1:before.units.size()!=after.units.size()+1))return false;
    const auto& longer=receive?after.units:before.units;const auto& shorter=receive?before.units:after.units;
    std::size_t n=0;bool found=false;
    for(const auto& unit:longer){
        if(unit.born.same(moved)){if(found||unit.logical!=logical)return false;found=true;continue;}
        if(n>=shorter.size()||shorter[n].logical!=unit.logical||!shorter[n].born.same(unit.born))return false;++n;
    }
    return found&&n==shorter.size();
}
remote_native_gift::Status remote_gift_transfer(Row& sender,const remote_native_gift::Accepted& accepted){
    namespace rg=remote_native_gift;namespace gear=managed_supply::reload;namespace wp=managed_supply::world_pickup;
    using S=rg::Status;
    if(!remote_inventory_context()||!remote_inventory_new_writes_allowed()||!accepted.before.valid()||
       !rg::selectable(accepted.before.image,accepted.request.choice.logical))return S::denied;
    auto before=remote_gift_party(true);if(!before)return S::denied;
    // Party display slots are GUID-sorted actual active members, not ENet
    // lease peer numbers. Reconstruct the same stable signed party ordering.
    std::vector<personal::Guid> approved;approved.reserve(before->size());
    for(const auto& member:*before)approved.push_back(member.row->member.player());
    std::sort(approved.begin(),approved.end());
    if(std::adjacent_find(approved.begin(),approved.end())!=approved.end())return S::denied;
    std::size_t src=before->size(),dst=before->size();
    for(std::size_t i=0;i<before->size();++i){
        auto& row=*(*before)[i].row;
        if(&row==&sender)src=i;
        const auto& t=accepted.request.choice.target;const auto& exact=row.managed->exact.managed;
        const auto stable=std::lower_bound(approved.begin(),approved.end(),row.member.player());
        if(stable==approved.end()||*stable!=row.member.player())return S::denied;
        const auto slot=std::uint8_t(2+std::distance(approved.begin(),stable));
        if(slot==t.slot&&exact&&exact->birth==t.birth&&exact->role==t.role)dst=i;
    }
    if(src>=before->size()||dst>=before->size()||src==dst)return S::denied;
    const auto& a=(*before)[src];const auto& b=(*before)[dst];auto& receiver=*b.row;
    if(!a.source.same(accepted.before)||!remote_gift_reach(sender,receiver))return S::denied;
    // The target may have a separate exact action/dialogue receipt. Never
    // mutate a bag that has such a pending operation or an ongoing vote.
    for(const auto& member:*before)if(member.row!=&sender){
        const auto current=remote_inventory_receipt(*member.row);
        if(!current||!endpoint_.checkpoint_native_gift_target_clear(*current,member.row->lease))return S::denied;
    }
    auto after_a=a.state;const auto logical=accepted.request.choice.logical;
    auto item=std::find_if(after_a.items.begin(),after_a.items.end(),[&](const auto& row){return row.id==logical;});
    if(item==after_a.items.end()||item->kind!=personal::Kind::medkit||!item->count||item->condition!=1000)return S::denied;
    if(!--item->count)after_a.items.erase(item);
    const auto after_b=wp::project(b.state,personal::Kind::medkit);
    if(!after_b||!pending_inventory::managed_state(after_a)||!pending_inventory::managed_state(*after_b))return S::denied;
    const auto received_row=std::find_if(after_b->items.begin(),after_b->items.end(),[](const auto& row){return row.kind==personal::Kind::medkit;});
    const auto unit=std::find_if(a.source.units.begin(),a.source.units.end(),[&](const auto& row){return row.logical==logical;});
    if(received_row==after_b->items.end()||unit==a.source.units.end()||!unit->born.alive())return S::denied;
    const auto born=unit->born;auto& from=*sender.managed->ruck;auto& to=*receiver.managed->ruck;
    const auto role=a.role;const auto fault=[&](){(void)remote_inventory_fault(sender);(void)remote_inventory_fault(receiver);return S::recovery;};
    if(!sender.row_ticket||!receiver.row_ticket||!gate_||!gear::journal().begin(role))return S::denied;
    try{
        const managed_supply::StockRuck::TransferScope forward{*gate_,lifecycle_life_.mark(),*sender.row_ticket,*receiver.row_ticket},
            reverse{*gate_,lifecycle_life_.mark(),*receiver.row_ticket,*sender.row_ticket};
        const auto exact=[&](const auto& e){return exact_supply(sender,e)&&exact_supply(receiver,e);};
        const auto current=[&]{
            if(!gear::journal().owns(role)||!gate_ready()||!remote_inventory_world(sender,false)||!remote_inventory_world(receiver,false)||
               !remote_inventory_receipt(sender)||!remote_inventory_receipt(receiver)||
               !sender.managed->role_life.mark().same(a.role)||!receiver.managed->role_life.mark().same(b.role)||
               !from.pickup_bag().same(a.bag)||!to.pickup_bag().same(b.bag)||!remote_gift_reach(sender,receiver))return false;
            return complete_supply_scene(sender)&&complete_supply_scene(receiver);
        };
        // Same exact native object/CSE/child birth travels through the
        // protected Gate's move_child; no grant_removed_supply or spawn.
        const auto moved=from.transfer_one(to,logical,personal::Kind::medkit,forward,exact,current);
        const auto actual=remote_gift_party(false);
        if(!moved){
            if(!actual||!remote_gift_same_party(*before,*actual)||!gear::journal().finish(role))return fault();
            return S::denied;
        }
        bool verified=actual&&actual->size()==before->size();
        if(verified)for(std::size_t n=0;n<before->size();++n){
            const auto& prior=(*before)[n];const auto& next=(*actual)[n];
            if(!remote_gift_same_owner(prior,next)){verified=false;break;}
            if(n==src)verified=next.state==after_a&&remote_gift_moved_units(prior.source,next.source,born,logical,false);
            else if(n==dst)verified=next.state==*after_b&&remote_gift_moved_units(prior.source,next.source,born,received_row->id,true);
            else verified=next.state==prior.state&&next.source.same(prior.source);
            if(!verified)break;
        }
        // Both actual capture() calls above independently checked their own
        // durable Handoff::snapshot_live. If any final proof disagrees, the
        // exact inverse must restore both original native memberships or
        // preserve the common recovery fault. Never credit another unit.
        if(!verified){
            if(!to.return_exact(from,*moved,reverse,exact,current))return fault();
            const auto restored=remote_gift_party(false);
            if(!restored||!remote_gift_same_party(*before,*restored)||!gear::journal().finish(role))return fault();
            return S::denied;
        }
        if(!gear::journal().finish(role))return fault();
        const auto target=remote_inventory_receipt(receiver);
        if(!target||!endpoint_.revoke_checkpoint_native_gift_target_bag(*target,receiver.lease))return fault();
        return S::applied;
    }catch(...){return fault();}
}
void drive_authenticated_gifts(){
#if defined(OXRMP_CHECKPOINT_NATIVE_GIFT_PRESENT)
    if(frame_active_||!gate_ready())return;
    for(auto& row:rows_)if(row&&row->managed&&row->managed->remote_active){
        const auto receipt=remote_inventory_receipt(*row);if(!receipt)continue;
        if(endpoint_.handle_checkpoint_native_gift(*receipt,row->lease,[&](const remote_native_gift::Accepted& req){
            return remote_gift_transfer(*row,req);
        }))return; // one global signed mutation per actual complete cohort frame
    }
#endif
}
