agent_roster::Frame agent_roster_host{};
agent_roster::Mirror agent_roster_guest{};
Clock::time_point agent_roster_sampled{};
void flush_agent_roster(ENetPeer* peer,Member& dest,Clock::time_point now){
    const auto& f=agent_roster_host;
    if(!dest.ready||!ground_open()||dest.ground_gate_sent!=ground_generation||
       f.epoch!=ground_generation||!f.revision||now-agent_roster_sampled>std::chrono::seconds(2)||
       dest.agent_roster_sent==std::make_pair(f.epoch,f.revision) ||
       now<dest.agent_roster_next||peer->reliableDataInTransit>=12288||enet_list_size(&peer->outgoingCommands)>=32)return;
    Message msg{Kind::agent_roster,1};msg.agent_roster=f;
    if(send(peer,msg)){
        dest.agent_roster_sent={f.epoch,f.revision};dest.agent_roster_next=now+std::chrono::milliseconds(200);
    }
}
