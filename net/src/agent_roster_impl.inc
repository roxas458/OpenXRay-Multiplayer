agent_roster::Frame agent_roster_host{};
agent_roster::Mirror agent_roster_guest{};
Clock::time_point agent_roster_sampled{};
// Independent actual census observation time, including the retained terminal
// slot rows which ordinary agent_roster omits. Never advanced by a poll.
std::optional<native_agent_roster::Rows> native_agent_roster_actual;
std::uint32_t native_agent_roster_world{};Clock::time_point native_agent_roster_sampled{};
// A current complete-scan receipt is needed for campaign reconciliation.
// If it is due but cannot yet enter the reliable channel, bulk journal/NPC
// batches must leave enough room for it. Otherwise their higher byte budget
// can indefinitely starve this sender even while the world is observed.
bool agent_roster_due(const Member& dest,Clock::time_point now)const {
    const auto& f=agent_roster_host;
    return dest.ready&&ground_open()&&dest.ground_gate_sent==ground_generation&&
       f.epoch==ground_generation&&f.revision&&now-agent_roster_sampled<=std::chrono::seconds(2)&&
       dest.agent_roster_sent!=std::make_pair(f.epoch,f.revision)&&now>=dest.agent_roster_next;
}
void flush_agent_roster(ENetPeer* peer,Member& dest,Clock::time_point now){
    if(!agent_roster_due(dest,now)||peer->reliableDataInTransit>=12288||enet_list_size(&peer->outgoingCommands)>=32)return;
    const auto& f=agent_roster_host;
    Message msg{Kind::agent_roster,1};msg.agent_roster=f;
    if(send(peer,msg)){
        dest.agent_roster_sent={f.epoch,f.revision};dest.agent_roster_next=now+std::chrono::milliseconds(200);
    }
}
