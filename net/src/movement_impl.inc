// Included in Endpoint::Impl; reliable membership precedes use of every actor token.
static constexpr double npc_render_delay_s=.150;
struct ActorStream {
    MotionStream path{};std::uint32_t ordinal=0,last_stamp=0,revision=0;
    bool use_repair(std::uint32_t reliable_revision,double now) const {
        // Give normal cross-channel reordering one render buffer to settle.
        // Never allow an older, stalled path to override a newer reliable fix.
        return ordinal && reliable_revision>revision && path.age(now)>npc_render_delay_s;
    }
};
std::map<std::uint64_t,ActorStream> actor_tracks;
PendingAgentMotion pending_actor_motion;
std::map<std::uint64_t,std::uint32_t> actor_base;
std::map<std::uint64_t,Clock::time_point> actor_emitted;
static std::uint32_t capture_ms(Clock::time_point t) {
    return static_cast<std::uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(t.time_since_epoch()).count());
}
static double seconds(Clock::time_point t){return std::chrono::duration<double>(t.time_since_epoch()).count();}
static bool same_metadata(const AgentState& a,const AgentState& b) {
    return a.section==b.section && a.level==b.level && a.story==b.story && a.kind==b.kind &&
        a.life==b.life && a.health==b.health && a.hostile_to_host==b.hostile_to_host && a.name==b.name;
}
void mark_motion(const AgentState& s,bool metadata,bool changed,Clock::time_point now) {
    agent_observed[s.id]=now;
    if(metadata)actor_base[s.id]=s.revision;
    auto& emitted=actor_emitted[s.id];
    const bool due=changed || now-emitted>=std::chrono::milliseconds(500);
    if(!due)return;
    emitted=now;
    for(auto& e:members) if(e.second.ready) {
        if(metadata){e.second.agents.note(s.id);e.second.repairs.erase(s.id);} // reliable row supersedes motion
        else if(changed)e.second.repairs.changed(s.id,now);
        if(s.life==AgentLife::alive)e.second.movement.note(s.id);
    }
}
void flush_movement(ENetPeer* peer,Member& m,Clock::time_point now) {
    if(!m.ready)return;
    m.repairs.promote(now,[&](std::uint64_t id){m.agents.note(id);});
    if(now<m.next_motion || m.movement.queue.empty())return;
    m.next_motion=now+std::chrono::milliseconds(50);
    // Keep at most one pending window of lossy motion. Do not accumulate a
    // second batch while ENet is already waiting to dispatch the first.
    if(enet_list_size(&peer->outgoingSendReliableCommands)>=64 || enet_list_size(&peer->outgoingCommands)>=64)return;
    for(unsigned i=0;i<4 && !m.movement.queue.empty();++i){
        Message packet{Kind::agent_motion,1};const auto n=std::min<std::size_t>(agent_motion_batch_size,m.movement.queue.size());
        for(std::size_t j=0;j<n;++j){const auto id=m.movement.queue[j];const auto& a=campaign.agents().at(id);
            const auto observed=agent_observed.find(id);
            if(a.life==AgentLife::alive && observed!=agent_observed.end() && now-observed->second<=std::chrono::milliseconds(500))
                packet.motions.push_back({id,a.revision,actor_base.at(id),capture_ms(observed->second),a.position,a.yaw});
        }
        if(!packet.motions.empty() && !send(peer,packet))break;
        m.movement.pop(n);
    }
}
void accept_motion(const AgentMotion& x,Clock::time_point received) {
    const auto a=campaign.agent(x.id);
    if(!a || a->life!=AgentLife::alive || a->revision<x.baseline || a->revision>x.revision)return;
    auto& t=actor_tracks[x.id];const double at=seconds(received);
    if(x.revision<t.revision || (t.ordinal && (t.path.age(at)<0 || x.stamp==t.last_stamp ||
       std::uint32_t(x.stamp-t.last_stamp)>=0x80000000u)))return;
    MotionPoint point;for(unsigned i=0;i<3;++i) point.p[i]=x.position[i]/100.;
    point.yaw=x.yaw*pi/18000.;
    if(t.ordinal==UINT32_MAX)t=ActorStream{};
    else if(t.use_repair(a->revision,at))t.path.clear(); // never interpolate back through a superseded path
    if(!t.path.push(point,t.ordinal+1,x.stamp,at))return;
    ++t.ordinal;t.last_stamp=x.stamp;t.revision=x.revision;
    if(x.revision>a->revision){auto moved=*a;moved.position=x.position;moved.yaw=x.yaw;moved.revision=x.revision;campaign.apply(moved);}
}
void accept_motions(const std::vector<AgentMotion>& batch,Clock::time_point now) {
    for(const auto& x:batch){
        const auto a=campaign.agent(x.id);
        // Reliable metadata alone establishes the actor. Preserve a bounded
        // actual received sample only while that exact semantic baseline is
        // missing; it is not visible or applied to CampaignState yet.
        if(!a || (a->life==AgentLife::alive&&a->revision<x.baseline)){
            pending_actor_motion.stage(campaign,x,now);continue;
        }
        accept_motion(x,now);
    }
}
