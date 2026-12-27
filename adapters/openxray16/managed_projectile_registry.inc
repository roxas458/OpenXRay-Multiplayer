// Actual stock projectile bridge only. Called synchronously by the native
// owner-thread collision hook, never by Endpoint polling or a wire packet.
// This does not grant a general stock attack/action or expose the private row.
Row* managed_damage_owner(const CActor& target,const Observation& pose,u64 step,bool allow_remote=false){
    bool motion=managed_motion_;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    if(remote_pending_mode_&&allow_remote)motion=true; // exact independent actual receipt below
#else
    (void)allow_remote;
#endif
    if(thread_!=std::this_thread::get_id()||frame_active_||!gate_ready()||!motion||!g_pGameLevel||&Level()!=scope_.scene||
       !Level().game||Device.Paused()||party_rollback::actions_blocked()||&target==g_actor||!target.g_Alive()||!step||
       !native_guest_actor::valid(pose))return nullptr;
    for(auto& row:rows_)if(row&&row->managed&&row->managed->story&&row->managed->solved&&row->participant&&row->participant->actor_==&target){
        const auto h=handle(*row);const auto lease=row->lease;const auto member=row->member;const auto role=row->managed->role_life.mark();
        const auto owner=guest_story::native::verified_managed_motion_scope(*row->managed->story,controller_witness(h,lease,member));
        if(!owner||!acknowledged_motion(h,lease,member,*owner))return nullptr;
        auto* r=find(h);if(!r||!r->managed||!r->participant||r->participant->actor_!=&target||!r->managed->role_life.mark().same(role)||
           !guest_story::same_owner_scope(*owner,r->managed->exact)||!r->managed->solved||r->managed->damage_order==UINT64_MAX||
           r->managed->solved->step!=step||r->managed->applied_step!=step||!r->managed->damage_armed)return nullptr;
        const auto actual=native_observation(*r);u64 body{};
        if(!actual||!native_guest_actor::same_identity(*actual,pose)||!(actual->body==pose.body)||actual->pitch!=pose.pitch||
           !r->participant->body_native_exact(body)||body!=step||!r->participant->primary_motion_pair(false))return nullptr;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
        if(remote_pending_mode_){
            // The complete sensory cohort grants no mutation. The actual
            // private stock role, durable Handoff and condition fence must
            // independently prove this exact selected body on every hit.
            if(!allow_remote||!owner->managed||!remote_inventory_context()||!remote_inventory_new_writes_allowed()||
               !remote_inventory_world(*r,false)||!remote_inventory_receipt(*r))return nullptr;
            const auto party=endpoint_.checkpoint_native_condition_party();
            if(!party||std::count_if(party->begin(),party->end(),[&](const auto& current){
                return current.lease.same_lifetime(lease)&&observer_action::same(current.binding,member)&&
                    current.acknowledged.solved.role==owner->managed->role;
            })!=1)return nullptr;
        }
#endif
        return r;
    }
    return nullptr;
}
// A worn inventory is deliberately NOT ordinary managed_state action admission.
// This private condition reader belongs only to the actual exact owner row
// with an independently installed stock outfit and the native body clock.
struct WornConditionReadback {
    managed_supply::LocalJacket* jacket{};
    personal::State state;
};
std::optional<WornConditionReadback> worn_condition_readback(Row& r,u64 step){
    try{
        if(!r.managed||!r.participant||!r.managed->ruck||!r.actor||!r.participant->actor_||!step||
           r.managed->wound_capture_fault||!r.managed->wound_bound||!r.managed->wound_known||!r.managed->metabolism_known||!r.managed->psy_known||
           !r.managed->role_life.mark().alive()||r.participant->ruck_!=r.managed->ruck.get()||r.participant->resource_busy_||
           pending_inventory::managed_world_drop_blocked()||!complete_supply_scene(r))return {};
        auto& p=*r.participant;auto& bag=*r.managed->ruck;
        const auto exact=[&](const auto& e){return exact_supply(r,e);};
        const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
        auto* jacket=bag.exact_worn_jacket(exact,owned);u64 actual{};
        if(!jacket||!p.body_native_exact(actual)||actual!=step||!p.damage_wound_owner(jacket)||
           !p.metabolism_clock_bound_||!p.psy_clock_bound_)return {};
        auto state=bag.capture_inventory(exact);if(!state||!state->outfit)return {};
        const auto wounds=p.capture_wounds(step,jacket);const auto metabolism=p.capture_metabolism(step,jacket);
        const auto psyche=p.capture_psy(step,jacket);const auto survival=profile_survival(r);
        if(!wounds||!metabolism||!psyche||!survival||!complete_supply_scene(r)||
           bag.exact_worn_jacket(exact,owned)!=jacket)return {};
        state->wounds=*wounds;state->metabolism=*metabolism;state->psy_health_bits=*psyche;state->survival=*survival;
        state->native_worn=bag.capture_worn_identity(exact);
        if(!state->native_worn||!managed_supply::Handoff::private_worn_readback(*state))return {};
        return WornConditionReadback{jacket,std::move(*state)};
    }catch(...){return {};}
}
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
// The authenticated stock owner holds its own independent Handoff, not the
// legacy pending_inventory lane. Compare the exact live durable custody
// snapshot before a worn hit; settle its one genuine native wear receipt
// into the SAME held Handoff (never a second profile or supplied value).
bool remote_jacket_condition_source(Row& r,lifetime::Mark owner,const personal::State& audited){
    if(!r.managed||!r.managed->remote_active||!r.managed->role_life.mark().same(owner)||
       !remote_inventory_world(r,false)||!remote_inventory_receipt(r))return false;
    auto& active=*r.managed->remote_active;
    return active.custody.jacket_damage_source(owner,audited)&&
        active.custody.snapshot_live(active.durable,owner,audited).has_value();
}
bool remote_jacket_condition_settle(Row& r,lifetime::Mark owner,const personal::State& before,
       const personal::State& after,managed_supply::armor_wear::Receipt& receipt){
    if(!remote_jacket_condition_source(r,owner,before))return false;
    auto& active=*r.managed->remote_active;
    return active.custody.note_jacket_wear(owner,before,after,receipt)&&
        active.custody.snapshot_live(active.durable,owner,after).has_value();
}
#endif
// Shared exact owner transaction for one actually consumed stock hit.
// Each source-specific caller supplies its original raw native effect and
// independent readiness/apply routine. The same real child wear receipt and
// complete native condition/bag settlement cover firearm, melee, static
// Strike and the exact ordinary one-pulse HP/power anomaly types.
// This is NOT a generic effect/peer authority and does not enable wearing.
template<class Prepare,class Apply>
bool apply_worn_condition(Row& r,u64 step,ALife::EHitType type,s16 bone,float power,float ap,
        const Prepare& prepare,const Apply& apply){
    // Distinct source geometry: static impact uses BI_NONE, the actual
    // common gravity anomaly uses stock bone 0. Both share ordinary
    // Strike armor immunity/wear; no arbitrary body bone gains authority.
    const bool strike=type==ALife::eHitTypeStrike&&bone==static_cast<s16>(BI_NONE);
    const bool zone=!strike&&managed_zone_damage::worn_condition_type(type);
    if((!strike&&!zone&&type!=ALife::eHitTypeFireWound&&type!=ALife::eHitTypeWound)||
       !std::isfinite(power)||power<=0.f||power>1000.f||!std::isfinite(ap)||ap<0.f||ap>1000.f||
       (strike?(bone!=static_cast<s16>(BI_NONE)||ap!=0.f):(bone<0||bone>=64))||
       (zone&&(bone!=0||ap!=0.f))||(type==ALife::eHitTypeWound&&ap!=0.f))return false;
    try{
        if(!r.managed||!r.participant||!r.actor||!r.managed->ruck||!r.participant->actor_||!step)return false;
        auto& p=*r.participant;auto& bag=*r.managed->ruck;
        const auto owner=r.managed->role_life.mark();const auto scope=r.managed->exact;const auto h=handle(r);
        const auto exact=[&](const auto& e){return exact_supply(r,e);};
        const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
        const auto current=[&](){auto* row=find(h);u64 actual{};return row==&r&&r.managed&&r.managed->ruck.get()==&bag&&r.participant.get()==&p&&
            r.managed->role_life.mark().same(owner)&&guest_story::same_owner_scope(r.managed->exact,scope)&&
            !r.managed->wound_capture_fault&&p.body_native_exact(actual)&&actual==step&&complete_supply_scene(r);};
        const auto mirror_hp=[&](){if(!current())return false;const auto hp=guest_motion::living_health(p.actor_->GetfHealth());
            if(!hp)return false;r.actor->set_health(p.actor_->GetfHealth());return guest_motion::living_health(r.actor->get_health())==hp;};
        if(!mirror_hp())return false;
        const auto before=worn_condition_readback(r,step);if(!before||!prepare(p,before->jacket)||!current())return false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
        if(remote_pending_mode_){if(!remote_jacket_condition_source(r,owner,before->state))return false;}
        else
#endif
        if(!pending_inventory::managed_jacket_damage_source(scope,owner,before->state))return false;
        // Ordinary stock invulnerability suppresses the entire hit; do not arm
        // or issue a wear receipt for an effect the engine did not execute.
        if(GodMode()||!p.actor_->conditions().CanBeHarmed())return true;
        auto proof=bag.prepare_stock_armor_wear(owner,exact,owned,power,bone,ap,!strike&&!zone,type);
        if(!proof||!proof->preview)return false;
        const auto* jacket=bag.armor_wear_current(*proof,exact,owned);
        if(jacket!=before->jacket||!current())return false; // actual owner fault, never retarget
        const managed_projectile::ArmorImpact armor{jacket,proof->preview->effective,proof->preview->add_wound};
        bool attempted=false;
        const bool applied=apply(p,armor,attempted);
        if(!applied||!attempted){
            // Only a genuine pre-mutation refusal may cancel. A partially
            // executed ConditionHit must retain the old common checkpoint.
            if(!attempted)bag.cancel_stock_armor_wear(*proof,exact,owned);
            return false;
        }
        auto receipt=bag.finish_stock_armor_wear(*proof,exact,owned);
        if(!receipt||!current())return false;
        // A real terminal impact belongs to the existing native life/rollback
        // receipt. Never persist an alive bag or reset the damaged jacket.
        if(!p.actor_->g_Alive())return std::isfinite(p.actor_->GetfHealth())&&p.actor_->GetfHealth()<=0.f;
        if(!mirror_hp())return false;
        const auto after=worn_condition_readback(r,step);
        if(!after||after->jacket!=before->jacket||!current())return false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
        if(remote_pending_mode_)return remote_jacket_condition_settle(r,owner,before->state,after->state,*receipt);
#endif
        return pending_inventory::settle_managed_jacket_damage(scope,owner,before->state,after->state,*receipt);
    }catch(...){return false;} // enclosing exact owner frame faults the old checkpoint
}
// Only the already consumed distinct ordinary NPC projectile / native
// mutant animation marker can call this on the exact next owner solve.
bool apply_worn_projectile(Row& r,const managed_projectile::Impact& hit,u64 step){
    if(!managed_projectile::valid(hit)||!hit.durable_wounds||hit.step>=step)return false;
    return apply_worn_condition(r,step,hit.melee?ALife::eHitTypeWound:ALife::eHitTypeFireWound,s16(hit.bone),hit.power,hit.ap,
        [&](auto& p,const auto* jacket){return hit.melee?p.prepare_melee_damage(jacket):p.prepare_projectile_damage(jacket);},
        [&](auto& p,const auto& armor,bool& attempted){return p.apply_projectile_damage(hit,&armor,&attempted);});
}
// Called only within HostParticipant's genuine destructive static contact
// read (after stock threshold, landing and damage-block checks). No queue
// token or other producer can invent another static impact here.
bool apply_worn_static_strike(Row& r,u64 step,float power,const std::array<float,3>& direction){
    if(!std::all_of(direction.begin(),direction.end(),[](float v){return std::isfinite(v);}))return false;
    return apply_worn_condition(r,step,ALife::eHitTypeStrike,static_cast<s16>(BI_NONE),power,0.f,
        [](auto& p,const auto* jacket){return p.prepare_worn_static_damage(jacket);},
        [&](auto& p,const auto& armor,bool& attempted){return p.apply_worn_static_damage(power,direction,armor,attempted);});
}
// Same exact authoritative native zone receipt, no inferred tick/field
// damage. Radiation/psy require other durable effects and remain disabled.
bool apply_worn_zone(Row& r,const managed_zone_damage::Impact& hit,u64 step){
    const auto type=managed_zone_damage::stock_type(hit.type);
    if(!managed_zone_damage::valid(hit)||!type||!managed_zone_damage::worn_condition_type(*type)||
       hit.step>=step||hit.field||hit.count!=1)return false;
    return apply_worn_condition(r,step,*type,s16(hit.bone),hit.power,0.f,
        [&](auto& p,const auto* jacket){return p.prepare_zone_damage(*type,jacket);},
        [&](auto& p,const auto& armor,bool& attempted){return p.apply_zone_damage(hit,&armor,&attempted);});
}
Row* projectile_owner(const CActor& target,const Observation& pose,u64 step){
    auto* r=managed_damage_owner(target,pose,step,true);
    if(!r||!r->managed->projectiles.ready())return nullptr;
    // Exact active owned jacket projection, never a generic armor pass.
    // The existing active outfit admission is still disabled; the branch
    // only becomes reachable after genuine durable equip in a later stage.
    if(target.GetOutfit()){
        const auto worn=worn_condition_readback(*r,step);
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
        if(remote_pending_mode_)return worn&&remote_jacket_condition_source(*r,r->managed->role_life.mark(),worn->state)&&
            r->participant->prepare_projectile_damage(worn->jacket)?r:nullptr;
#endif
        return worn&&pending_inventory::managed_jacket_damage_source(r->managed->exact,r->managed->role_life.mark(),worn->state)&&
            r->participant->prepare_projectile_damage(worn->jacket)?r:nullptr;
    }
    if(r->managed->wound_known){
        const auto actual=profile_wounds(*r);
        if(!actual||!actual->has_value()||!r->participant->damage_wound_owner())return nullptr;
    }else if(r->participant->wound_clock_bound_)return nullptr;
    return r->participant->prepare_projectile_damage()?r:nullptr;
}
bool queue_managed_projectile(const CActor& target,const Observation& pose,u64 step,u64 serial,const IGameObject& shot_source,
        const IGameObject& shot_weapon,u16 bone,u16 material,float power,float ap,const Fvector& dir){
    managed_projectile::Impact hit{serial,step,bone,material,power,ap,{dir.x,dir.y,dir.z}};
    if(!managed_projectile::valid(hit))return false;
    auto* r=projectile_owner(target,pose,step);if(!r||!g_actor||!g_pGameLevel)return false;
    // The real AddBullet source birth has also been checked by the native
    // bullet seam. Reverify its exact registered ordinary sender and held
    // object's actual ownership here; nothing borrowed is retained in queue.
    if(Level().Objects.net_Find(shot_source.ID())!=&shot_source||Level().Objects.net_Find(shot_weapon.ID())!=&shot_weapon)return false;
    auto* npc=smart_cast<CAI_Stalker*>(const_cast<IGameObject*>(&shot_source));
    auto* weapon=smart_cast<CWeapon*>(const_cast<IGameObject*>(&shot_weapon));
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);
    if(!npc||!weapon||!source||!managed_npc_fire_stock::source_incarnation(*npc,*source,scope_.session,native::campaign_level())||
       !managed_npc_fire_stock::receiver_weapon_source(*npc,*weapon,*source)||!npc->getReady()||npc->getDestroy()||
       !weapon->getReady()||weapon->getDestroy()||weapon->H_Parent()!=npc)return false;
    const auto* server_weapon=dynamic_cast<const CSE_ALifeItemWeapon*>(server_.ID_to_entity(weapon->ID()));
    if(!server_weapon||server_weapon->owner!=&source->local||server_weapon->ID_Parent!=npc->ID()||
       !server_weapon->s_name.c_str()||weapon->cNameSect()!=server_weapon->s_name)return false;
    auto* k=target.Visual()?target.Visual()->dcast_PKinematics():nullptr;
    if(!k||bone>=k->LL_BoneCount()||!k->LL_GetBoneVisible(bone)||k->LL_GetData(bone).game_mtl_idx!=material)return false;
    if(r->managed->wound_known&&!complete_supply_scene(*r))return false;
    hit.order=r->managed->damage_order+1;hit.durable_wounds=r->managed->wound_known;
    if(!r->managed->projectiles.push(hit,step))return false;
    r->managed->damage_order=hit.order;return true; // bounded immutable receipt, no HP mutation
}
// A real managed-started closed stock mutant global animation marker has a
// different source and queue from ordinary firearm ObjectHit. Nothing is
// retained from the source object beyond this local owner-thread borrow.
Row* melee_owner(const CActor& target,const Observation& pose,u64 step){
    auto* r=managed_damage_owner(target,pose,step,true);
    if(!r||!r->managed->wound_known||!r->managed->melee.ready()||!r->participant->melee_motion_ready(step))return nullptr;
    if(target.GetOutfit()){
        const auto worn=worn_condition_readback(*r,step);
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
        if(remote_pending_mode_)return worn&&remote_jacket_condition_source(*r,r->managed->role_life.mark(),worn->state)&&
            r->participant->prepare_melee_damage(worn->jacket)?r:nullptr;
#endif
        return worn&&pending_inventory::managed_jacket_damage_source(r->managed->exact,r->managed->role_life.mark(),worn->state)&&
            r->participant->prepare_melee_damage(worn->jacket)?r:nullptr;
    }
    const auto actual=profile_wounds(*r);
    return actual&&actual->has_value()&&r->participant->prepare_melee_damage()?r:nullptr;
}
bool queue_managed_melee(const CActor& target,const Observation& pose,u64 step,u64 serial,const IGameObject& source_object,
        const managed_ai_attention_native::MeleeIntent& intent,u16 bone,u16 material,float power,float impulse,const Fvector& dir){
    auto* r=melee_owner(target,pose,step);if(!r||!r->managed->exact.managed||!g_actor||!g_pGameLevel)return false;
    const auto& key=intent.key;
    if(!intent.active()||key.role!=r->managed->exact.managed->role||key.epoch!=scope_.session||key.birth!=pose.birth||
       key.guest!=pose.id||key.client!=pose.native_client||key.npc!=source_object.ID()||!complete_supply_scene(*r)||
       Level().Objects.net_Find(key.npc)!=&source_object)return false;
    auto* mutant=dynamic_cast<CBaseMonster*>(const_cast<IGameObject*>(&source_object));
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);
    if(!mutant||!source||&source->host!=&server_||
       managed_melee_species_native::source_incarnation(*mutant,key.species,*source,key.epoch,native::campaign_level())!=key.incarnation||
       !managed_melee_species_native::engage(*mutant,key.species,target.Position())||
       mutant->EnemyMan.get_enemy()||!mutant->EnemyMan.is_enemy(&target)||!mutant->OXRMP_MeleeIntent().same(intent))return false;
    auto* rig=target.Visual()?target.Visual()->dcast_PKinematics():nullptr;
    if(!rig||bone!=rig->LL_GetBoneRoot()||bone>=rig->LL_BoneCount()||rig->LL_GetData(bone).game_mtl_idx!=material)return false;
    managed_projectile::Impact hit{serial,step,bone,material,power,0.f,{dir.x,dir.y,dir.z},r->managed->damage_order+1,true,true};
    hit.impulse=impulse; // actual exact stock animation marker, not a received value
    if(!r->managed->melee.push(hit,step))return false;
    r->managed->damage_order=hit.order;return true;
}
