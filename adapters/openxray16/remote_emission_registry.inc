// Remote stock condition transactions. The complete attached socket roster,
// actual local native owners and immutable private Handoffs are independent
// witnesses. A read-only replica or partial visual cohort cannot pay a hit.
// The exact original CoP repeating script hit (including t185) is a separate native
// source from generic zone/projectile damage. Reborrow the real committed
// outfit/CSE and preview its stock wear for ALL uncovered guests before any
// party receipt begins. Existing independent Medusa belt identity/clock
// remains unchanged; its exact stock recipe is neutral to Telepatic.
bool remote_cop_worn_ready(Row& r,u64 step,const personal::State& before,float power){
    if(!r.managed||!r.managed->remote_active||!r.managed->ruck||!r.participant||!r.participant->actor_||!before.native_worn||
       !r.participant->committed_jacket()||!before.survival||
       (power==0.f&&!managed_scripted_emission::cop_protected_zero(r.participant->actor_->GetfHealth(),bool(before.survival->marked||before.survival->anabiotic)))||
       !remote_condition_mutation_ready(r,before,step)||r.participant->wound_medicine_.active())return false;
    auto& p=*r.participant;auto& bag=*r.managed->ruck;
    const auto exact=[&](const auto& e){return exact_supply(r,e);};
    const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
    const auto current=remote_inventory_capture(r,step);const auto* jacket=bag.exact_worn_jacket(exact,owned);
    return current&&*current==before&&jacket&&jacket==p.committed_jacket()&&
        remote_jacket_condition_source(r,r.managed->role_life.mark(),before)&&p.scripted_telepatic_ready(jacket)&&
        bag.preview_scripted_telepatic(exact,owned,power,power==0.f);
}
bool apply_remote_cop_worn(Row& r,u64 step,const personal::State& before,float power,
        managed_scripted_emission::Readback& hp,std::optional<personal::State>& settled){
    settled.reset();
    if(!remote_cop_worn_ready(r,step,before,power))return false;
    auto& p=*r.participant;auto& bag=*r.managed->ruck;
    const auto h=handle(r);const auto role=r.managed->role_life.mark();const auto scope=r.managed->exact;
    const auto exact=[&](const auto& e){return exact_supply(r,e);};
    const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
    const auto current=[&](){u64 actual{};return find(h)==&r&&r.managed&&r.managed->remote_active&&r.managed->ruck.get()==&bag&&r.participant.get()==&p&&
        r.managed->role_life.mark().same(role)&&guest_story::same_owner_scope(r.managed->exact,scope)&&
        remote_inventory_world(r)&&remote_inventory_receipt(r)&&p.body_native_exact(actual)&&actual==step&&complete_supply_scene(r);};
    auto proof=bag.prepare_stock_armor_wear(role,exact,owned,power,0,0.f,true,ALife::eHitTypeTelepatic,true,false,false,power==0.f);
    if(!proof||!proof->preview)return false;
    const auto* jacket=bag.armor_wear_current(*proof,exact,owned);
    if(!jacket||jacket!=p.committed_jacket()||!current())return false;
    const managed_projectile::ArmorImpact armor{jacket,proof->preview->effective,proof->preview->add_wound};
    bool attempted=false;
    if(!p.apply_scripted_telepatic(power,hp,false,&armor,&attempted,power==0.f)||!attempted){
        if(!attempted)bag.cancel_stock_armor_wear(*proof,exact,owned);
        return false;
    }
    auto receipt=bag.finish_stock_armor_wear(*proof,exact,owned);
    if(!receipt||!current())return false;
    // Actual fatal hit is settled only by the existing party rollback
    // life edge; never turn a worn killed player's bag into a living save.
    if(!p.actor_->g_Alive())return std::isfinite(hp.after)&&hp.after<=0.f;
    const auto health=guest_motion::living_health(hp.after);
    if(!health||p.actor_->GetfHealth()!=hp.after||r.actor->get_killer_id()!=UINT16_MAX)return false;
    r.actor->set_health(hp.after);if(r.actor->get_health()!=hp.after)return false;
    // Observe every actual native child including the unchanged V13 belt
    // and its pending clock. This is a raw private capture, not a second
    // mutation or a replacement profile. Pay only the exact wear receipt.
    const auto after=bag.capture(exact);
    if(!after||(power==0.f&&*after!=before)||after->health!=*health||!current()||!remote_jacket_condition_settle(r,role,before,*after,*receipt))return false;
    settled=*after;return true;
}
template<class Targets,class Inspect,class Prepare,class Verify>
managed_scripted_emission::Result apply_remote_cop_party(const managed_scripted_emission::Pulse& event,Targets& targets,
        Inspect&& inspect,Prepare&& prepare,Verify&& source_current){
    namespace se=managed_scripted_emission;
    const bool final=event.kind==se::Kind::cop_final;
    if(thread_!=std::this_thread::get_id()||frame_active_||!remote_pending_mode_||!gate_ready()||
       !remote_listener_.alive()||!remote_writer_.alive()||!remote_inventory_context()||
       !remote_inventory_new_writes_allowed()||!se::valid(event)||event.guest!=se::CopMember{}||
       (!final&&event.kind!=se::Kind::cop_repeat)||event.world.epoch!=scope_.session||
       event.world.level!=scope_.level||event.world.generation!=scope_.world||se::cop_party_busy()||!source_current())return se::Result::unavailable;
    const auto party=endpoint_.checkpoint_native_condition_party();
    if(!party||party->empty()||party->size()>se::cop_party_limit)return se::Result::unavailable;
    struct End{bool& flag;~End(){flag=false;}} end{frame_active_};frame_active_=true;
    const auto party_current=[&]{
        if(!source_current()||!open()||!remote_inventory_context()||!remote_inventory_new_writes_allowed())return false;
        const auto actual=endpoint_.checkpoint_native_condition_party();
        if(!actual||actual->size()!=party->size()||
           std::size_t(std::count_if(rows_.begin(),rows_.end(),[](const auto& row){return bool(row);}))!=party->size())return false;
        for(std::size_t n=0;n<party->size();++n){
            const auto& a=(*party)[n];const auto& b=(*actual)[n];
            if(!a.lease.same_lifetime(b.lease)||!observer_action::same(a.binding,b.binding)||
               !remote_live_scene::same_grant(a.acknowledged,b.acknowledged))return false;
        }
        return true;
    };
    struct Witness{
        Handle handle;Lease lease;personal::Binding member;StoryScope exact;lifetime::Mark role;
        Observation pose;native_solved_body::NativeSample initial;personal::State before;
        float hp{};float loss{};bool covered{},marked{},worn{};
    };
    std::vector<Witness> witnessed;witnessed.reserve(party->size());
    if(!party_current())return se::Result::unavailable;
    for(const auto& owner:*party){
        Row* r=nullptr;
        for(auto& row:rows_)if(row&&row->lease.same_lifetime(owner.lease)){if(r)return se::Result::unavailable;r=&*row;}
        if(!r||!r->actor||!observer_action::same(r->member,owner.binding)||!r->managed||!r->managed->remote_active||
           !r->managed->solved||!r->managed->story||!r->participant||!remote_inventory_world(*r)||!remote_inventory_receipt(*r))return se::Result::unavailable;
        const auto h=handle(*r);const auto exact=r->managed->exact;const auto role=r->managed->role_life.mark();
        if(!acknowledged_motion(h,owner.lease,owner.binding,exact))return se::Result::unavailable;
        const auto sample=solved_body_observation(h,owner.lease,owner.binding,exact);
        const auto motion=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,owner.lease,owner.binding));
        if(!sample||!motion||!guest_story::same_owner_scope(*motion,exact))return se::Result::unavailable;
        r=find(h);if(!r||!r->participant||!r->participant->actor_||!r->managed||!r->managed->remote_active||
           !r->managed->role_life.mark().same(role)||!r->managed->solved)return se::Result::unavailable;
        const auto pose=native_observation(*r);const auto step=sample->solved.step;
        if(!pose||!pose->body.health||pose->pitch!=sample->sample.pitch||
           !(native_guest_actor::game_identity(*pose)==owner.acknowledged.scope.identity)||
           sample->solved.role!=owner.acknowledged.solved.role||step<owner.acknowledged.solved.step||
           step!=r->managed->applied_step)return se::Result::unavailable;
        const float hp=r->participant->actor_->GetfHealth();auto solved=*r->managed->solved;
        if(!(pose->body==sample->sample.body)){
            // Stock t185 final immediately follows its repeating psychic hit
            // on the SAME solved body. Only that exact receipt permits HP drift.
            if(!final||event.restored_final)return se::Result::unavailable;
            const se::CopMemberPlan member{pose->member,false,pose->birth,step,pose->native_client,pose->id};
            const auto result=se::cop_repeat_party().final_followup(event,member);
            if(!result||result->after!=hp)return se::Result::unavailable;
            const auto before=guest_motion::living_health(result->before),after=guest_motion::living_health(result->after);
            if(!before||!after||sample->sample.body.health!=*before||pose->body.health!=*after)return se::Result::unavailable;
            auto checked=sample->sample.body;checked.health=*after;
            if(!(pose->body==checked))return se::Result::unavailable;
            solved.body.health=*after;
        }
        auto& pending=*r->managed->remote_active;
        if(pending.inventory_medkit||pending.inventory_pickup||pending.inventory_receipt||pending.host_menu_transfer||pending.host_credit||
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT)
           pending.quest_handoff||
