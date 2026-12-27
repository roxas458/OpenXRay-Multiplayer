#include "remote_zone_registry.inc"
// Exact approved stock native zone phase/contact bridge only. The native
// hook supplies its own genuine pulse, shape contact and stock Power result.
// This second verification binds the exact live managed actor and stock zone.
Row* zone_owner(const CActor& target,const Observation& pose,u64 step,ALife::EHitType type,bool field=false){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
    if(remote_pending_mode_)return remote_zone_owner(target,pose,step,type,field);
#endif
    auto* r=managed_damage_owner(target,pose,step);
    if(!r||!r->managed->zones.ready())return nullptr;
    if(target.GetOutfit()){
        if(field||!managed_zone_damage::worn_condition_type(type))return nullptr;
        const auto worn=worn_condition_readback(*r,step);
        if(!worn||!pending_inventory::managed_jacket_damage_source(r->managed->exact,r->managed->role_life.mark(),worn->state)||
           !r->participant->prepare_zone_damage(type,worn->jacket))return nullptr;
    }else if(!r->participant->prepare_zone_damage(type))return nullptr;
    if(type==ALife::eHitTypeRadiation&&(!r->managed->metabolism_known||!r->managed->wound_known||!complete_supply_scene(*r)))return nullptr;
    if(type==ALife::eHitTypeTelepatic&&(!r->managed->psy_known||!r->managed->metabolism_known||!r->managed->wound_known||
       !complete_supply_scene(*r)))return nullptr;
    if(type==ALife::eHitTypeStrike&&(!r->managed->metabolism_known||!r->managed->wound_known||!complete_supply_scene(*r)))return nullptr;
    if(field&&(!r->managed->metabolism_known||!r->managed->wound_known||!complete_supply_scene(*r)))return nullptr;
    return r;
}
bool queue_managed_zone(const CActor& target,const Observation& pose,u64 step,u64 serial,const managed_zone_native::StockSource& expected,
        ALife::EHitType type,u16 bone,float power,const Fvector& dir,bool secondary,u8 count,bool gravity_pull=false){
    const auto kind=managed_zone_damage::from_stock(type);if(!kind)return false;
    const bool field=bone==BI_NONE;
    auto* r=zone_owner(target,pose,step,type,field);if(!r||!g_actor||!g_pGameLevel)return false;
    if(!count||count>(field?3u:1u)||r->managed->damage_order==UINT64_MAX)return false;
    managed_zone_damage::Impact hit{serial,step,r->managed->damage_order+1,*kind,bone,power,{dir.x,dir.y,dir.z},secondary,field,count};
    if((gravity_pull?(!serial||count!=1||secondary||field||power!=0.f||type!=ALife::eHitTypeStrike||!_valid(dir)):!managed_zone_damage::valid(hit))||expected.id==UINT16_MAX||!expected.object||!expected.entity||
       !managed_zone_native::stock_revision_current(expected.revision))return false;
    // Native owner preparation above may run stock callbacks. Resolve exact
    // live rows anew; never dereference a formerly borrowed zone object.
    auto* zone=smart_cast<CCustomZone*>(Level().Objects.net_Find(expected.id));
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);
    if(!zone||reinterpret_cast<std::uintptr_t>(zone)!=expected.object||zone->ID()!=expected.id||zone->spawn_time()!=expected.spawned||
       !zone->Local()||!zone->is_spawned()||!managed_zone_stock::family(*zone)||!source||zone->getDestroy()||!zone->getReady()||zone->H_Parent()||
       !zone->GetCForm()||!zone->IsEnabled()||(!secondary&&zone->ZoneState()!=CCustomZone::eZoneStateBlowout)||zone->GetHitType()!=type)return false;
    const auto family=managed_zone_stock::family(*zone);
    if(!family||field!=(*family==managed_zone_stock::Family::radiation)||
       (type==ALife::eHitTypeStrike&&*family!=managed_zone_stock::Family::common&&*family!=managed_zone_stock::Family::gravity)||
       (gravity_pull&&*family!=managed_zone_stock::Family::gravity))return false;
    managed_zone_native::StockPulse pulse;
    const bool witnessed=managed_zone_stock::pulse(*zone,Device.dwFrame,secondary,pulse);
    if(!witnessed||pulse.secondary!=secondary||pulse.state!=u8(zone->ZoneState())||pulse.type!=static_cast<u16>(type)||!(pulse==expected.phase))return false;
    const auto* cse=dynamic_cast<const CSE_ALifeAnomalousZone*>(server_.ID_to_entity(zone->ID()));
    if(!cse||reinterpret_cast<std::uintptr_t>(cse)!=expected.entity||cse->ID_Phantom!=UINT16_MAX||
       !managed_zone_stock::entity_matches(*zone,*cse)||!cse->m_bALifeControl||cse->m_owner_id!=u32(-1)||cse->m_tHitType!=type||
       cse->m_tClassID!=zone->GetClassId()||
       (cse->m_story_id!=INVALID_STORY_ID&&source->sim.story_objects().object(cse->m_story_id,true)!=cse)||
       !campaign_native::host_world_row(cse,&source->local,source->sim.objects().object(cse->ID,true),source->graph,
            zone->ID(),zone->cNameSect().c_str(),zone->story_id(),Level().name().c_str()))return false;
    // Reborrow the entire native/CSE shape after exact owner preparation.
    // A changed compound part, transform or stock bound/phase must never
    // inherit an earlier accepted contact from the same native slot.
    const auto geometry=managed_zone_stock::geometry(*zone,*cse);
    if(!geometry||!(*geometry==expected.shape))return false;
    if(*family==managed_zone_stock::Family::gravity){
        // CMincer has mutually exclusive per-owner pull and explosion
        // branches. Recompute the exact stock local-actor decision again
        // after source and custody verification, never queue both.
        auto& actor=const_cast<CActor&>(target);
        Fvector actual{};float raw{},impulse{};bool pull{};
        if(!zone->OXRMP_ManagedTouch(actor)||!managed_zone_stock::gravity_plan(*zone,actor,actual,raw,impulse,pull)||
           pull!=gravity_pull||power!=raw||actual.x!=dir.x||actual.y!=dir.y||actual.z!=dir.z||
           !managed_zone_native::stock_revision_current(expected.revision))return false;
        if(pull){
            const bool queued=r->managed->controller.queue_zone_pull(actor,step,serial,{actual.x,actual.y,actual.z});
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
            if(!queued&&r->managed->remote_active&&r->managed->controller.zone_pull_pending()){
                const auto load=managed_scripted_emission::native_load_serial();remote_fault_load_=load?load:UINT64_MAX;
                r->managed->wound_capture_fault=true;
                party_rollback::managed_condition_fault(scope_.session,scope_.level,scope_.world,r->member.campaign(),r->managed->exact.world);
            }
#endif
            return queued;
        }
    }
    if(field){
        // Current exact original CRadioactiveZone field power, not a received amount. Its
        // private contact clock supplies the bounded count for this genuine
        // stock phase callback. Admit the entire batch or absolutely none.
        const auto raw=managed_zone_stock::radiation_power(*zone,target,*geometry);
        if(!raw||!std::isfinite(*raw)||*raw<EPS||power!=*raw*.1f)return false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if(remote_pending_mode_&&target.GetOutfit()){
            if(type!=ALife::eHitTypeTelepatic||!managed_zone_stock::cop_field_section(zone->cNameSect().c_str(),type))return false;
            const auto before=remote_worn_psy_state(*r,step);
            if(!before||!remote_worn_psy_ready(*r,step,*before,power))return false;
        }
#endif
        // One genuine callback group is one ordered receipt. The native
        // receiver commits each actual equal stock dose separately.
    }
    if(!managed_zone_native::stock_revision_current(expected.revision)||!r->managed->zones.push(hit,step))return false;
    r->managed->damage_order=hit.order;
    return true; // actual local pulse order, no retained native pointers
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
// Only the independently observed original stand_kick_0 marker produces
// this no-wound Strike. Reuse its exact native condition/next-solve receipt
// queue and order domain, not the zone phase identity or an RPC. Ordinary
// host receives its original stock damage separately.
bool queue_managed_gigant_stomp(const CActor& target,const Observation& pose,u64 step,u64 serial,
        const managed_gigant_stomp::Source& expected){
    if(!serial||&target==g_actor||target.GetOutfit()||!target.g_Alive()||!_valid(target.Position())||
       !managed_gigant_stomp::current(expected))return false;
    auto* r=zone_owner(target,pose,step,ALife::eHitTypeStrike); // same exact living owner / current Handoff
    if(!r||!r->managed||!r->managed->solved||r->managed->solved->step!=step||
       r->managed->solved->jumping||(target.MovingState()&ACTOR_DEFS::mcJump)||
       r->managed->damage_order==UINT64_MAX||!r->participant->melee_motion_ready(step))return false;
    const auto source=managed_gigant_stomp::current(expected);
    if(!source)return false; // reborrow after private condition preparation
    auto* rig=target.Visual()?target.Visual()->dcast_PKinematics():nullptr;
    if(!rig||!rig->LL_BoneCount()||rig->LL_GetBoneRoot()!=0)return false; // actual stock target hit bone
    const auto hit_power=managed_gigant_stomp::power(source->kick,source->range,source->point.distance_to(target.Position()),false);
    if(!hit_power)return false;
    // The original stomp accepts every positive clamped Strike. Reuse the
    // receiver's positive-only (secondary) threshold, not the anomaly's
    // .01 primary threshold. It has no other phase-specific behavior.
    managed_zone_damage::Impact hit{serial,step,r->managed->damage_order+1,managed_zone_damage::Kind::strike,0,*hit_power,{0.f,1.f,0.f},true,false,1};
    if(!managed_gigant_stomp::current(expected)||!r->managed->zones.push(hit,step))return false;
    r->managed->damage_order=hit.order;
    return true; // one actual native condition and stock ground-motion response next solve
}
#endif
bool consume_managed_damage(Row& r,u64 step,bool eligible){
    auto& m=*r.managed;auto& p=*r.participant;
    if(!m.projectiles.pending()&&!m.melee.pending()&&!m.zones.pending())return true;
    // Accepted native effects are never consumed without the exact next
    // owner scope. Let the caller fence recovery rather than lose them.
    if(!eligible)return false;
    std::optional<managed_projectile::Batch> shots,melee;
    std::optional<managed_zone_damage::Batch> zones;
    if(m.projectiles.pending()){shots=m.projectiles.take(m.applied_step,step);if(!shots)return false;}
    if(m.melee.pending()){melee=m.melee.take(m.applied_step,step);if(!melee)return false;}
    if(m.zones.pending()){zones=m.zones.take(m.applied_step,step);if(!zones)return false;}
    const auto count_shots=shots?shots->count:0u,count_melee=melee?melee->count:0u,count_zones=zones?zones->count:0u;
    std::size_t shot=0,claw=0,zone=0;u64 last{};bool wound_custody_checked=false;
    while((shot<count_shots||claw<count_melee||zone<count_zones)&&p.actor_->g_Alive()){
        // Exact Registry capture order across all native source lanes. Never
        // choose damage order by source/peer ID; this matters for stock
        // last-chance invulnerability and terminal HP from several pulses.
        const bool take_shot=shot<count_shots&&(zone==count_zones||shots->hits[shot].order<zones->hits[zone].order)&&
            (claw==count_melee||shots->hits[shot].order<melee->hits[claw].order);
        const bool take_melee=claw<count_melee&&(zone==count_zones||melee->hits[claw].order<zones->hits[zone].order)&&
            (shot==count_shots||melee->hits[claw].order<shots->hits[shot].order);
        if(take_shot||take_melee){const auto& hit=take_shot?shots->hits[shot++]:melee->hits[claw++];
            if(hit.melee!=take_melee)return false;
            // No wound admission from an old/unknown receipt. Revalidate the
            // actual durable owner at the new physical solve before applying.
            const bool custody=!hit.durable_wounds||wound_custody_checked||complete_supply_scene(r);
            if(hit.durable_wounds&&custody)wound_custody_checked=true; // no world/custody mutation in this owner-thread batch
            if(hit.order<=last||!custody||hit.durable_wounds!=m.wound_known||
               (p.actor_->GetOutfit()?!apply_worn_projectile(r,hit,step):
                   ((hit.durable_wounds&&!p.damage_wound_owner())||!p.apply_projectile_damage(hit)))){
                if(m.wound_known)m.wound_capture_fault=true; // refuse retaining a partial native damage state
                return false;
            }
            // Original Wound motion is the second half of this same real
            // marker, after actual condition settlement and only while alive.
            // Its per-owner impulse is never reconstructed from hit_power.
            if(take_melee&&p.actor_->g_Alive()&&(!p.melee_motion_ready(step)||
               !m.controller.apply_melee_impulse(*p.actor_,step,hit.serial,hit.direction,hit.impulse))){
                if(m.wound_known)m.wound_capture_fault=true;return false;
            }
            last=hit.order;
        }
        else{if(zone==count_zones)return false;const auto& hit=zones->hits[zone++];
            const bool rad=hit.type==managed_zone_damage::Kind::radiation;
            const bool psyche=hit.type==managed_zone_damage::Kind::telepatic;
            const bool strike=hit.type==managed_zone_damage::Kind::strike;
            const bool custody=!(rad||psyche||strike||hit.field)||(m.metabolism_known&&m.wound_known&&(!psyche||m.psy_known)&&
                (wound_custody_checked||complete_supply_scene(r)));
            if((rad||psyche||strike||hit.field)&&custody)wound_custody_checked=true;
            bool applied=false;
            bool unsupported_worn_field=hit.field&&p.actor_->GetOutfit();
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
            if(r.managed->remote_active&&hit.type==managed_zone_damage::Kind::telepatic)unsupported_worn_field=false;
#endif
            if(hit.order<=last||!custody||unsupported_worn_field){
                if(m.wound_known)m.wound_capture_fault=true;return false;
            }
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
            if(r.managed->remote_active)applied=remote_zone_settle(r,hit,step);
            else
#endif
            applied=p.actor_->GetOutfit()?apply_worn_zone(r,hit,step):p.apply_zone_damage(hit);
            if(!applied){
                if(m.wound_known)m.wound_capture_fault=true;return false;
            }
            // The same actually accepted owner/body hit also receives the
            // original living actor movement response on this owner solve,
            // before the next genuine movement observation. No new hit.
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
            if(r.managed->remote_active){last=hit.order;continue;} // complete remote Handoff and stock motion already settled
#endif
            if(p.actor_->g_Alive()&&!p.apply_zone_motion(hit,step)){
                if(m.wound_known)m.wound_capture_fault=true;return false;
            }
            last=hit.order;}
    }
    return true;
}
