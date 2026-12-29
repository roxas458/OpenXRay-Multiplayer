// One closed ordinary consumable, passive gear or native stock-child gift between two actually admitted private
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
        if(active.inventory_medkit||active.inventory_pickup||active.inventory_drop||active.inventory_receipt||active.host_menu_transfer||
           (ready&&active.host_credit)||r.managed->wound_capture_fault||r.managed->medkit_fault)return {};
        u64 step{};if(!r.participant->body_native_exact(step)||step!=r.managed->applied_step)return {};
        const auto state=remote_inventory_capture(r,step,false);
        // Every live party member is a custody witness, but only the
        // actual sender/recipient must be eligible to move a closed ruck unit.
        // Capture the real supported worn/active state of observers unchanged.
        if(!state||!pending_inventory::managed_checkpoint_state(*state)||
           (ready&&!remote_condition_mutation_ready(r,*state,step)))return {};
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
    return !party.empty()&&party.size()<=bootstrap::max_managed_guests?std::optional<std::vector<GiftBag>>{std::move(party)}:std::nullopt;
}
bool remote_gift_writer_ready(const GiftBag& member){
    return member.row&&pending_inventory::managed_state(member.state)&&
        remote_inventory_mutation_ready(*member.row,member.state,member.step);
}
// This separate private-private path can preserve already equipped items.
// Host stock Take is an asynchronous public transaction and retains its
// stricter passive writer gate above.
bool remote_private_gift_writer_ready(const GiftBag& member){
    return member.row&&pending_inventory::managed_checkpoint_state(member.state)&&
        remote_condition_mutation_ready(*member.row,member.state,member.step);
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
bool remote_host_gift_reach(Row& sender)const{
    if(!managed_pickup_origin(sender)||!sender.participant||!sender.participant->actor_||!g_actor||!g_actor->g_Alive()||
       !g_pGamePersistent||!Level().ObjectSpace.GetStaticModel())return false;
    auto* a=sender.participant->actor_;if(a==g_actor)return false;
    namespace reach=resident::reach_geometry;reach::Eye eye;eye.foot=a->Position();a->Center(eye.origin);
    Fvector point;g_actor->Center(point);eye.direction.sub(point,eye.origin);const float distance=eye.direction.magnitude();
    if(!std::isfinite(distance)||distance<.025f)return false;eye.direction.mul(1.f/distance);
    return reach::visible(*Level().ObjectSpace.GetStaticModel(),Level().ObjectSpace.GetBoundingVolume(),
        g_pGamePersistent->SpatialSpace,eye,g_actor->Position(),point,[&](ISpatial& row){
            const auto* object=row.dcast_GameObject();return object!=a&&object!=g_actor&&resident::dynamic_walk::stock_blocker(row);});
}
remote_native_gift::Status remote_host_gift_begin(Row& sender,const remote_native_gift::Accepted& accepted,const std::vector<GiftBag>& before){
    namespace rg=remote_native_gift;namespace gear=managed_supply::reload;using S=rg::Status;
    const auto found=std::find_if(before.begin(),before.end(),[&](const auto& member){return member.row==&sender;});
    if(found==before.end()||!remote_gift_writer_ready(*found)||!found->source.same(accepted.before)||!remote_host_gift_reach(sender))return S::denied;
    const auto& a=*found;const auto logical=accepted.request.choice.logical;
    auto expected=a.state;
    auto item=std::find_if(expected.items.begin(),expected.items.end(),[&](const auto& row){return row.id==logical;});
    if(item==expected.items.end()||(!rg::ordinary_supply(item->kind)&&!rg::public_ammo_row(*item)&&!rg::public_equipment_row(*item))||
       !item->count||(rg::ordinary_supply(item->kind)&&item->condition!=1000))return S::denied;
    const auto kind=item->kind;
    const auto ammo=rg::public_ammo_row(*item)?std::optional<personal::Item>{*item}:std::nullopt;
    const auto gear_row=rg::public_equipment_row(*item)?std::optional<personal::Item>{*item}:std::nullopt;
    if(ammo){
        const auto debit=managed_supply::world_pickup::debit_private_stock_gift(a.state,logical);
        if(!debit||!sender.managed->remote_active->custody.gift_condition_continuity(*debit))return S::denied;
        expected=*debit;
    }else if(gear_row){
        if(expected.hand==logical||expected.outfit==logical||expected.detector==logical||expected.belt==logical)return S::denied;
        expected.items.erase(item);
        if(!sender.managed->remote_active->custody.gift_condition_continuity(expected))return S::denied;
    }else if(!--item->count)expected.items.erase(item);
    const auto unit=std::find_if(a.source.units.begin(),a.source.units.end(),[&](const auto& row){return row.logical==logical;});
    if(unit==a.source.units.end()||!unit->born.alive()||!pending_inventory::managed_state(expected))return S::denied;
    const auto born=unit->born;auto& m=*sender.managed;auto& active=*m.remote_active;auto& stock=*m.ruck;
    const auto plan=ground_native::prepare_host_supply_credit(*sender.participant->actor_,a.bag,kind,ammo,gear_row);
    if(!plan)return S::denied; // no factory or private mutation on unknown original callback
    std::vector<RemoteActive::HostCreditPeer> others;others.reserve(before.size()-1);
    for(const auto& member:before)if(member.row!=&sender){
        const auto receipt=remote_inventory_receipt(*member.row);
        if(!receipt||!endpoint_.checkpoint_native_gift_target_clear(*receipt,member.row->lease))return S::denied;
        others.push_back({member.row->lease,member.role,member.bag,member.source,member.visual,member.form});
    }
    const auto exact=[&](const auto& e){return exact_supply(sender,e);};
    const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(sender,e,t,b);};
    if(!gear::journal().begin(a.role))return S::denied;
    const auto fault=[&](){(void)remote_inventory_fault(sender);return S::recovery;};
    try{
        const auto withdrawal=gear_row?stock.begin_host_gear_withdrawal(*gear_row,exact):
            ammo?stock.begin_host_ammo_withdrawal(*ammo,exact):stock.begin_withdrawal(logical,kind,exact);
        if(!withdrawal){
            const auto actual=remote_gift_party(false);
            if(!actual||!remote_gift_same_party(before,*actual)||!gear::journal().finish(a.role))return fault();
            return S::denied;
        }
        // Physical source item no longer belongs to the usable guest
        // rucksack. Keep the same private CSE/child ticket in escrow while
        // the stock original public registration and actual actor0 Take run.
        if((gear_row?!stock.host_gear_escrow_matches(*withdrawal,*gear_row,born,exact,owned):
            ammo?!stock.host_ammo_escrow_matches(*withdrawal,*ammo,born,exact,owned):
            !stock.host_supply_escrow_matches(*withdrawal,logical,kind,born,exact,owned))||!complete_supply_scene(sender))return fault();
        const auto result=ground_native::begin_host_supply_credit(*sender.participant->actor_,*plan);
        if(result.status==ground_native::HostCreditStatus::denied){
            if(!stock.restore_withdrawal(*withdrawal,exact))return fault();
            const auto restored=remote_gift_party(false);
            if(!restored||!remote_gift_same_party(before,*restored)||!gear::journal().finish(a.role))return fault();
            return S::denied;
        }
        if(result.status!=ground_native::HostCreditStatus::waiting||!result.key)return fault();
        active.host_credit.emplace(RemoteActive::HostCredit{*result.key,*withdrawal,a.source,std::move(expected.items),
            std::move(others),a.role,a.bag,born,logical,a.visual,a.form});
        return S::pending; // no signed success until original actor0 local readback
    }catch(...){return fault();}
}
static bool remote_host_gift_removed(const RemoteActive::HostCredit& escrow,const remote_native_bag::Source& after){
    if(escrow.born.alive()||!escrow.bag.same(after.bag)||escrow.before.units.size()!=after.units.size()+1||
       !remote_native_bag::matches_captured_rows(after.image.rows,escrow.expected)||after.image.money!=escrow.before.image.money||
       after.image.hand!=escrow.before.image.hand||after.image.outfit!=escrow.before.image.outfit||
       after.image.detector!=escrow.before.image.detector||after.image.belt!=escrow.before.image.belt)return false;
    std::size_t n=0;bool removed=false;
    for(const auto& unit:escrow.before.units){
        if(unit.born.same_retirement_origin(escrow.born)){
            if(removed||unit.logical!=escrow.logical)return false;removed=true;continue;
        }
        if(n>=after.units.size()||unit.logical!=after.units[n].logical||!unit.born.same(after.units[n].born))return false;
        ++n;
    }
    return removed&&n==after.units.size();
}
void remote_host_gift_settle(Row& sender){
    namespace rg=remote_native_gift;namespace gear=managed_supply::reload;using S=rg::Status;
    auto& active=*sender.managed->remote_active;if(!active.host_credit)return;
    const auto receipt=remote_inventory_receipt(sender);auto& escrow=*active.host_credit;auto& stock=*sender.managed->ruck;
    const auto fault=[&](){
        if(receipt)(void)endpoint_.complete_checkpoint_native_gift(*receipt,sender.lease,S::recovery);
        active.host_credit.reset();(void)remote_inventory_fault(sender);
    };
    try{
        if(!receipt||!escrow.role.same(sender.managed->role_life.mark())||!escrow.bag.same(stock.pickup_bag())||
           !gear::journal().owns(escrow.role)||!remote_inventory_world(sender,false)||
           !escrow.born.alive())return fault();
        const auto exact=[&](const auto& e){return exact_supply(sender,e);};
        const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(sender,e,t,b);};
        const auto& ammo=escrow.key.plan.ammo;const auto& gear_row=escrow.key.plan.gear;
        if(gear_row&&!stock.host_gear_escrow_matches(escrow.withdrawal,*gear_row,escrow.born,exact,owned))return fault();
        if(ammo&&!stock.host_ammo_escrow_matches(escrow.withdrawal,*ammo,escrow.born,exact,owned))return fault();
        const auto result=ground_native::poll_host_supply_credit(escrow.key);
        if(result==ground_native::HostCreditStatus::waiting)return;
        if(result!=ground_native::HostCreditStatus::credited)return fault();
        // Actual native public CSE + local inventory and entire actor0
        // retained roster proved one new ordinary supply or exact whole
        // original box. Only now retire its matching private child ticket.
        const auto remove=[&](auto& e,const auto& t){return remove_supply(sender,e,t);};
        if(gear_row){
            if(!stock.commit_host_gear_escrow(escrow.withdrawal,*gear_row,escrow.born,exact,owned,remove)||!complete_supply_scene(sender))return fault();
            // The old passive expected row is intentionally absent now:
            // first independent native private-bag readback, then its
            // exact Handoff debit, then the ordinary full party census.
            const auto state=stock.capture(exact);
            const auto source=state?stock.private_bag_edition(*state,exact,owned):std::nullopt;
            if(!source||!remote_host_gift_removed(escrow,*source)||
               !active.custody.note_host_gear_credit(escrow.role,*gear_row,escrow.before.image,*state))return fault();
        }else if(ammo){
            if(!stock.commit_host_ammo_escrow(escrow.withdrawal,*ammo,escrow.born,exact,owned,remove))return fault();
        }else if(!stock.commit_host_supply_escrow(escrow.withdrawal,escrow.logical,escrow.key.plan.kind,escrow.born,exact,owned,remove))return fault();
        const auto after=remote_gift_party(false);
        if(!after||after->size()!=escrow.others.size()+1)return fault();
        const auto current=std::find_if(after->begin(),after->end(),[&](const auto& member){return member.row==&sender;});
        if(current==after->end()||!current->role.same(escrow.role)||!current->bag.same(escrow.bag)||
           current->visual!=escrow.visual||current->form!=escrow.form||!remote_host_gift_removed(escrow,current->source))return fault();
        // Other actual complete Handoff bag images unchanged. Their body
        // health/clock can naturally advance during the pending stock frame.
        for(const auto& old:escrow.others){
            const auto now=std::find_if(after->begin(),after->end(),[&](const auto& member){return member.row->lease.same_lifetime(old.lease);});
            if(now==after->end()||!now->role.same(old.role)||!now->bag.same(old.bag)||now->visual!=old.visual||
               now->form!=old.form||!old.source.same(now->source))return fault();
        }
        if(ammo&&!active.custody.note_host_ammo_credit(escrow.role,*ammo,escrow.before.image,current->state))return fault();
        if(!ground_native::finish_host_supply_credit(escrow.key)||!gear::journal().finish(escrow.role)||
           !endpoint_.complete_checkpoint_native_gift(*receipt,sender.lease,S::applied))return fault();
        active.host_credit.reset();
    }catch(...){fault();}
}
remote_native_gift::Status remote_gift_transfer(Row& sender,const remote_native_gift::Accepted& accepted){
    namespace rg=remote_native_gift;namespace gear=managed_supply::reload;namespace wp=managed_supply::world_pickup;
    using S=rg::Status;
    if(!remote_inventory_context()||!remote_inventory_new_writes_allowed()||!accepted.before.valid()||
       !rg::selectable_for(accepted.before.image,accepted.request.choice.logical,accepted.request.choice.target))return S::denied;
    auto before=remote_gift_party(true);if(!before)return S::denied;
    if(accepted.request.choice.target.slot==1)return remote_host_gift_begin(sender,accepted,*before);
    // Use the very same actual attached stable slot as the signed party
    // renderer. An absent approved member still reserves its own slot; a
    // new invitation may append but never shift current player identities.
    std::size_t src=before->size(),dst=before->size();
    for(std::size_t i=0;i<before->size();++i){
        auto& row=*(*before)[i].row;
        if(&row==&sender)src=i;
        const auto& t=accepted.request.choice.target;const auto& exact=row.managed->exact.managed;
        const auto slot=endpoint_.checkpoint_native_member_slot(row.lease,row.member);
        if(!slot)return S::denied;
        if(*slot==t.slot&&exact&&exact->birth==t.birth&&exact->role==t.role){if(dst!=before->size())return S::denied;dst=i;}
    }
    if(src>=before->size()||dst>=before->size()||src==dst)return S::denied;
    const auto& a=(*before)[src];const auto& b=(*before)[dst];auto& receiver=*b.row;
    if(!remote_private_gift_writer_ready(a)||!remote_private_gift_writer_ready(b)||!a.source.same(accepted.before)||!remote_gift_reach(sender,receiver))return S::denied;
    // The target may have a separate exact action/dialogue receipt. Never
    // mutate a bag that has such a pending operation or an ongoing vote.
    for(const auto& member:*before)if(member.row!=&sender){
        const auto current=remote_inventory_receipt(*member.row);
        if(!current||!endpoint_.checkpoint_native_gift_target_clear(*current,member.row->lease))return S::denied;
    }
    auto after_a=a.state;const auto logical=accepted.request.choice.logical;
    auto item=std::find_if(after_a.items.begin(),after_a.items.end(),[&](const auto& row){return row.id==logical;});
    if(item==after_a.items.end()||!item->count)return S::denied;
    const bool typed=rg::private_stock_item(item->kind);
    if(typed?!rg::private_stock_row(*item):
       ((!rg::ordinary_supply(item->kind)&&!rg::private_passive_gear(item->kind))||
        (item->kind==personal::Kind::jacket?!managed_supply::jacket_recipe::owned_item(*item):item->condition!=1000)))return S::denied;
    const auto selected_item=*item;const auto kind=item->kind;
    if(typed){
        // A reserve box is one child, not one cartridge. Remove its
        // entire actual row, preserving exact count and descriptor.
        const auto debit=wp::debit_private_stock_gift(a.state,logical);if(!debit)return S::denied;
        after_a=*debit;
    }else{
        const auto debit=wp::debit_private_gift(a.state,logical);if(!debit)return S::denied;
        after_a=*debit;
    }
    const auto after_b=wp::project_gift(b.state,selected_item);
    if(!after_b||!pending_inventory::managed_checkpoint_state(after_a)||!pending_inventory::managed_checkpoint_state(*after_b)||
       !sender.managed->remote_active->custody.gift_condition_continuity(after_a)||
       !receiver.managed->remote_active->custody.gift_condition_continuity(*after_b))return S::denied;
    // Unlike ordinary stackable supplies, several independently-owned
    // carriers may have the same kind/section. Find only the added row.
    const auto first_kind=std::find_if(after_b->items.begin(),after_b->items.end(),[kind](const auto& row){return row.kind==kind;});
    const auto* received_row=typed?wp::received_private_stock_gift(b.state,*after_b,selected_item):
        (first_kind==after_b->items.end()?nullptr:&*first_kind);
    const auto unit=std::find_if(a.source.units.begin(),a.source.units.end(),[&](const auto& row){return row.logical==logical;});
    if(!received_row||unit==a.source.units.end()||!unit->born.alive())return S::denied;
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
        const auto moved=from.transfer_one(to,logical,kind,forward,exact,current);
        bool gear_committed=false;
        if(moved&&(rg::private_passive_gear(kind)||typed)){
            if(!current())return fault(); // lost owner receipt: no speculative inverse on an unknown pair
            // Old Handoffs correctly deny a passive gear disappearance or
            // appearance until both actual owner images/child tickets agree.
            // Read only these two exact protected bags, during the same owner
            // journal and frame, and make the paired metadata change once.
            const auto one=from.private_bag_edition(after_a,[&](const auto& e){return exact_supply(sender,e);},
                [&](const auto& e,const auto& t,const auto& b){return owned_supply(sender,e,t,b);});
            const auto two=to.private_bag_edition(*after_b,[&](const auto& e){return exact_supply(receiver,e);},
                [&](const auto& e,const auto& t,const auto& b){return owned_supply(receiver,e,t,b);});
            if(current()&&one&&two&&remote_gift_moved_units(a.source,*one,born,logical,false)&&
               remote_gift_moved_units(b.source,*two,born,received_row->id,true)&&
               sender.participant->actor_->Visual()==a.visual&&sender.participant->actor_->GetCForm()==a.form&&
               receiver.participant->actor_->Visual()==b.visual&&receiver.participant->actor_->GetCForm()==b.form){
                auto& source=sender.managed->remote_active->custody;auto& target=receiver.managed->remote_active->custody;
                gear_committed=typed?
                    managed_supply::Handoff::note_private_stock_gift_pair(source,target,a.role,b.role,kind,logical,a.state,b.state,after_a,*after_b):
                    managed_supply::Handoff::note_private_gear_gift_pair(source,target,a.role,b.role,kind,logical,a.state,b.state,after_a,*after_b);
            }
            // No Handoff was altered on denial: exact physical inverse.
            if(!gear_committed){
                if(!to.return_exact(from,*moved,reverse,exact,current))return fault();
                const auto restored=remote_gift_party(false);
                if(!restored||!remote_gift_same_party(*before,*restored)||!gear::journal().finish(role))return fault();
                return S::denied;
            }
        }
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
            if(gear_committed)return fault(); // actual pair expectations advanced; shared recovery, not speculative second move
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
    for(auto& row:rows_)if(row&&row->managed&&row->managed->remote_active&&row->managed->remote_active->host_credit){
        remote_host_gift_settle(*row);return; // pending real public custody first, no second mutation
    }
    for(auto& row:rows_)if(row&&row->managed&&row->managed->remote_active){
        const auto receipt=remote_inventory_receipt(*row);if(!receipt)continue;
        if(endpoint_.handle_checkpoint_native_gift(*receipt,row->lease,[&](const remote_native_gift::Accepted& req){
            return remote_gift_transfer(*row,req);
        }))return; // one global signed mutation per actual complete cohort frame
    }
#endif
}
