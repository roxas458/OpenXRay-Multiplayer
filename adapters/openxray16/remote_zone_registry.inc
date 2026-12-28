#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
// A complete attached native role scope is proved independently from the
// scene/visual stream. Only a genuine stock zone callback can request entry.
template<class Visitor>bool visit_remote_zone(const Lease* selected,Visitor&& inspect){
    if(thread_!=std::this_thread::get_id()||frame_active_||!remote_pending_mode_||!remote_inventory_context()||
       !remote_inventory_new_writes_allowed())return false;
    struct End{bool& flag;~End(){flag=false;}} end{frame_active_};frame_active_=true;
    const auto party=remote_condition_members();if(!party)return false;
    const auto same_party=[&]{
        const auto actual=remote_condition_members();
        if(!actual||actual->size()!=party->size()||!remote_inventory_context()||!remote_inventory_new_writes_allowed())return false;
        for(std::size_t n=0;n<party->size();++n){const auto& a=(*party)[n];const auto& b=(*actual)[n];
            if(!a.lease.same_lifetime(b.lease)||!observer_action::same(a.binding,b.binding)||
               !remote_live_scene::same_grant(a.acknowledged,b.acknowledged))return false;
        }return true;
    };
    // Prove all actual bodies before exposing even one selected owner.
    for(const auto& member:*party)if(!remote_condition_row(member.lease))return false;
    bool visited=false;
    for(const auto& member:*party){
        if(selected&&!member.lease.same_lifetime(*selected))continue;
        if(!same_party())return false;
        auto* r=remote_condition_row(member.lease);
        if(!r||!r->actor||!r->participant||!r->managed||!r->managed->solved)return false;
        const auto h=handle(*r);const auto exact=r->managed->exact;const auto role=r->managed->role_life.mark();
        const auto pose=native_observation(*r);const auto sample=solved_body_observation(h,member.lease,member.binding,exact);
        if(!pose||!sample)return false;
        const auto solved=*r->managed->solved;visited=true;
        inspect(*this,static_cast<const CActor&>(*r->participant->actor_),static_cast<const CSE_ALifeCreatureActor&>(*r->actor),
            member.lease,*pose,solved);
        const auto after=solved_body_observation(h,member.lease,member.binding,exact);
        r=find(h);
        if(!same_party()||!after||!(after->solved==sample->solved)||!(after->sample==sample->sample)||
           !r||!r->managed||!r->managed->role_life.mark().same(role)||!remote_condition_row(member.lease))return false;
    }
    return visited&&same_party();
}
std::optional<personal::State> remote_zone_state(Row& r,u64 step){
    const auto state=remote_inventory_capture(r,step);
    if(!state||!remote_zone_condition::durable(*state)||!r.managed||!r.participant||!r.participant->actor_||
       !r.managed->wound_known||!r.managed->metabolism_known||!r.managed->psy_known||
       guest_motion::living_health(r.participant->actor_->GetfHealth())!=std::optional<u16>{state->health})return {};
    return state;
}
// Actual original CoP field with the guest's exact committed
// stock outfit. A read-only native owner/custody proof, not another native
// effect source. The genuine field callback independently proves its dose.
std::optional<personal::State> remote_worn_field_state(Row& r,u64 step){
    const auto state=remote_inventory_capture(r,step);
    if(!state||!pending_inventory::managed_worn_checkpoint_state(*state)||!state->survival||
       !managed_survival::valid(*state->survival)||state->survival->anabiotic||
       !r.managed||!r.participant||!r.participant->actor_||!r.participant->committed_jacket()||
       !r.managed->wound_known||!r.managed->metabolism_known||!r.managed->psy_known||
       guest_motion::living_health(r.participant->actor_->GetfHealth())!=std::optional<u16>{state->health})return {};
    return state;
}
bool remote_worn_field_ready(Row& r,u64 step,const personal::State& before,ALife::EHitType type,std::optional<float> power={}){
    if(!r.managed||!r.managed->remote_active||!r.managed->ruck||!r.participant||!r.participant->actor_||
       !before.native_worn||r.participant->wound_medicine_.active()||!managed_zone_stock::field_hit_hook_absent())return false;
    const auto& active=*r.managed->remote_active;const auto& m=*r.managed;
    if(active.inventory_medkit||active.inventory_pickup||active.inventory_receipt||active.host_menu_transfer||active.host_credit||
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT)
       active.quest_handoff||
#endif
       m.medkit.active()||m.medkit_request||m.drop_pending||m.independent_ground)return false;
    auto& p=*r.participant;auto& bag=*r.managed->ruck;
    const auto exact=[&](const auto& e){return exact_supply(r,e);};
    const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
    const auto current=remote_worn_field_state(r,step);const auto* jacket=bag.exact_worn_jacket(exact,owned);
    return current&&*current==before&&jacket&&jacket==p.committed_jacket()&&
        remote_jacket_condition_source(r,m.role_life.mark(),before)&&p.prepare_zone_damage(type,jacket,true)&&
        (!power||(p.actor_->HitArtefactsOnBelt(*power,type)==*power&&bag.preview_stock_field(exact,owned,*power,type)));
}
Row* remote_zone_owner(const CActor& target,const Observation& pose,u64 step,ALife::EHitType type,bool field){
    const bool worn_field=target.GetOutfit()&&field&&managed_zone_damage::stock_field_type(type);
    if(!remote_inventory_context()||!remote_inventory_new_writes_allowed()||!step||(target.GetOutfit()&&!worn_field)||
       &target==g_actor||!target.g_Alive()||!native_guest_actor::valid(pose))return nullptr;
    const auto party=remote_condition_members();if(!party)return nullptr;
    for(const auto& member:*party)if(member.binding.player()==pose.member){
        auto* r=remote_condition_row(member.lease);
        if(!r||!r->managed||!r->managed->remote_active||!r->participant||r->participant->actor_!=&target||
           !r->managed->damage_armed||!r->managed->zones.ready()||r->managed->damage_order==UINT64_MAX||
           r->managed->solved->step!=step||r->managed->applied_step!=step||!r->participant->primary_motion_pair(false))return nullptr;
        const auto actual=native_observation(*r);
        if(!actual||!native_guest_actor::same_identity(*actual,pose)||!(actual->body==pose.body)||actual->pitch!=pose.pitch)return nullptr;
        const auto& m=*r->managed;const auto& active=*m.remote_active;
        if(active.inventory_medkit||active.inventory_pickup||active.inventory_receipt||active.host_menu_transfer||
           m.medkit.active()||m.medkit_request||m.drop_pending||m.independent_ground||r->participant->wound_medicine_.active())return nullptr;
        if(worn_field){
            const auto before=remote_worn_field_state(*r,step);
            if(!before||!remote_worn_field_ready(*r,step,*before,type))return nullptr;
        }else if(!remote_zone_state(*r,step)||!r->participant->prepare_zone_damage(type))return nullptr;
        return r;
    }
    return nullptr;
}
// StockRuck captures require the real private CActor and its paired CSE
// to agree on the living solver's exact permille. A wound tick or a stock
// condition hit can change native HP before ordinary pose publication.
// Mirror only the actual selected living native body's current HP, never
// a peer value or an invented new solved frame.
std::optional<u16> remote_condition_health(Row& r,u64 step){
    if(!remote_inventory_world(r)||!remote_inventory_receipt(r)||!r.actor||!r.participant||!r.participant->actor_||
       r.actor->ID!=r.participant->actor_->ID()||!r.participant->actor_->g_Alive())return {};
    u64 physical{};if(!r.participant->body_native_exact(physical)||physical!=step)return {};
    const auto native_hp=r.participant->actor_->GetfHealth();
    const auto hp=guest_motion::living_health(native_hp);
    if(!hp||r.actor->get_killer_id()!=UINT16_MAX)return {};
    r.actor->set_health(native_hp);
    return r.actor->get_health()==native_hp&&guest_motion::living_health(r.actor->get_health())==hp?hp:std::nullopt;
}
// Settle ONE genuine BI_NONE field or material dose with its own local wear proof. A native
// group of 1..3 identical stock doses must never reuse the first armor
// coefficient after the earlier hit changed its real condition.
bool remote_worn_stock_dose(Row& r,float power,ALife::EHitType type,u64 step,bool material,
        const HostParticipant::MaterialDose& mutate,std::optional<personal::State>* settled=nullptr){
    if(settled)settled->reset();
    if(!mutate||!managed_zone_damage::stock_field_type(type)||(material&&type!=ALife::eHitTypeRadiation)||
       !r.managed||!r.managed->ruck||!r.participant||!r.actor||!remote_condition_health(r,step))return false;
    const auto before=remote_worn_field_state(r,step);
    if(!before||!remote_worn_field_ready(r,step,*before,type,power))return false;
    auto& p=*r.participant;auto& bag=*r.managed->ruck;
    const auto h=handle(r);const auto role=r.managed->role_life.mark();const auto scope=r.managed->exact;
    const auto exact=[&](const auto& e){return exact_supply(r,e);};
    const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
    const auto current=[&](){u64 actual{};return find(h)==&r&&r.managed&&r.managed->remote_active&&r.managed->ruck.get()==&bag&&r.participant.get()==&p&&
        r.managed->role_life.mark().same(role)&&guest_story::same_owner_scope(r.managed->exact,scope)&&
        remote_inventory_world(r)&&remote_inventory_receipt(r)&&p.body_native_exact(actual)&&actual==step&&complete_supply_scene(r);};
    auto proof=bag.prepare_stock_armor_wear(role,exact,owned,power,static_cast<s16>(BI_NONE),0.f,true,type,false,!material,material);
    if(!proof||!proof->preview)return false;
    const auto* jacket=bag.armor_wear_current(*proof,exact,owned);
    if(!jacket||jacket!=p.committed_jacket()||!current())return false;
    const managed_projectile::ArmorImpact armor{jacket,proof->preview->effective,proof->preview->add_wound};
    bool attempted=false;
    if(!mutate(armor,attempted)||!attempted){
        if(!attempted)bag.cancel_stock_armor_wear(*proof,exact,owned);
        return false;
    }
    auto receipt=bag.finish_stock_armor_wear(*proof,exact,owned);
    if(!receipt||!current())return false;
    // The existing exact private terminal edge alone rolls back the party.
    if(!p.actor_->g_Alive())return !material&&std::isfinite(p.actor_->GetfHealth())&&p.actor_->GetfHealth()<=0.f;
    const auto hp=remote_condition_health(r,step);
    const auto after=hp?bag.capture(exact):std::nullopt;
    if(!after||after->health!=*hp||!current()||!remote_jacket_condition_settle(r,role,*before,*after,*receipt))return false;
    const auto audited=remote_worn_field_state(r,step);
    if(!audited||*audited!=*after||!current())return false;
    if(settled)*settled=*after;
    return true;
}
bool remote_worn_field_dose(Row& r,const managed_zone_damage::Impact& dose,u64 step){
    if(!managed_zone_damage::valid(dose)||!dose.field||!managed_zone_damage::field_kind(dose.type)||
       dose.count!=1||dose.bone!=BI_NONE||!r.participant)return false;
    const auto type=managed_zone_damage::stock_type(dose.type);if(!type)return false;
    return remote_worn_stock_dose(r,dose.power,*type,step,false,[&](const auto& armor,bool& attempted){
        return r.participant->apply_zone_damage(dose,&armor,&attempted);
    });
}
// Previously paid source/step remains local only. Do not lose a real accepted
// dose if a different guest departs while this exact owner advances. The
// genuine next role/ACK, native body and immutable Handoff still must agree.
bool remote_zone_settle(Row& r,const managed_zone_damage::Impact& hit,u64 step){
    const auto fault=[&]{const auto load=managed_scripted_emission::native_load_serial();remote_fault_load_=load?load:UINT64_MAX;return false;};
    try{
        if(!remote_inventory_world(r)||!remote_inventory_receipt(r)||!r.managed||!r.participant||!r.participant->actor_||
           !r.managed->exact.managed||hit.step!=r.managed->applied_step||hit.step>=step)return fault();
        const auto role=r.managed->role_life.mark(),bag=r.managed->ruck->pickup_bag();
        if(!remote_condition_health(r,step))return fault();
        if(r.participant->actor_->GetOutfit()){
            if(!managed_zone_damage::valid(hit)||!hit.field||!managed_zone_damage::field_kind(hit.type))return fault();
            auto dose=hit;dose.count=1; // exactly the stock accepted field count, not synthetic elapsed time
            for(u8 i=0;i<hit.count;++i){
                if(!remote_worn_field_dose(r,dose,step)||!r.managed->role_life.mark().same(role)||!r.managed->ruck->pickup_bag().same(bag))return fault();
                if(!r.participant->actor_->g_Alive())return complete_supply_scene(r)?true:fault();
            }
            return r.participant->apply_zone_motion(hit,step)?true:fault();
        }
        const auto before=remote_zone_state(r,step);
        if(!before||r.participant->actor_->GetOutfit()||!r.participant->apply_zone_damage(hit)||
           !r.managed->role_life.mark().same(role)||!r.managed->ruck->pickup_bag().same(bag))return fault();
        auto& p=*r.participant;
        if(!p.actor_->g_Alive()){
            // Actual native condition terminal edge, not synthetic death from
            // a packet. Caller samples the original acknowledged life owner.
            return std::isfinite(p.actor_->GetfHealth())&&p.actor_->GetfHealth()<=0.f&&complete_supply_scene(r)?true:fault();
        }
        const auto hp=remote_condition_health(r,step);
        if(!hp)return fault();
        const auto after=remote_zone_state(r,step);
        if(!after||*hp!=after->health||!remote_zone_condition::settled(*before,*after,hit.type))return fault();
        if(!p.apply_zone_motion(hit,step))return fault();
        return true; // actual stock motion was applied exactly once, only while alive
    }catch(...){return fault();}
}
// Stock material contact already resolves its exact source, timing and
// condition delta. Audit the actual Handoff only if a real dose is payable;
// a no-dose clock rebase does not need or acquire a mutation permit.
bool remote_material_radiation(Row& r,u64 after_step,u64 step){
    const auto fault=[&]{const auto load=managed_scripted_emission::native_load_serial();remote_fault_load_=load?load:UINT64_MAX;return false;};
    try{
        if(!r.managed||!r.managed->remote_active||!r.managed->ruck||!r.participant||!r.actor)return fault();
        std::optional<personal::State> before,worn_after;
        const bool worn=r.participant->actor_&&r.participant->actor_->GetOutfit();
        const auto role=r.managed->role_life.mark(),bag=r.managed->ruck->pickup_bag();
        if(!r.participant->apply_material_radiation(after_step,step,[&]{
            if(!remote_condition_health(r,step))return false;
            if(worn){
                before=remote_worn_field_state(r,step);
                return before&&remote_worn_field_ready(r,step,*before,ALife::eHitTypeRadiation);
            }
            before=remote_zone_state(r,step);return before.has_value();
        },worn?HostParticipant::MaterialWear{[&](float power,const HostParticipant::MaterialDose& mutate){
            return remote_worn_stock_dose(r,power,ALife::eHitTypeRadiation,step,true,mutate,&worn_after);
        }}:HostParticipant::MaterialWear{}))return fault();
        if(!before)return true;
        if(!r.managed->role_life.mark().same(role)||!r.managed->ruck->pickup_bag().same(bag))return fault();
        if(worn){
            const auto actual=remote_worn_field_state(r,step);
            return actual&&worn_after&&*actual==*worn_after?true:fault();
        }
        const auto actual=remote_zone_state(r,step);
        return actual&&remote_zone_condition::settled(*before,*actual,managed_zone_damage::Kind::radiation)?true:fault();
    }catch(...){return fault();}
}
#endif
