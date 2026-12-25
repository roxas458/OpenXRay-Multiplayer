// Actual stock projectile bridge only. Called synchronously by the native
// owner-thread collision hook, never by Endpoint polling or a wire packet.
// This does not grant a general stock attack/action or expose the private row.
Row* managed_damage_owner(const CActor& target,const Observation& pose,u64 step){
    if(thread_!=std::this_thread::get_id()||frame_active_||!gate_ready()||!managed_motion_||!g_pGameLevel||&Level()!=scope_.scene||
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
        return r;
    }
    return nullptr;
}
Row* projectile_owner(const CActor& target,const Observation& pose,u64 step){
    auto* r=managed_damage_owner(target,pose,step);
    if(!r||!r->managed->projectiles.ready())return nullptr;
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
    if(!npc||!weapon||!source||!source->owns(*npc,true)||!npc->getReady()||npc->getDestroy()||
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
    auto* r=managed_damage_owner(target,pose,step);
    if(!r||!r->managed->wound_known||!r->managed->melee.ready())return nullptr;
    const auto actual=profile_wounds(*r);
    return actual&&actual->has_value()&&r->participant->prepare_melee_damage()?r:nullptr;
}
bool queue_managed_melee(const CActor& target,const Observation& pose,u64 step,u64 serial,const IGameObject& source_object,
        const managed_ai_attention_native::MeleeIntent& intent,u16 bone,u16 material,float power,const Fvector& dir){
    auto* r=melee_owner(target,pose,step);if(!r||!r->managed->exact.managed||!g_actor||!g_pGameLevel)return false;
    const auto& key=intent.key;
    if(!intent.active()||key.role!=r->managed->exact.managed->role||key.epoch!=scope_.session||key.birth!=pose.birth||
       key.guest!=pose.id||key.client!=pose.native_client||key.npc!=source_object.ID()||!complete_supply_scene(*r)||
       Level().Objects.net_Find(key.npc)!=&source_object)return false;
    auto* mutant=dynamic_cast<CBaseMonster*>(const_cast<IGameObject*>(&source_object));
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);
    if(!mutant||!source||!source->owns(*mutant,false)||!managed_melee_species_native::engage(*mutant,key.species,target.Position())||
       mutant->EnemyMan.get_enemy()||!mutant->EnemyMan.is_enemy(&target)||!mutant->OXRMP_MeleeIntent().same(intent))return false;
    const auto* cse=dynamic_cast<const CSE_ALifeMonsterBase*>(server_.ID_to_entity(mutant->ID()));
    if(!cse||typeid(*cse)!=typeid(CSE_ALifeMonsterBase)||cse->m_tClassID!=mutant->GetClassId()||!cse->m_bALifeControl||!cse->m_bOnline||!cse->g_Alive())return false;
    const auto& scan=campaign_native::state();const auto row=scan.agents.slots.find(mutant->ID());
    if(!scan.local_scan_complete||scan.epoch!=key.epoch||row==scan.agents.slots.end()||row->second.id!=key.incarnation||
       row->second.kind!=AgentKind::mutant||row->second.life!=AgentLife::alive||row->second.level!=scan.level||
       row->second.story!=mutant->story_id()||!mutant->cNameSect().c_str()||row->second.section!=section_id(mutant->cNameSect().c_str()))return false;
    auto* rig=target.Visual()?target.Visual()->dcast_PKinematics():nullptr;
    if(!rig||bone!=rig->LL_GetBoneRoot()||bone>=rig->LL_BoneCount()||rig->LL_GetData(bone).game_mtl_idx!=material)return false;
    managed_projectile::Impact hit{serial,step,bone,material,power,0.f,{dir.x,dir.y,dir.z},r->managed->damage_order+1,true,true};
    if(!r->managed->melee.push(hit,step))return false;
    r->managed->damage_order=hit.order;return true;
}