#endif
           r->participant->wound_medicine_.active())return se::Result::unavailable;
        const auto before=remote_inventory_capture(*r,step);
        if(!before||!remote_condition_mutation_ready(*r,*before,step)||!before->survival||
           !std::isfinite(hp)||hp<=0.f||hp>1.f||guest_motion::living_health(hp)!=std::optional<u16>{before->health}||
           pose->body.health!=before->health)return se::Result::unavailable;
        inspect(static_cast<const CActor&>(*r->participant->actor_),static_cast<const CSE_ALifeCreatureActor&>(*r->actor),
            owner.lease,*pose,solved,true);
        witnessed.push_back({h,owner.lease,owner.binding,exact,role,*pose,*sample,*before,hp,event.loss,false,false});
    }
    if(!prepare()||targets.size()!=witnessed.size()||!party_current())return se::Result::unavailable;
    se::CopPlan plan{};
    // Each original cover result must correspond to this exact private body.
    // Preflight ALL personal native mutations and full bags before paying any.
    for(std::size_t n=0;n<witnessed.size();++n){
        auto& w=witnessed[n];const auto& t=targets[n];auto* r=find(w.handle);
        if(!r||!r->participant||!t.lease.same_lifetime(w.lease)||!native_guest_actor::same_identity(t.pose,w.pose)||
           !(t.pose.body==w.pose.body)||t.pose.pitch!=w.pose.pitch||t.step!=w.initial.solved.step)return se::Result::unavailable;
        w.covered=t.sheltered;plan[n]={w.pose.member,w.covered,w.pose.birth,t.step,w.pose.native_client,w.pose.id};
        if(w.covered)continue;
        const auto& survival=*w.before.survival;
        if(final){
            if(survival.anabiotic)return se::Result::unavailable;
            w.marked=survival.marked.has_value();
            if(w.marked?!r->participant->cop_marked_ready(t.step):!r->participant->cop_terminal_ready(t.step))return se::Result::unavailable;
        }else{
            const auto loss=se::cop_repeat_power(w.hp,w.loss,bool(survival.marked||survival.anabiotic));
            if(!loss)return se::Result::unavailable;
            w.loss=*loss;
            w.worn=w.before.native_worn.has_value();
            if(w.worn?!remote_cop_worn_ready(*r,t.step,w.before,w.loss):!r->participant->scripted_telepatic_ready())return se::Result::unavailable;
        }
    }
    const auto exact_before=[&](const Witness& w){
        if(!party_current())return false;
        auto* r=find(w.handle);
        if(!r||!r->managed||!r->managed->remote_active||!r->participant||!r->participant->actor_||!r->actor||
           !r->managed->role_life.mark().same(w.role)||!guest_story::same_owner_scope(r->managed->exact,w.exact)||
           !remote_inventory_receipt(*r)||!acknowledged_motion(w.handle,w.lease,w.member,w.exact))return false;
        const auto step=w.initial.solved.step;const auto sample=solved_body_observation(w.handle,w.lease,w.member,w.exact);
        const auto pose=native_observation(*r);
        if(!sample||!(sample->solved==w.initial.solved)||!(sample->sample==w.initial.sample)||
           !pose||!native_guest_actor::same_identity(*pose,w.pose)||!(pose->body==w.pose.body)||
           pose->pitch!=w.pose.pitch||r->participant->actor_->GetfHealth()!=w.hp)return false;
        const auto before=remote_inventory_capture(*r,step);
        return before&&*before==w.before&&remote_condition_mutation_ready(*r,*before,step);
    };
    if(!se::cop_plan_valid(event,plan,witnessed.size())||!std::all_of(witnessed.begin(),witnessed.end(),exact_before))return se::Result::unavailable;
    auto& book=final?se::cop_final_party():se::cop_repeat_party();
    if(const auto replay=book.replay(event,plan,witnessed.size()))return *replay;
    if(!book.begin(event,plan,witnessed.size()))return se::Result::unavailable;
    const auto fail=[&]{
        remote_fault_load_=event.world.load;
        const auto result=book.fault(event);
        party_rollback::managed_emission_fault(event.world.epoch,event.world.level,event.world.generation);return result;
    };
    try{
        for(std::size_t n=0;n<witnessed.size();++n){
            const auto& w=witnessed[n];const auto pulse=se::cop_personal_pulse(event,plan[n]);auto* receipt=book.receipt(event,n);
            if(!receipt||!exact_before(w)||!receipt->begin(pulse))return fail();
            if(w.covered){if(!receipt->sheltered(pulse))return fail();continue;}
            auto* r=find(w.handle);if(!r||!r->participant||!r->actor)return fail();
            const auto step=w.initial.solved.step;se::Readback hp;std::optional<personal::State> worn_settlement;
            const bool applied=final?(w.marked?r->participant->apply_cop_marked(step,hp):r->participant->apply_cop_terminal(step,hp)):
                (w.worn?apply_remote_cop_worn(*r,step,w.before,w.loss,hp,worn_settlement):r->participant->apply_scripted_telepatic(w.loss,hp,false,nullptr,nullptr,w.loss==0.f));
            if(!applied||hp.before!=w.hp||hp.cop_marked!=w.marked||r->participant->actor_->GetfHealth()!=hp.after)return fail();
            if(r->participant->actor_->g_Alive()){
                const auto health=guest_motion::living_health(hp.after);if(!health)return fail();
                r->actor->set_health(hp.after);
                auto want=w.before;want.health=*health;
                const auto after=remote_inventory_capture(*r,step);
                if(!final&&w.loss==0.f&&(!after||*after!=w.before))return fail();
                if(!final){
                    if(!after||!after->metabolism||!after->psy_health_bits)return fail();
                    // Stock condition receiver already checked the genuine
                    // psyche/power deltas; no other private field may change.
                    want.metabolism->power_bits=after->metabolism->power_bits;want.psy_health_bits=after->psy_health_bits;
                    if(w.worn){
                        // The completed one-shot native wear receipt already
                        // proved this exact same private outfit-only change.
                        if(!worn_settlement||!(*worn_settlement==*after)||!want.native_worn||!after->native_worn)return fail();
                        const auto jacket=std::find_if(want.items.begin(),want.items.end(),[&](const auto& item){return item.id==want.outfit;});
                        const auto changed=std::find_if(after->items.begin(),after->items.end(),[&](const auto& item){return item.id==want.outfit;});
                        if(jacket==want.items.end()||changed==after->items.end()||jacket->kind!=personal::Kind::jacket||changed->kind!=personal::Kind::jacket)return fail();
                        *jacket=*changed;want.native_worn->condition_bits=after->native_worn->condition_bits;
                    }
                }
                if(!after||!(*after==want)||guest_motion::living_health(r->actor->get_health())!=health||
                   !sample_managed_life(r,w.lease,w.member,step)||!receipt->applied(pulse,hp))return fail();
            }else{
                if(hp.after>0.f||sample_managed_life(r,w.lease,w.member,step)||r->actor->get_health()!=0.f||
                   !party_rollback::recovery_required()||!receipt->applied(pulse,hp))return fail();
                return book.terminal(event,n); // never hit another body after real common death
            }
        }
        if(!party_current())return fail();
        const auto result=book.finish(event);return result==se::Result::recovery?fail():result;
    }catch(...){return fail();}
}
