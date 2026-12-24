// The durable member is chosen by a trusted local enrollment, NOT by any
// packet. Always derive link liveness/id from this exact host's ENet state.
bool Endpoint::companion_configure(personal::Guid campaign,personal::Guid story){
    return p_->server&&is_ready()&&ground_generation()&&p_->companion_book.configure(p_->profile,campaign,story);
}
std::optional<companion::Lease> Endpoint::companion_enroll(std::uint64_t peer,const personal::Binding& key,const companion::Evidence& actor){
    if(!p_->server||!is_ready()||p_->travel_frozen||actor.authority_.endpoint!=this||actor.authority_.world!=ground_generation())return {};
    return p_->companion_book.enroll(ground_generation(),
        [this](std::uint64_t id){return p_->companion_live_link(id);},peer,key,actor);
}
bool Endpoint::companion_matches(const companion::Lease& lease,std::uint64_t peer,const companion::Evidence& actor){
    if(!p_->server||!is_ready()||p_->travel_frozen||actor.authority_.endpoint!=this||actor.authority_.world!=ground_generation())return false;
    return p_->companion_book.matches(ground_generation(),
        [this](std::uint64_t id){return p_->companion_live_link(id);},lease,peer,actor);
}
bool Endpoint::companion_matches(const companion::Lease& lease,std::uint64_t peer,const companion::Evidence& actor,const personal::Binding& member){
    if(!p_->server||!is_ready()||p_->travel_frozen||actor.authority_.endpoint!=this||actor.authority_.world!=ground_generation())return false;
    return p_->companion_book.matches(ground_generation(),
        [this](std::uint64_t id){return p_->companion_live_link(id);},lease,peer,actor,&member);
}
std::optional<companion::LabLink> Endpoint::companion_lab_link(std::uint64_t peer,const personal::Binding& b){
    const auto world=ground_generation();
    if(!p_->server||!is_ready()||p_->travel_frozen||!world||peer<=1||!p_->companion_live_link(peer))return {};
    const auto& book=p_->companion_book;
    if(!book.scope_||book.manifest_!=b.manifest()||book.campaign_!=b.campaign()||book.host_==b.player())return {};
    // Both ends must actually use exact IPv4 loopback; a private LAN, wildcard,
    // a caller-supplied label or an unrelated ready endpoint is not sufficient.
    const auto loop=ENET_HOST_TO_NET_32(0x7f000001u);
    const auto row=p_->member_by_id(peer);
    if(p_->host->address.host!=loop||row==p_->members.end()||row->first->address.host!=loop)return {};
    // First trusted local enrollment fixes a one-to-one binding for the life
    // of this real connection. A later call cannot rename it or borrow a
    // still-connected member, even if its cold fixture object was retired.
    if(row->second.cold_member&&*row->second.cold_member!=b.player())return {};
    for(const auto& other:p_->members)if(other.first!=row->first&&other.second.cold_member==b.player())return {};
    row->second.cold_member=b.player();
    return companion::LabLink(this,book.scope_,peer,world,b);
}
bool Endpoint::companion_lab_current(const companion::LabLink& link,const personal::Binding& b){
    if(link.source_!=this||link.scope_.expired()||link.member_.player()!=b.player()||
       link.member_.campaign()!=b.campaign()||link.member_.manifest()!=b.manifest())return false;
    const auto current=companion_lab_link(link.peer_,b);
    return current&&current->world_==link.world_&&current->scope_.lock()==link.scope_.lock();
}

resident::Links Endpoint::resident_links() const {
    resident::Links result{};const auto world=ground_generation();
    const auto loop=ENET_HOST_TO_NET_32(0x7f000001u);
    if(!p_->server||!is_ready()||!world||p_->travel_frozen||!party_profile::is_campaign(p_->profile)||!p_->host||p_->host->address.host!=loop)return result;
    result.world=world;
    for(const auto& e:p_->members){
        if(!e.second.ready||e.second.id<=1||!e.first||e.first->state!=ENET_PEER_STATE_CONNECTED||e.first->address.host!=loop)continue;
        if(result.size==result.members.size())return {};
        result.members[result.size++]={e.second.id,e.second.resident_socket.mark()};
    }
    return result;
}
