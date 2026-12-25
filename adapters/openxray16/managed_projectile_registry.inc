// Actual stock projectile bridge only. Called synchronously by the native
// owner-thread collision hook, never by Endpoint polling or a wire packet.
// This does not grant a general stock attack/action or expose the private row.
Row* projectile_owner(const CActor& target,const Observation& pose,u64 step){
    if(thread_!=std::this_thread::get_id()||frame_active_||!gate_ready()||!managed_motion_||!g_pGameLevel||&Level()!=scope_.scene||
       !Level().game||Device.Paused()||party_rollback::actions_blocked()||&target==g_actor||!target.g_Alive()||!step||
       !native_guest_actor::valid(pose))return nullptr;
    for(auto& row:rows_)if(row&&row->managed&&row->managed->story&&row->managed->solved&&row->participant&&row->participant->actor_==&target){
        const auto h=handle(*row);const auto lease=row->lease;const auto member=row->member;const auto role=row->managed->role_life.mark();
        const auto owner=guest_story::native::verified_managed_motion_scope(*row->managed->story,controller_witness(h,lease,member));
        if(!owner||!acknowledged_motion(h,lease,member,*owner))return nullptr;
        auto* r=find(h);if(!r||!r->managed||!r->participant||r->participant->actor_!=&target||!r->managed->role_life.mark().same(role)||
           !guest_story::same_owner_scope(*owner,r->managed->exact)||!r->managed->projectiles.ready()||!r->managed->solved||
           r->managed->solved->step!=step||r->managed->applied_step!=step||!r->managed->damage_armed)return nullptr;
        const auto actual=native_observation(*r);u64 body{};
        if(!actual||!native_guest_actor::same_identity(*actual,pose)||!(actual->body==pose.body)||actual->pitch!=pose.pitch||
           !r->participant->body_native_exact(body)||body!=step||!r->participant->primary_motion_pair(false)||
           !r->participant->prepare_projectile_damage())return nullptr;
        return r;
    }
    return nullptr;
}
bool queue_managed_projectile(const CActor& target,const Observation& pose,u64 step,u64 serial,const IGameObject& shot_source,
        const IGameObject& shot_weapon,u16 bone,u16 material,float power,float ap,const Fvector& dir){
    const managed_projectile::Impact hit{serial,step,bone,material,power,ap,{dir.x,dir.y,dir.z}};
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
    return r->managed->projectiles.push(hit,step); // bounded immutable receipt, no HP mutation
}
bool consume_managed_projectiles(Row& r,u64 step,bool eligible){
    auto& m=*r.managed;auto& p=*r.participant;
    if(!m.projectiles.pending())return true;
    if(!eligible){m.projectiles.clear();return true;} // expired/mismatched ACK cannot mint a new life edge
    const auto batch=m.projectiles.take(m.applied_step,step);if(!batch)return false;
    for(std::size_t n=0;n<batch->count;++n){
        if(!p.actor_->g_Alive())break; // terminal observation wins; no revival or repeated damage
        if(!p.apply_projectile_damage(batch->hits[n]))return false;
    }
    return true;
}
