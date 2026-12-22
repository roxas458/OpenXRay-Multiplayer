// Included INSIDE Endpoint::Impl. All mutations run on its ENet owner thread.
handoff_wire::Drum handoffs{handoff_wire::Drum::namespace_seed()};
static std::uint64_t handoff_ms(Clock::time_point now){
 return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());
}
bool handoff_range(std::uint64_t a,std::uint64_t b,Clock::time_point now){
 if(a==b || !a || !b || !level()) return false;
 auto pose=[&](std::uint64_t id)->const Pose*{
  if(id==self)return sent_ready&&local_sequence&&local_pose.health&&now>=last_publish&&now-last_publish<=std::chrono::milliseconds(400)?&local_pose:nullptr;
  for(const auto& entry:members){const auto& m=entry.second;if(m.id==id&&m.ready&&m.sequence&&m.pose.health&&
   now>=m.last&&now-m.last<=std::chrono::milliseconds(400))return &m.pose;}return nullptr;};
 const auto* x=pose(a);const auto* y=pose(b);return x&&y&&within_interaction_radius(*x,y->position);
}
void handoff_to(std::uint64_t id,const handoff_wire::Packet& p){
 if(!handoff_wire::valid(true,id,p))return;
 Message m{Kind::handoff_event,id};m.handoff=p;
 if(id==self){if(local_feed.size()<32)local_feed.push_back(m);}
 else{auto it=member_by_id(id);if(it!=members.end()&&it->second.ready)send(it->first,m);}
}
void handoff_emit(const handoff_wire::Packet& p){
 using S=handoff_wire::Stage;
 if(p.stage==S::invite){handoff_to(p.target,p);return;}if(p.stage==S::recheck){handoff_to(p.source,p);return;}
 handoff_to(p.source,p);handoff_to(p.target,p);
}
bool handoff_request(std::uint64_t id,const handoff_wire::Packet& request,Clock::time_point now){
 using S=handoff_wire::Stage;
 if(!server||!sent_ready||!handoff_wire::valid(false,id,request))return false;
 bool in_range=handoff_range(request.source,request.target,now);
 if(request.stage==S::propose){
  if(auto event=handoffs.propose(request,handoff_ms(now),in_range)){handoff_emit(*event);return true;}
  // A refused unsolicited retransmission must never generate traffic to other peers.
  return false;
 }
 if(auto event=handoffs.react(request,id,handoff_ms(now),in_range)){handoff_emit(*event);return true;}return false;
}
void handoff_tick(Clock::time_point now){handoffs.tick(handoff_ms(now),0,[&](const auto& e){handoff_emit(e);});}
void handoff_left(std::uint64_t id){if(id)handoffs.tick(handoff_ms(Clock::now()),id,[&](const auto& e){handoff_emit(e);});}
